/*
 * Copyright (C) 2016 The Android Open Source Project
 * Copyright (C) 2026 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "audiohalservice"

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>

#include <binder/ProcessState.h>
#include <cutils/properties.h>
#include <hidl/HidlTransportSupport.h>
#include <hidl/LegacySupport.h>
#include <hwbinder/ProcessState.h>

using namespace android::hardware;

static bool registerInterfaces(std::initializer_list<const char*> interfaces) {
    for (const char* interface : interfaces) {
        if (registerPassthroughServiceImplementation(interface) == android::OK) {
            return true;
        }
    }
    return false;
}

int main() {
    android::ProcessState::initWithDriver("/dev/binder");
    android::ProcessState::self()->startThreadPool();

    const std::int32_t size = property_get_int32("persist.vendor.audio.service.hwbinder.size_kbyte", -1);
    if (size != -1) {
        ALOGD("Configuring hwbinder with mmap size %d KBytes", size);
        android::hardware::ProcessState::initWithMmapSize(static_cast<std::size_t>(size) * 1024);
    }
    configureRpcThreadpool(16, true);

    LOG_ALWAYS_FATAL_IF(!registerInterfaces({
                            "android.hardware.audio@7.0::IDevicesFactory",
                            "android.hardware.audio@6.0::IDevicesFactory",
                            "android.hardware.audio@5.0::IDevicesFactory",
                            "android.hardware.audio@4.0::IDevicesFactory",
                        }),
                        "Could not register Audio Core API");
    LOG_ALWAYS_FATAL_IF(!registerInterfaces({
                            "android.hardware.audio.effect@7.0::IEffectsFactory",
                            "android.hardware.audio.effect@6.0::IEffectsFactory",
                            "android.hardware.audio.effect@5.0::IEffectsFactory",
                            "android.hardware.audio.effect@4.0::IEffectsFactory",
                        }),
                        "Could not register Audio Effect API");

    ALOGW_IF(!registerInterfaces({
                 "android.hardware.soundtrigger@2.3::ISoundTriggerHw",
                 "android.hardware.soundtrigger@2.2::ISoundTriggerHw",
                 "android.hardware.soundtrigger@2.1::ISoundTriggerHw",
                 "android.hardware.soundtrigger@2.0::ISoundTriggerHw",
             }),
             "Could not register Soundtrigger API");
    ALOGW_IF(!registerInterfaces({
                 "android.hardware.bluetooth.audio@2.1::IBluetoothAudioProvidersFactory",
                 "android.hardware.bluetooth.audio@2.0::IBluetoothAudioProvidersFactory",
             }),
             "Could not register Bluetooth Audio API");
    ALOGW_IF(!registerInterfaces({
                 "android.hardware.bluetooth.a2dp@1.0::IBluetoothAudioOffload",
             }),
             "Could not register Bluetooth Audio Offload API");

    joinRpcThreadpool();
}
