// Copyright (C) 2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0
#include "CneBuf.h"

namespace android {

// Out-of-line definitions emit the Itanium C1/C2 and D1/D2 aliases. The stock
// DSOs import only C1/D1; no copy, move, assignment or deleting destructor ABI.
CneBuf::CneBuf() : mParcel(new Parcel) {}
CneBuf::~CneBuf() { delete mParcel; }

status_t CneBuf::setData(const uint8_t* buffer, size_t len) {
    return mParcel->setData(buffer, len);
}

status_t CneBuf::writeInt32(int32_t value) {
    return mParcel->writeInt32(value);
}

status_t CneBuf::write(const void* buffer, size_t len) {
    return mParcel->write(buffer, len);
}

status_t CneBuf::writeString16(const char16_t* value, size_t len) {
    return mParcel->writeString16(value, len);
}

status_t CneBuf::writeString16(const String16& value) {
    return mParcel->writeString16(value);
}

const uint8_t* CneBuf::data() const { return mParcel->data(); }
size_t CneBuf::dataSize() const { return mParcel->dataSize(); }

status_t CneBuf::read(void* buffer, size_t len) const {
    return mParcel->read(buffer, len);
}

const void* CneBuf::readInplace(size_t len) const {
    return mParcel->readInplace(len);
}

int32_t CneBuf::readInt32() const { return mParcel->readInt32(); }

status_t CneBuf::readInt32(int32_t* value) const {
    return mParcel->readInt32(value);
}

String16 CneBuf::readString16() const { return mParcel->readString16(); }

} // namespace android
