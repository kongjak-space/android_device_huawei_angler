/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define PERIPH_MAX_SUPPORTED 8
#define PM_RET_SUCCESS 0
#define PM_RET_FAILED (-1)
#define PM_RET_UNSUPPORTED 1

enum pm_event {
    EVENT_PERIPH_GOING_OFFLINE = 0,
    EVENT_PERIPH_IS_OFFLINE = 1,
    EVENT_PERIPH_GOING_ONLINE = 2,
    EVENT_PERIPH_IS_ONLINE = 3,
};

typedef void (*pm_client_notifier)(void*, enum pm_event);

/* Names remain valid until the next call on the same thread. */
int pm_show_peripherals(const char* names[PERIPH_MAX_SUPPORTED]);
int pm_client_register(pm_client_notifier notifier, void* clientData,
                       const char* devName, const char* clientName,
                       enum pm_event* state, void** handle);
int pm_client_unregister(void* handle);
int pm_client_connect(void* handle);
int pm_client_disconnect(void* handle);
int pm_client_event_acknowledge(void* handle, enum pm_event event);
/* Angler transaction 6 takes the registered peripheral's client ID, not void. */
int pm_peripheral_force_shutdown(void* handle);

#ifdef __cplusplus
}
#endif
