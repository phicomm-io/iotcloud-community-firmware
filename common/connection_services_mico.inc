/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "connection_services_mico.h"
#include "ota/mode.h"

uint8_t ph_mico_connections(void)
{
    CONNECTION_LOCK();
    uint8_t desired=ph_connections_desired(CONNECTION_RECORD, CONNECTION_LEGACY, PH_MICO_SERVICES);
    CONNECTION_UNLOCK();
    return desired;
}

const char *ph_mico_save_connections(uint8_t desired)
{
    if (!CONNECTION_RESERVE()) return "busy";
    CONNECTION_LOCK();
    uint8_t previous=CONNECTION_RECORD;
    CONNECTION_RECORD=desired | PH_CONN_SAVED;
#ifdef BEMFA_TC1
    CONNECTION_UNLOCK();
#endif
    bool saved=CONNECTION_SAVE();
#ifdef BEMFA_TC1
    CONNECTION_LOCK();
#endif
    if (!saved) CONNECTION_RECORD=previous;
    CONNECTION_UNLOCK();
    CONNECTION_RELEASE();
    return saved ? "accepted" : "storage_error";
}

bool ph_mico_connections_paused(void)
{
    return ota_job_active() || (CONNECTION_HIGH_MEMORY);
}
