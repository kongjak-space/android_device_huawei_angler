/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */
#define LOG_TAG "PerMgrProxy"

#include "MdmDetect.h"
#include "pm-service.h"

#include <log/log.h>
#include <mutex>
#include <unistd.h>

namespace {

struct Vote {
    std::mutex mutex;
    void* handle = nullptr;
    bool connected = false;
};

void notify(void* cookie, pm_event event) {
    auto& vote = *static_cast<Vote*>(cookie);
    // Registration can notify before the main thread has received its handle.
    std::lock_guard<std::mutex> lock(vote.mutex);
    if (pm_client_event_acknowledge(vote.handle, event) != PM_RET_SUCCESS) {
        ALOGE("Could not acknowledge peripheral event %d", event);
    }
}

}  // namespace

int main() {
    android::MdmInfoList info{};
    if (get_system_info(&info) != 0 || info.count < 0 || info.count > 4) {
        ALOGE("Could not retrieve Angler peripheral configuration");
        return 1;
    }
    Vote votes[4];
    bool failed = false;
    int registered = 0;
    for (int i = 0; i < info.count; ++i) {
        if (info.devices[i].type != 1) continue;  // Internal modem only.
        Vote& vote = votes[registered];
        pm_event state;
        {
            std::lock_guard<std::mutex> lock(vote.mutex);
            if (pm_client_register(notify, &vote, info.devices[i].name, "PM-PROXY-THREAD",
                                   &state, &vote.handle) != PM_RET_SUCCESS) {
                ALOGE("Could not register for %s", info.devices[i].name);
                failed = true;
                break;
            }
        }
        ++registered;
        if (pm_client_connect(vote.handle) != PM_RET_SUCCESS) {
            ALOGE("Could not vote for %s", info.devices[i].name);
            failed = true;
            break;
        }
        vote.connected = true;
        ALOGI("Holding peripheral vote for %s", info.devices[i].name);
    }
    if (!failed && registered != 0) {
        for (;;) pause();
    }
    if (registered == 0) ALOGE("No internal peripheral vote established");
    for (int i = registered - 1; i >= 0; --i) {
        Vote& vote = votes[i];
        if (vote.connected && pm_client_disconnect(vote.handle) != PM_RET_SUCCESS) {
            ALOGE("Could not release proxy peripheral vote");
        }
        if (pm_client_unregister(vote.handle) != PM_RET_SUCCESS) {
            ALOGE("Could not unregister proxy peripheral client");
        }
    }
    _exit(1);
}
