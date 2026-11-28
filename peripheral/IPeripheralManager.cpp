/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */
#define LOG_TAG "PerMgrTransport"

#include "IPeripheralManager.h"

#include <log/log.h>

namespace android {
namespace {

enum : uint32_t {
    kRegister = IBinder::FIRST_CALL_TRANSACTION,
    kUnregister,
    kConnect,
    kDisconnect,
    kAcknowledge,
    kShutdown,
};
constexpr uint32_t kNotify = IBinder::FIRST_CALL_TRANSACTION;

class BpPeriperalManagerCb final : public BpInterface<IPeriperalManagerCb> {
public:
    explicit BpPeriperalManagerCb(const sp<IBinder>& binder)
        : BpInterface<IPeriperalManagerCb>(binder) {}

    void notifyCallback(int32_t event) override {
        Parcel data;
        status_t ret = data.writeInterfaceToken(IPeriperalManagerCb::descriptor);
        if (ret == OK) ret = data.writeInt32(event);
        if (ret == OK) ret = remote()->transact(kNotify, data, nullptr, IBinder::FLAG_ONEWAY);
        if (ret != OK) ALOGE("Peripheral notification %d failed: %d", event, ret);
    }
};

class BpPeripheralManager final : public BpInterface<IPeripheralManager> {
public:
    explicit BpPeripheralManager(const sp<IBinder>& binder)
        : BpInterface<IPeripheralManager>(binder) {}

    status_t registar(const String8& device, const String8& client,
                      const sp<IPeriperalManagerCb>& notifier,
                      int64_t* id, int64_t* state) override {
        Parcel data;
        Parcel reply;
        status_t ret = data.writeInterfaceToken(IPeripheralManager::descriptor);
        if (ret == OK) ret = data.writeString8(device);
        if (ret == OK) ret = data.writeString8(client);
        if (ret == OK) ret = data.writeStrongBinder(IInterface::asBinder(notifier));
        if (ret == OK) ret = remote()->transact(kRegister, data, &reply);
        // Angler replies with ID, state, result. There is no Java exception header.
        int64_t newId = 0;
        int64_t newState = 0;
        int32_t result = UNKNOWN_ERROR;
        if (ret == OK) ret = reply.readInt64(&newId);
        if (ret == OK) ret = reply.readInt64(&newState);
        if (ret == OK) ret = reply.readInt32(&result);
        if (ret != OK) return ret;
        if (result == OK) {
            *id = newId;
            *state = newState;
        }
        return result;
    }

    status_t unregister(int64_t id) override { return call(kUnregister, id); }
    status_t connect(int64_t id) override { return call(kConnect, id); }
    status_t disconnect(int64_t id) override { return call(kDisconnect, id); }
    status_t acknowledge(int64_t id, int32_t event) override {
        return call(kAcknowledge, id, event);
    }
    status_t shutdown(int64_t id) override { return call(kShutdown, id); }

private:
    status_t call(uint32_t code, int64_t id, int32_t event = 0) {
        Parcel data;
        Parcel reply;
        status_t ret = data.writeInterfaceToken(IPeripheralManager::descriptor);
        if (ret == OK) ret = data.writeInt64(id);
        if (ret == OK && code == kAcknowledge) ret = data.writeInt32(event);
        if (ret == OK) ret = remote()->transact(code, data, &reply);
        int32_t result = UNKNOWN_ERROR;
        if (ret == OK) ret = reply.readInt32(&result);
        return ret == OK ? result : ret;
    }
};

}  // namespace

const String16 IPeriperalManagerCb::descriptor("com.qualcomm.IPeriperalManagerCb");
IPeriperalManagerCb::IPeriperalManagerCb() = default;
IPeriperalManagerCb::~IPeriperalManagerCb() = default;
const String16& IPeriperalManagerCb::getInterfaceDescriptor() const { return descriptor; }
sp<IPeriperalManagerCb> IPeriperalManagerCb::asInterface(const sp<IBinder>& binder) {
    if (binder == nullptr) return nullptr;
    sp<IPeriperalManagerCb> local = sp<IPeriperalManagerCb>::cast(
            binder->queryLocalInterface(descriptor));
    if (local != nullptr) return local;
    return sp<BpPeriperalManagerCb>::make(binder);
}

const String16 IPeripheralManager::descriptor("vendor.qcom.IPeripheralManager");
IPeripheralManager::IPeripheralManager() = default;
IPeripheralManager::~IPeripheralManager() = default;
const String16& IPeripheralManager::getInterfaceDescriptor() const { return descriptor; }
sp<IPeripheralManager> IPeripheralManager::asInterface(const sp<IBinder>& binder) {
    if (binder == nullptr) return nullptr;
    sp<IPeripheralManager> local = sp<IPeripheralManager>::cast(
            binder->queryLocalInterface(descriptor));
    if (local != nullptr) return local;
    return sp<BpPeripheralManager>::make(binder);
}

status_t BnPeriperalManagerCb::onTransact(uint32_t code, const Parcel& data,
                                        Parcel* reply, uint32_t flags) {
    if (code != kNotify) return BBinder::onTransact(code, data, reply, flags);
    CHECK_INTERFACE(IPeriperalManagerCb, data, reply);
    int32_t event;
    status_t ret = data.readInt32(&event);
    if (ret != OK) return ret;
    notifyCallback(event);
    // Existing senders use a one-way transaction. A synchronous sender expects
    // the old callback's empty exception reply, unlike the manager's raw replies.
    return reply == nullptr ? OK : reply->writeNoException();
}

status_t BnPeripheralManager::onTransact(uint32_t code, const Parcel& data,
                                        Parcel* reply, uint32_t flags) {
    if (code < kRegister || code > kShutdown) {
        return BBinder::onTransact(code, data, reply, flags);
    }
    CHECK_INTERFACE(IPeripheralManager, data, reply);
    if (reply == nullptr) return BAD_VALUE;
    if (code == kRegister) {
        String8 device = data.readString8();
        String8 client = data.readString8();
        sp<IPeriperalManagerCb> notifier = IPeriperalManagerCb::asInterface(data.readStrongBinder());
        if (data.errorCheck() != OK) return data.errorCheck();
        int64_t id = 0;
        int64_t state = 0;
        status_t result = registar(device, client, notifier, &id, &state);
        status_t ret = reply->writeInt64(id);
        if (ret == OK) ret = reply->writeInt64(state);
        if (ret == OK) ret = reply->writeInt32(result);
        return ret;
    }

    int64_t id;
    status_t ret = data.readInt64(&id);
    if (ret != OK) return ret;
    status_t result;
    switch (code) {
        case kUnregister: result = unregister(id); break;
        case kConnect: result = connect(id); break;
        case kDisconnect: result = disconnect(id); break;
        case kAcknowledge: {
            int32_t event;
            ret = data.readInt32(&event);
            if (ret != OK) return ret;
            result = acknowledge(id, event);
            break;
        }
        case kShutdown: result = shutdown(id); break;
        default: return UNKNOWN_TRANSACTION;
    }
    return reply->writeInt32(result);
}

}  // namespace android
