#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Mi Home BLE support for DAIKIN, adapted from louliangsheng/daikin-air-sensor
// and haohaozi328-arch/miot-ble-sdk. Product settings follow
// MYHealer/daikin-t3pro v1.0.0.
bool miHomeBleSetEnabled(bool enabled);
void miHomeBlePoll(uint32_t now);
// Use NAN for unavailable readings. Temperature is in °C and CO₂ is in ppm.
void miHomeBleUpdate(float temperature, float humidity, float co2, float battery);

bool miHomeBleStarted(void);
bool miHomeBleBound(void);
bool miHomeBleHasStoredBinding(void);
bool miHomeBlePairingActive(void);
bool miHomeBleRequestPhoneConnection(void);
bool miHomeBleForgetBinding(void);

// Called by the BLE backend when the host is ready / a peer interacts.
void miHomeBleOnHostSync(const uint8_t mac[6]);
void miHomeBleOnConnect(void);
void miHomeBleOnDisconnect(void);
void miHomeBleOnGattWrite(uint16_t chr, const uint8_t *data, size_t len);

#ifdef __cplusplus
}
constexpr char kMiHomeBleDeviceName[] = "MJWSD07MMC";
constexpr uint16_t kMiHomeBleProductId = 0x9AB9;
#endif
