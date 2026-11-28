# Copyright (C) 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0

LOCAL_PATH := $(call my-dir)

# Preserve the existing copy-file installation contract without turning the QMI
# dependency closure into new Soong prebuilt modules. Only CNE's four installed
# copies are transformed; the hash-pinned proprietary source blobs stay intact.
angler_cne_relocator := $(HOST_OUT_EXECUTABLES)/angler_cne_relocate

define angler-install-cne
$(TARGET_OUT_VENDOR)/$(1)/$(2).so: vendor/huawei/angler/proprietary/vendor/$(1)/$(2).so $(angler_cne_relocator)
	$(hide) $(angler_cne_relocator) $$< $$@
ALL_DEFAULT_INSTALLED_MODULES += $(TARGET_OUT_VENDOR)/$(1)/$(2).so
endef

$(eval $(call angler-install-cne,lib,libcne))
$(eval $(call angler-install-cne,lib64,libcne))
$(eval $(call angler-install-cne,lib,libcneapiclient))
$(eval $(call angler-install-cne,lib64,libcneapiclient))

angler_cne_relocator :=
