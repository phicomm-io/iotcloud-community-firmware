/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include "connection_services.h"
/* Include the product typed_wire.h before this header. */

static inline void ph_connections_write(ph_writer *out, uint8_t supported, uint8_t desired)
{
    for (unsigned i = 0; i < 5; ++i) {
        uint8_t bit = 1u << i;
        if (supported & bit) phw_bool(out, ph_connection_name(i), desired & bit);
    }
}

static inline bool ph_connections_parse(const ph_value *params, uint8_t supported, uint8_t *desired)
{
    unsigned found = 0;
    if (params->kind != PHV_MAP || !params->count) return false;
    for (unsigned i = 0; i < 5; ++i) {
        const uint8_t bit = 1u << i;
        ph_value value;
        if (!(supported & bit) || !phv_get(params, ph_connection_name(i), &value)) continue;
        bool enabled;
        if (!phv_bool(&value, &enabled)) return false;
        if (enabled) *desired |= bit;
        else *desired &= ~bit;
        ++found;
    }
    return found == params->count;
}

static inline bool ph_http_basic_command(ph_wire_format format, const void *body, size_t length)
{
    ph_value root, value, params;
    char action[48];
    if (!phv_parse(format, body, length, &root) || !phv_get(&root, "action", &value) ||
        !phv_text(&value, action, sizeof(action))) return false;
    if (ph_http_basic_action(action)) return true;
    return !strcmp(action, "config.set") && phv_get(&root, "params", &params) &&
           phv_get(&params, "section", &value) && phv_equal_text(&value, "wifi");
}
