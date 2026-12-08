# Copyright (C) 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0

ifeq ($(TARGET_DEVICE),angler)
# BOARD_USES_QCOM_HARDWARE makes the upstream root discover only keymaster.
# Select the canonical AOSP branches; the root already discovers keymaster.
include $(filter-out hardware/qcom/keymaster/%, \
    $(call first-makefiles-under,hardware/qcom))
endif
