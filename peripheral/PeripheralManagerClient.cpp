/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */
#define LOG_TAG "PerMgrLib"

#include "IPeripheralManager.h"
#include "MdmDetect.h"
#include "pm-service.h"

#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <log/log.h>

#include <atomic>
#include <list>
#include <mutex>
#include <unistd.h>

namespace android {
namespace {

// The service and the existing radio stack use the system Binder context, not
// vndbinder. This must precede pm-service's own defaultServiceManager() call.
__attribute__((constructor)) void initializeBinderDriver() {
    ProcessState::initWithDriver("/dev/binder");
}

class EventNotifier final : public BnPeriperalManagerCb {
public:
    EventNotifier(pm_client_notifier callback, void* cookie)
        : callback_(callback), cookie_(cookie) {}

    void notifyCallback(int32_t event) override {
        if (callback_ != nullptr) callback_(cookie_, static_cast<pm_event>(event));
    }

private:
    const pm_client_notifier callback_;
    void* const cookie_;
};

class ServerDiedNotifier;

struct Client final : RefBase {
    Client(const char* deviceName, const char* clientName, pm_client_notifier callback, void* cookie)
        : device(deviceName), name(clientName), notifier(sp<EventNotifier>::make(callback, cookie)) {}

    const String8 device;
    const String8 name;
    const sp<IPeriperalManagerCb> notifier;
    // Vote operations are serialized, but ACKs must remain runnable while a
    // shutdown transaction waits for them. Never hold stateMutex over Binder IPC.
    std::mutex voteMutex;
    std::mutex stateMutex;
    bool active = true;
    bool connected = false;
    uint64_t generation = 0;
    int64_t id = 0;
    sp<IPeripheralManager> service;
    sp<IBinder::DeathRecipient> recipient;
};

std::mutex clientsMutex;
std::list<sp<Client>> clients;

sp<Client> findClient(void* handle) {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (const auto& client : clients) {
        if (client.get() == handle) return client;
    }
    ALOGE("Unknown peripheral client handle %p", handle);
    return nullptr;
}

struct Connection {
    sp<IPeripheralManager> service;
    int64_t id = 0;
    uint64_t generation = 0;
};

bool snapshot(const sp<Client>& client, Connection* connection) {
    std::lock_guard<std::mutex> lock(client->stateMutex);
    if (!client->active || client->service == nullptr) {
        ALOGE("%s has no live peripheral registration", client->name.c_str());
        return false;
    }
    connection->service = client->service;
    connection->id = client->id;
    connection->generation = client->generation;
    return true;
}

int result(const char* operation, status_t status) {
    if (status == OK) return PM_RET_SUCCESS;
    ALOGE("%s failed: %d", operation, status);
    return PM_RET_FAILED;
}

status_t bindClient(const sp<Client>& client, uint64_t generation, pm_event* state);

class ServerDiedNotifier final : public IBinder::DeathRecipient {
public:
    explicit ServerDiedNotifier(const sp<Client>& client) : client_(client) {}
    std::atomic<bool> dead{false};

    void binderDied(const wp<IBinder>&) override {
        // A death can arrive before bindClient has published this registration.
        dead.store(true);
        const sp<ServerDiedNotifier> keepAlive = sp<ServerDiedNotifier>::fromExisting(this);
        const sp<Client> client = client_.promote();
        if (client == nullptr) return;
        uint64_t generation;
        {
            std::lock_guard<std::mutex> lock(client->stateMutex);
            if (!client->active || client->recipient.get() != this) return;
            client->service.clear();
            client->recipient.clear();
            client->id = 0;
            generation = ++client->generation;
        }
        ALOGE("Peripheral manager died; restoring %s for %s", client->name.c_str(),
              client->device.c_str());
        // Keep consumer handles valid if service restoration fails.
        status_t ret = DEAD_OBJECT;
        for (int attempt = 0; attempt < 5; ++attempt) {
            sleep(1);
            ret = bindClient(client, generation, nullptr);
            if (ret == OK) {
                ALOGI("Restored peripheral registration and vote for %s", client->name.c_str());
                return;
            }
            std::lock_guard<std::mutex> lock(client->stateMutex);
            if (!client->active || client->generation != generation) return;
        }
        ALOGE("Could not restore %s after service restart: %d", client->name.c_str(), ret);
    }

private:
    const wp<Client> client_;
};

status_t bindClient(const sp<Client>& client, uint64_t generation, pm_event* state) {
    std::lock_guard<std::mutex> voteLock(client->voteMutex);
    bool restoreVote;
    {
        std::lock_guard<std::mutex> lock(client->stateMutex);
        if (!client->active || client->generation != generation) return DEAD_OBJECT;
        restoreVote = client->connected;
    }
    const sp<IServiceManager> manager = defaultServiceManager();
    if (manager == nullptr) return NO_INIT;
    const sp<IBinder> binder = manager->getService(String16("vendor.qcom.PeripheralManager"));
    if (binder == nullptr) return NAME_NOT_FOUND;
    const sp<IPeripheralManager> service = IPeripheralManager::asInterface(binder);
    if (service == nullptr) return BAD_TYPE;

    int64_t id = 0;
    int64_t initialState = 0;
    status_t ret = service->registar(client->device, client->name, client->notifier,
                                     &id, &initialState);
    if (ret != OK) return ret;
    const sp<ServerDiedNotifier> recipient = sp<ServerDiedNotifier>::make(client);
    ret = binder->linkToDeath(recipient);
    const bool linked = ret == OK;
    bool voted = false;
    if (ret == OK) {
        std::lock_guard<std::mutex> lock(client->stateMutex);
        if (!client->active || client->generation != generation || recipient->dead.load()) {
            ret = DEAD_OBJECT;
        } else {
            client->id = id;
            client->service = service;
            client->recipient = recipient;
        }
    }
    // Publish before restoring the vote: connect may generate notifications
    // whose callbacks must be able to acknowledge the new client ID immediately.
    if (ret == OK && restoreVote) {
        ret = service->connect(id);
        voted = ret == OK;
    }
    if (ret == OK) {
        std::lock_guard<std::mutex> lock(client->stateMutex);
        if (client->generation != generation || recipient->dead.load()) {
            ret = DEAD_OBJECT;
        } else if (state != nullptr) {
            *state = static_cast<pm_event>(initialState);
        }
    }
    if (ret != OK) {
        {
            std::lock_guard<std::mutex> lock(client->stateMutex);
            if (client->recipient == recipient) {
                client->id = 0;
                client->service.clear();
                client->recipient.clear();
            }
        }
        if (linked) {
            const status_t unlinkStatus = binder->unlinkToDeath(recipient);
            if (unlinkStatus != OK && unlinkStatus != DEAD_OBJECT) {
                ALOGE("Failed to unlink incomplete registration: %d", unlinkStatus);
            }
        }
        if (voted) result("Rollback peripheral vote", service->disconnect(id));
        result("Rollback peripheral registration", service->unregister(id));
    }
    return ret;
}

int changeVote(void* handle, bool connect) {
    const sp<Client> client = findClient(handle);
    if (client == nullptr) return PM_RET_FAILED;
    std::lock_guard<std::mutex> voteLock(client->voteMutex);
    Connection connection;
    if (!snapshot(client, &connection)) return PM_RET_FAILED;
    status_t ret = connect ? connection.service->connect(connection.id)
                           : connection.service->disconnect(connection.id);
    if (ret == OK) {
        std::lock_guard<std::mutex> lock(client->stateMutex);
        if (!client->active || client->generation != connection.generation) {
            ret = DEAD_OBJECT;
        } else {
            client->connected = connect;
        }
    }
    return result(connect ? "Peripheral connect" : "Peripheral disconnect", ret);
}

}  // namespace
}  // namespace android

extern "C" int pm_show_peripherals(const char* names[PERIPH_MAX_SUPPORTED]) {
    if (names == nullptr) return PM_RET_FAILED;
    thread_local android::MdmInfoList info;
    if (get_system_info(&info) != 0 || info.count < 0 || info.count > 4) {
        ALOGE("Could not retrieve Angler peripheral configuration");
        return PM_RET_FAILED;
    }
    for (int i = 0; i < info.count; ++i) names[i] = info.devices[i].name;
    return info.count;
}

extern "C" int pm_client_register(pm_client_notifier notifier, void* clientData,
                                    const char* devName, const char* clientName,
                                    pm_event* state, void** handle) {
    using namespace android;
    if (devName == nullptr || clientName == nullptr || handle == nullptr) {
        ALOGE("Peripheral registration requires device, client name, and output handle");
        return PM_RET_FAILED;
    }
    *handle = nullptr;
    const sp<Client> client = sp<Client>::make(devName, clientName, notifier, clientData);
    // Callbacks may arrive as soon as registration reaches the service.
    ProcessState::self()->startThreadPool();
    const status_t ret = bindClient(client, 0, state);
    if (ret != OK) return result("Peripheral register", ret);
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients.push_back(client);
    }
    *handle = client.get();
    return PM_RET_SUCCESS;
}

extern "C" int pm_client_unregister(void* handle) {
    using namespace android;
    const sp<Client> client = findClient(handle);
    if (client == nullptr) return PM_RET_FAILED;
    std::lock_guard<std::mutex> voteLock(client->voteMutex);
    sp<IPeripheralManager> service;
    sp<IBinder::DeathRecipient> recipient;
    int64_t id;
    {
        std::lock_guard<std::mutex> lock(client->stateMutex);
        if (!client->active) return PM_RET_FAILED;
        id = client->id;
        service = client->service;
        recipient = client->recipient;
    }
    // A rejected unregister leaves the registration usable, including its vote.
    // ACKs remain possible while the service processes this request.
    const status_t ret = service == nullptr ? DEAD_OBJECT : service->unregister(id);
    if (ret != OK && ret != DEAD_OBJECT) return result("Peripheral unregister", ret);
    {
        std::lock_guard<std::mutex> lock(client->stateMutex);
        client->active = false;
        ++client->generation;
        client->id = 0;
        client->service.clear();
        client->recipient.clear();
    }
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients.remove(client);
    }
    if (service != nullptr) {
        const status_t unlinkStatus = IInterface::asBinder(service)->unlinkToDeath(recipient);
        if (unlinkStatus != OK && unlinkStatus != DEAD_OBJECT) {
            ALOGE("Failed to unlink peripheral death recipient: %d", unlinkStatus);
            if (ret == OK) return PM_RET_FAILED;
        }
    }
    return result("Peripheral unregister", ret);
}

extern "C" int pm_client_connect(void* handle) { return android::changeVote(handle, true); }
extern "C" int pm_client_disconnect(void* handle) { return android::changeVote(handle, false); }

extern "C" int pm_client_event_acknowledge(void* handle, pm_event event) {
    using namespace android;
    const sp<Client> client = findClient(handle);
    if (client == nullptr) return PM_RET_FAILED;
    Connection connection;
    if (!snapshot(client, &connection)) return PM_RET_FAILED;
    return result("Peripheral event acknowledgement",
                  connection.service->acknowledge(connection.id, static_cast<int32_t>(event)));
}

extern "C" int pm_peripheral_force_shutdown(void* handle) {
    using namespace android;
    const sp<Client> client = findClient(handle);
    if (client == nullptr) return PM_RET_FAILED;
    Connection connection;
    if (!snapshot(client, &connection)) return PM_RET_FAILED;
    // The service authorizes shutdown of this client's peripheral, not all peripherals.
    return result("Peripheral force shutdown", connection.service->shutdown(connection.id));
}
