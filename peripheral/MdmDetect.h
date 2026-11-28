/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace android {

// ABI of Angler's installed libmdmdetect, not the older 836-byte public snapshot.
// get_system_info: lib64 SHA256 0f299ae9489fe8ab11205b35b3e29b05923ec248a08a79edf1aa15ba37f84e43.
struct MdmInfo {
    int32_t type;
    char name[32];
    char link[32];
    char powerNode[255];
    char driverPort[255];
    char ramdumpPath[255];
    char esocName[32];
};

struct MdmInfoList {
    int32_t count;
    MdmInfo devices[4];
};

static_assert(sizeof(MdmInfo) == 868);
static_assert(offsetof(MdmInfo, name) == 4);
static_assert(offsetof(MdmInfo, powerNode) == 68);
static_assert(offsetof(MdmInfo, driverPort) == 323);
static_assert(offsetof(MdmInfo, ramdumpPath) == 578);
static_assert(offsetof(MdmInfo, esocName) == 833);
static_assert(offsetof(MdmInfoList, devices) == 4);
static_assert(sizeof(MdmInfoList) == 3476);

}  // namespace android

extern "C" int get_system_info(android::MdmInfoList* info);
