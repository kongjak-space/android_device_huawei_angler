// Copyright (C) 2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <limits>
#include <memory>
#include <optional>

#include <binder/Parcel.h>
#include <utils/String16.h>

namespace android {

// Only relocated imports in the four hash-pinned Angler CNE DSOs use this type.
// No android::Parcel symbols are interposed. See PROVENANCE.md for the ABI audit.
class __attribute__((visibility("default"))) CneBuf final {
public:
    CneBuf();
    ~CneBuf();
    CneBuf(const CneBuf&) = delete;
    CneBuf& operator=(const CneBuf&) = delete;
    CneBuf(CneBuf&&) = delete;
    CneBuf& operator=(CneBuf&&) = delete;

    status_t setData(const uint8_t* buffer, size_t len);
    status_t writeInt32(int32_t value);
    status_t write(const void* buffer, size_t len);
    status_t writeString16(const char16_t* value, size_t len);
    status_t writeString16(const String16& value);
    const uint8_t* data() const;
    size_t dataSize() const;
    status_t read(void* buffer, size_t len) const;
    const void* readInplace(size_t len) const;
    int32_t readInt32() const;
    status_t readInt32(int32_t* value) const;
    String16 readString16() const;

private:
    // The real Parcel is larger than the legacy caller's stack object. Its one
    // allocation is necessary; data() points into it until mutation/destruction.
    Parcel* const mParcel;
    [[maybe_unused]] uint8_t mReserved[(sizeof(void*) == 8 ? 104 : 52) - sizeof(Parcel*)];
};

static_assert(sizeof(CneBuf) == (sizeof(void*) == 8 ? 104 : 52));
static_assert(alignof(CneBuf) == alignof(void*));
static_assert(sizeof(String16) == sizeof(void*));

} // namespace android
