/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum {
    PH_CONN_HTTP = 1u << 0,
    PH_CONN_MQTT = 1u << 1,
    PH_CONN_UDP = 1u << 2,
    PH_CONN_BEMFA = 1u << 3,
    PH_CONN_XIAOMI = 1u << 4,
    PH_CONN_SAVED = 1u << 7
};

static inline bool ph_connections_record_valid(uint8_t value, uint8_t supported)
{
    return !value || ((value & PH_CONN_SAVED) && !(value & ~(PH_CONN_SAVED | supported)));
}

static inline uint8_t ph_connections_desired(uint8_t saved, uint8_t legacy, uint8_t supported)
{
    return (saved && ph_connections_record_valid(saved, supported) ? saved : PH_CONN_HTTP | legacy) & supported;
}

static inline uint8_t ph_connections_running(uint8_t desired, bool ota, bool high_memory,
                                             uint8_t required)
{
    return ota || high_memory ? desired & required : desired;
}

static inline const char *ph_connection_name(unsigned index)
{
    static const char *const names[] = {"http", "mqtt", "udp", "bemfa", "xiaomi"};
    return names[index];
}

static inline bool ph_http_basic_path(const char *path)
{
    return !strcmp(path, "/") || !strcmp(path, "/index.html") || !strcmp(path, "/favicon.ico") ||
           !strcmp(path, "/assets/index.html") || !strcmp(path, "/api/v1/status") ||
           !strcmp(path, "/api/v1/command") || !strcmp(path, "/api/v1/info") ||
           !strcmp(path, "/api/v1/capabilities") || !strncmp(path, "/api/v1/auth/", 13) ||
           !strncmp(path, "/api/v1/ota/", 12) ||
           !strcmp(path, "/api/v1/mcu/ota");
}

static inline bool ph_http_basic_action(const char *action)
{
    return !strncmp(action, "services.", 9) || !strncmp(action, "wifi.", 5) ||
           !strncmp(action, "ota.", 4) || !strcmp(action, "capabilities.get") ||
           !strcmp(action, "info.get") || !strcmp(action, "status.get") ||
           !strcmp(action, "config.get") || !strcmp(action, "system.reboot")
#ifdef PHICOMM_MIOT_BLE
           || !strncmp(action, "mi_home_ble.", 12)
#endif
           ;
}
