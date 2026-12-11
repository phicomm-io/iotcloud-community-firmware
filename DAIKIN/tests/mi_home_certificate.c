#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "miot_ble/miot_auth.h"

static unsigned completed;
static unsigned accepted;
static bool fail_ack;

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
    ++accepted;
    return 0;
}

static void certificate(unsigned block, unsigned last, unsigned missing)
{
    miot_auth_t auth = {0};
    auth.port.notify_0019 = notify_data;
    auth.port.notify_0010 = notify_result;
    auth.state = MIOT_AUTH_ST_REG_CERT;
    const uint8_t start[] = {0, 0, 0, 7, 22, 0};
    miot_auth_on_0019(&auth, start, sizeof(start));
    for (unsigned seq = 1; seq <= 22; ++seq) {
        if (seq == missing) continue;
        uint8_t fragment[32] = {(uint8_t)seq, 0};
        const size_t len = 2 + (seq == 22 ? last : block);
        miot_auth_on_0019(&auth, fragment, len);
        if (seq == 10) miot_auth_on_0019(&auth, fragment, len);
    }
}

int main(void)
{
    certificate(7, 16, 0);
    assert(completed == 1 && accepted == 1);  /* Existing 163-byte form. */
    certificate(18, 1, 0);
    assert(completed == 2 && accepted == 2);  /* 379-byte iOS form. */
    certificate(18, 1, 10);
    assert(completed == 3 && accepted == 2);
    certificate(8, 2, 0);
    assert(completed == 4 && accepted == 2);
    certificate(30, 30, 0);
    assert(completed == 4 && accepted == 2);
    fail_ack = true;
    certificate(18, 1, 0);
    assert(completed == 5 && accepted == 2);
}
