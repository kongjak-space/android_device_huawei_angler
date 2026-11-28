# Copyright (C) 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0

LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := libmdmdetect
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MODULE_SUFFIX := .so
LOCAL_MULTILIB := both
LOCAL_VENDOR_MODULE := true
LOCAL_SRC_FILES_32 := ../../../../vendor/huawei/angler/proprietary/vendor/lib/libmdmdetect.so
LOCAL_SRC_FILES_64 := ../../../../vendor/huawei/angler/proprietary/vendor/lib64/libmdmdetect.so
LOCAL_SHARED_LIBRARIES := liblog libcutils libutils libc++
include $(BUILD_PREBUILT)

include $(CLEAR_VARS)
LOCAL_MODULE := libperipheral_client
LOCAL_VENDOR_MODULE := true
LOCAL_MULTILIB := both
LOCAL_SRC_FILES := IPeripheralManager.cpp PeripheralManagerClient.cpp
LOCAL_C_INCLUDES := $(LOCAL_PATH)/include
LOCAL_EXPORT_C_INCLUDE_DIRS := $(LOCAL_PATH)/include
LOCAL_SHARED_LIBRARIES := libbinder libutils liblog libmdmdetect
LOCAL_CPPFLAGS := -std=c++17 -Wall -Wextra -Werror
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := pm-proxy
LOCAL_VENDOR_MODULE := true
LOCAL_MULTILIB := 64
LOCAL_SRC_FILES := PeripheralManagerProxy.cpp
LOCAL_C_INCLUDES := $(LOCAL_PATH)/include
LOCAL_SHARED_LIBRARIES := libperipheral_client libmdmdetect liblog
LOCAL_CPPFLAGS := -std=c++17 -Wall -Wextra -Werror
include $(BUILD_EXECUTABLE)
