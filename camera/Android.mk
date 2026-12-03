# TODO:  Find a better way to separate build configs for ADP vs non-ADP devices
ifneq ($(TARGET_BOARD_AUTO),true)
  ifneq ($(filter msm8992 msm8994,$(TARGET_BOARD_PLATFORM)),)
    ifneq ($(strip $(USE_CAMERA_STUB)),true)
      ifneq ($(BUILD_TINY_ANDROID),true)
        include $(call all-subdir-makefiles)

        angler_camera_stats := vendor/huawei/angler/proprietary/vendor/lib/libmmcamera2_stats_modules.so
        angler_camera_stats_tool := $(HOST_OUT_EXECUTABLES)/angler_camera_fix_stats
        ifneq ($(wildcard $(angler_camera_stats)),)
$(TARGET_OUT_VENDOR)/lib/libmmcamera2_stats_modules.so: $(angler_camera_stats) $(angler_camera_stats_tool)
	$(hide) $(HOST_OUT_EXECUTABLES)/angler_camera_fix_stats $< $@
ALL_DEFAULT_INSTALLED_MODULES += $(TARGET_OUT_VENDOR)/lib/libmmcamera2_stats_modules.so
        endif
        angler_camera_stats :=
        angler_camera_stats_tool :=
      endif
    endif
  endif
endif
