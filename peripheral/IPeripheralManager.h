/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <binder/IInterface.h>
#include <binder/Parcel.h>
#include <utils/String8.h>

namespace android {

// These declarations describe the installed Angler protocol and C++ service ABI.
// Keep spelling, inheritance, virtual order, and int64_t arguments unchanged.
class IPeriperalManagerCb : public IInterface {
public:
    static const String16 descriptor;
    static sp<IPeriperalManagerCb> asInterface(const sp<IBinder>& binder);
    virtual const String16& getInterfaceDescriptor() const;
    IPeriperalManagerCb();
    virtual ~IPeriperalManagerCb();
    virtual void notifyCallback(int32_t event) = 0;
};

class BnPeriperalManagerCb : public BnInterface<IPeriperalManagerCb> {
public:
    status_t onTransact(uint32_t code, const Parcel& data, Parcel* reply,
                        uint32_t flags = 0) override;
};

class IPeripheralManager : public IInterface {
public:
    static const String16 descriptor;
    static sp<IPeripheralManager> asInterface(const sp<IBinder>& binder);
    virtual const String16& getInterfaceDescriptor() const;
    IPeripheralManager();
    virtual ~IPeripheralManager();
    virtual status_t registar(const String8& device, const String8& client,
                              const sp<IPeriperalManagerCb>& notifier,
                              int64_t* id, int64_t* state) = 0;
    virtual status_t unregister(int64_t id) = 0;
    virtual status_t connect(int64_t id) = 0;
    virtual status_t disconnect(int64_t id) = 0;
    virtual status_t acknowledge(int64_t id, int32_t event) = 0;
    virtual status_t shutdown(int64_t id) = 0;
};

class BnPeripheralManager : public BnInterface<IPeripheralManager> {
public:
    status_t onTransact(uint32_t code, const Parcel& data, Parcel* reply,
                        uint32_t flags = 0) override;
};

// pm-service's peripheral list begins at offset 0x20 on arm64.
struct PeripheralManagerLayoutProbe : BnPeripheralManager {
    void* listNext;
    void* listPrevious;
    size_t listSize;
};
static_assert(sizeof(RefBase) == 2 * sizeof(void*));
static_assert(sizeof(BBinder) == 5 * sizeof(void*));
static_assert(sizeof(BnPeripheralManager) == 6 * sizeof(void*));
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(__builtin_offsetof(PeripheralManagerLayoutProbe, listNext) == 4 * sizeof(void*));
#pragma clang diagnostic pop

}  // namespace android
