/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "connection_services.h"

#define PH_MICO_SERVICES (PH_CONN_HTTP | PH_CONN_MQTT | PH_CONN_UDP \
    | PH_MICO_BEMFA)
#ifdef PHICOMM_BEMFA
#define PH_MICO_BEMFA PH_CONN_BEMFA
#else
#define PH_MICO_BEMFA 0
#endif

uint8_t ph_mico_connections(void);
const char *ph_mico_save_connections(uint8_t desired);
bool ph_mico_connections_paused(void);

static inline bool ph_mico_mqtt_enabled(void)
{
    return (ph_mico_connections() & PH_CONN_MQTT) && !ph_mico_connections_paused();
}
