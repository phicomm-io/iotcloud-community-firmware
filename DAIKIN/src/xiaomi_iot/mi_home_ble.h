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
#ifdef IOTCLOUD_BRY88_SCREEN
void miHomeBleReleaseForWeather(void);
#endif
void miHomeBlePoll(uint32_t now);
// Use NAN for unavailable readings. Temperature is in °C and CO₂ is in ppm.
void miHomeBleUpdate(float temperature, float humidity, float co2, float battery, float hcho, float tvocPpb);

bool miHomeBleStarted(void);
bool miHomeBleBound(void);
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
constexpr uint16_t kMiHomeBle3Pro = 0x9AB9;
constexpr uint16_t kMiHomeBleShuse = 0x6651;
void miHomeBleLoadProfile(bool existingInstallation);
uint16_t miHomeBleProductId();
bool miHomeBleChangeProfile(uint16_t product);

inline const char *miHomeBleDeviceName() {
  return miHomeBleProductId() == kMiHomeBleShuse ? "SS006" : "MJWSD07MMC";
}

// Both NimBLE backends use 0.625 ms advertising units.
struct MiHomeBleInterval {
  uint16_t minimum;
  uint16_t maximum;
};
inline MiHomeBleInterval miHomeBleInterval(bool bound, bool solicited) {
  if (solicited) return {48, 80};
  if (!bound) return {160, 320};
  if (miHomeBleProductId() == kMiHomeBleShuse) return {160, 240};
  return {800, 800};
}
#endif
