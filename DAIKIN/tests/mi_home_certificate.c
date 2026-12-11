#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "miot_ble/miot_auth.h"

static unsigned completed;
static unsigned accepted;
static bool fail_ack;
static bool fail_result;

static int notify_data(void *context, const uint8_t *data, size_t length)
{
    (void)context;
    assert(length == 4 && data[0] == 0 && data[1] == 0 && data[2] == 1);
    if (data[3] == 0) {
        ++completed;
        return fail_ack ? -1 : 0;
    }
    return 0;
}

static int notify_result(void *context, const uint8_t *data, size_t length)
{
    (void)context;
    assert(length == 4 && data[0] == MIOT_AUTH_R_REG_OK);
    if (fail_result) return -1;
    ++accepted;
    return 0;
}

static void certificate(miot_auth_t *auth, unsigned block, unsigned last, unsigned missing)
{
    *auth = (miot_auth_t){0};
    auth->port.notify_0019 = notify_data;
    auth->port.notify_0010 = notify_result;
    auth->state = MIOT_AUTH_ST_REG_CERT;
    const uint8_t start[] = {0, 0, 0, 7, 22, 0};
    miot_auth_on_0019(auth, start, sizeof(start));
    for (unsigned seq = 1; seq <= 22; ++seq) {
        if (seq == missing) continue;
        uint8_t fragment[32] = {(uint8_t)seq, 0};
        const size_t len = 2 + (seq == 22 ? last : block);
        miot_auth_on_0019(auth, fragment, len);
        if (seq == 10) miot_auth_on_0019(auth, fragment, len);
    }
}

static int notify_burst(void *context, const uint8_t *data, size_t length)
{
    unsigned *calls = context;
    switch (++*calls) {
    case 1:
        assert(length == 6 && data[0] == 0 && data[4] == 2);
        break;
    case 2:
        assert(length == 20 && data[0] == 1 && data[2] == 2 && data[6] == 0x55);
        return -1;
    case 3:
        assert(length == 20 && data[0] == 1 && data[2] == 2 && data[6] == 0x55);
        break;
    case 4:
        assert(length == 8 && data[0] == 2 && data[2] == 0x55);
        break;
    default:
        assert(false);
    }
    return 0;
}

int main(void)
{
    miot_auth_t auth;
    certificate(&auth, 7, 16, 0);
    assert(completed == 1 && accepted == 1);  /* Existing 163-byte form. */
    certificate(&auth, 18, 1, 0);
    assert(completed == 2 && accepted == 2);  /* 379-byte iOS form. */
    certificate(&auth, 18, 1, 10);
    assert(completed == 3 && accepted == 2);
    certificate(&auth, 8, 2, 0);
    assert(completed == 4 && accepted == 2);
    certificate(&auth, 30, 30, 0);
    assert(completed == 4 && accepted == 2);
    fail_ack = true;
    certificate(&auth, 18, 1, 0);
    assert(completed == 5 && accepted == 2);
    miot_auth_poll(&auth, 100);
    assert(completed == 6 && accepted == 2);
    fail_ack = false;
    fail_result = true;
    miot_auth_poll(&auth, 120);
    assert(completed == 7 && accepted == 2 && auth.state == MIOT_AUTH_ST_REG_CERT);
    fail_result = false;
    miot_auth_poll(&auth, 140);
    assert(completed == 7 && accepted == 3 && auth.state == MIOT_AUTH_ST_IDLE);

    // The older certificate uses the same ACK-before-result rule.
    fail_ack = true;
    certificate(&auth, 7, 16, 0);
    assert(completed == 8 && accepted == 3);
    for (uint32_t now = 200; now <= 2000; now += 20) miot_auth_poll(&auth, now);
    assert(auth.tx_failed && accepted == 3);
    miot_auth_on_disconnect(&auth);
    fail_ack = false;
    miot_auth_poll(&auth, 2020);
    assert(completed == 48 && accepted == 3);

    unsigned calls = 0;
    const miot_auth_port_t burst_port = {.user = &calls, .notify_0019 = notify_burst};
    miot_auth_init(&auth, &burst_port);
    auth.key_ready = 1;
    for (size_t i = 0; i < sizeof(auth.id.did); ++i) auth.id.did[i] = 0x55;
    const uint8_t start[] = {MIOT_AUTH_CMD_REG, 0, 0, 0};
    miot_auth_on_0010(&auth, start, sizeof(start));
    assert(calls == 2);
    miot_auth_poll(&auth, 10);
    assert(calls == 4);
}
