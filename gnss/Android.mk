# Copyright (C) 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0

ifeq ($(TARGET_DEVICE),angler)
ifneq ($(BUILD_TINY_ANDROID),true)

angler_gnss_path := $(call my-dir)
angler_gnss_relocator := $(HOST_OUT_EXECUTABLES)/angler_gnss_relocate
angler_gps_path := hardware/qcom/gps/msm8994

# Original stock files remain installed for slim, radio and IMS. Only gps.angler
# and flp.anglerp reach these copies; vendor extraction inputs stay unchanged.
define angler-install-gnss
$(TARGET_OUT)/$(1)/$(3).so: vendor/huawei/angler/proprietary/vendor/$(1)/$(2).so $(angler_gnss_relocator)
	$(hide) $(angler_gnss_relocator) $$< $$@
ALL_DEFAULT_INSTALLED_MODULES += $(TARGET_OUT)/$(1)/$(3).so
endef

$(foreach abi,lib lib64, \
    $(eval $(call angler-install-gnss,$(abi),libloc_api_v02,libagn_api_v02)) \
    $(eval $(call angler-install-gnss,$(abi),libloc_ds_api,libagn_ds_api)) \
    $(eval $(call angler-install-gnss,$(abi),libdsi_netctrl,libags_netctrl)) \
    $(eval $(call angler-install-gnss,$(abi),libqdi,libagq)) \
    $(eval $(call angler-install-gnss,$(abi),libdsutils,libagutils)) \
    $(eval $(call angler-install-gnss,$(abi),libqmi_client_qmux,libagm_client_qmux)) \
    $(eval $(call angler-install-gnss,$(abi),libqmi,libagm)) \
    $(eval $(call angler-install-gnss,$(abi),libqmi_cci,libagm_cci)) \
    $(eval $(call angler-install-gnss,$(abi),libqmi_client_helper,libagm_client_helper)) \
    $(eval $(call angler-install-gnss,$(abi),libnetmgr,libagnmgr)) \
    $(eval $(call angler-install-gnss,$(abi),libconfigdb,libagnfigdb)))
$(eval $(call angler-install-gnss,lib64,liblbs_core,libagl_core))
$(eval $(call angler-install-gnss,lib64,libizat_core,libagzt_core))
$(eval $(call angler-install-gnss,lib64,libgeofence,libagofence))
$(eval $(call angler-install-gnss,lib64/hw,flp.default,flp.anglerp))

# Reuse the complete selected msm8994 sources and flags, including the current
# NMEA producer fixes. Generate only the two library-name changes in core.
LOCAL_PATH := $(angler_gps_path)/core
include $(CLEAR_VARS)
LOCAL_MODULE := libagn_core
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MODULE_OWNER := qcom
LOCAL_MODULE_TAGS := optional
LOCAL_LICENSE_KINDS := SPDX-license-identifier-BSD
LOCAL_LICENSE_CONDITIONS := notice
LOCAL_MULTILIB := both
LOCAL_SHARED_LIBRARIES := libutils liblog libcutils libgps.utils libdl libprocessgroup
LOCAL_SRC_FILES := MsgTask.cpp LocApiBase.cpp LocAdapterBase.cpp loc_core_log.cpp
ifeq ($(TARGET_DEVICE),apq8026_lw)
LOCAL_CFLAGS += -DPDK_FEATURE_SET
else ifeq ($(BOARD_VENDOR_QCOM_LOC_PDK_FEATURE_SET),true)
LOCAL_CFLAGS += -DPDK_FEATURE_SET
endif
LOCAL_C_INCLUDES := $(TARGET_OUT_HEADERS)/gps.utils $(LOCAL_PATH)
LOCAL_CFLAGS += -fno-short-enums -D_ANDROID_ -Wno-unused-parameter -Wno-error
LOCAL_PRELINK_MODULE := false
angler_gnss_generated := $(call local-generated-sources-dir)
LOCAL_GENERATED_SOURCES := $(angler_gnss_generated)/ContextBase.cpp $(angler_gnss_generated)/LocDualContext.cpp
$(angler_gnss_generated)/ContextBase.cpp: $(LOCAL_PATH)/ContextBase.cpp $(angler_gnss_relocator)
	$(hide) $(HOST_OUT_EXECUTABLES)/angler_gnss_relocate $< $@
$(angler_gnss_generated)/LocDualContext.cpp: $(LOCAL_PATH)/LocDualContext.cpp $(angler_gnss_relocator)
	$(hide) $(HOST_OUT_EXECUTABLES)/angler_gnss_relocate $< $@
include $(BUILD_SHARED_LIBRARY)

LOCAL_PATH := $(angler_gps_path)/loc_api/libloc_api_50001
include $(CLEAR_VARS)
LOCAL_MODULE := libagn_eng
LOCAL_MODULE_OWNER := qcom
LOCAL_MODULE_TAGS := optional
LOCAL_LICENSE_KINDS := SPDX-license-identifier-BSD
LOCAL_LICENSE_CONDITIONS := notice
LOCAL_NOTICE_FILE := $(LOCAL_PATH)/../NOTICE
LOCAL_MULTILIB := both
LOCAL_SHARED_LIBRARIES := libutils libcutils libdl liblog libagn_core libgps.utils libprocessgroup
LOCAL_SRC_FILES := \
    loc_eng.cpp \
    loc_eng_agps.cpp \
    loc_eng_xtra.cpp \
    loc_eng_ni.cpp \
    loc_eng_log.cpp \
    loc_eng_nmea.cpp \
    LocEngAdapter.cpp \
    loc_eng_dmn_conn.cpp \
    loc_eng_dmn_conn_handler.cpp \
    loc_eng_dmn_conn_thread_helper.c \
    loc_eng_dmn_conn_glue_msg.c \
    loc_eng_dmn_conn_glue_pipe.c
LOCAL_CFLAGS := -fno-short-enums -D_ANDROID_ -Wno-unused-parameter -Wno-error
LOCAL_C_INCLUDES := $(TARGET_OUT_HEADERS)/gps.utils $(angler_gps_path)/core
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := gps.angler
LOCAL_MODULE_CLASS := SHARED_LIBRARIES
LOCAL_MODULE_OWNER := qcom
LOCAL_MODULE_TAGS := optional
LOCAL_LICENSE_KINDS := SPDX-license-identifier-BSD
LOCAL_LICENSE_CONDITIONS := notice
LOCAL_NOTICE_FILE := $(LOCAL_PATH)/../NOTICE
LOCAL_MULTILIB := both
LOCAL_SHARED_LIBRARIES := libutils libcutils liblog libagn_eng libagn_core libgps.utils libdl libprocessgroup
LOCAL_SRC_FILES := gps.c
LOCAL_CFLAGS := -fno-short-enums -D_ANDROID_ -Wno-error
ifeq ($(TARGET_USES_QCOM_BSP),true)
LOCAL_CFLAGS += -DTARGET_USES_QCOM_BSP
endif
LOCAL_C_INCLUDES := $(TARGET_OUT_HEADERS)/gps.utils $(angler_gps_path)/core
LOCAL_PRELINK_MODULE := false
LOCAL_MODULE_RELATIVE_PATH := hw
angler_gnss_generated := $(call local-generated-sources-dir)
LOCAL_GENERATED_SOURCES := $(angler_gnss_generated)/loc.cpp
$(angler_gnss_generated)/loc.cpp: $(LOCAL_PATH)/loc.cpp $(angler_gnss_relocator)
	$(hide) $(HOST_OUT_EXECUTABLES)/angler_gnss_relocate $< $@
include $(BUILD_SHARED_LIBRARY)

LOCAL_PATH := $(angler_gnss_path)
angler_gnss_path :=
angler_gnss_relocator :=
angler_gnss_generated :=
angler_gps_path :=

endif
endif
