#ifdef PHICOMM_MIOT_BLE
#ifndef IOTCLOUD_HUB
#include "mi_home_ble.h"

#include <atomic>
#include <math.h>
#include <mutex>
#include <string.h>

#include <nvs.h>
#include <esp_random.h>
#include <Arduino.h>

#include "esp_log.h"

extern "C" void miot_port_esp32_crypto_init(void);

extern "C" {
#include "miot_ble/miot_auth.h"
#include "miot_ble/miot_beacon.h"
#include "miot_ble/miot_device.h"
}

// Implemented by the selected BLE backend.
extern "C" {
int miBleBackendBegin(void);
int miBleBackendAdvertise(const uint8_t *frame, size_t len, bool bound,
                          bool solicited, const uint8_t mac[6], uint8_t counter);
bool miBleBackendStop(void);
#ifdef IOTCLOUD_BRY88_SCREEN
bool miBleBackendRelease(void);
#endif
int miBleBackendNotify(uint16_t chr, const uint8_t *data, size_t len);
}

namespace {

constexpr const char *TAG = "mi-home-ble";
constexpr const char *kNvsNamespace = "t3pro";
constexpr const char *kNvsIdentity = "ident";
constexpr const char *kNvsCounter = "fcnt";
struct StoredBinding {
  uint16_t product;
  bool paired;
  miot_auth_identity_t identity;
};
uint16_t productId = kMiHomeBleShuse;
std::atomic<bool> profileChanging{false};
constexpr uint32_t kFrameGapMs = 1500;
constexpr uint32_t kShuseFrameGapMs = 600;
constexpr uint32_t kSpecGapMs = 5000;
constexpr uint32_t kShuseSpecGapMs = 1000;
constexpr uint32_t kPairingTimeoutMs = 90000;
// A gateway drops frames whose counter went backwards after a reboot.
constexpr uint32_t kBootJump = 20000;

miot_auth_t auth{};
// GATT callbacks and notification retries run in different tasks.
std::mutex authMutex;
miot_device_t dev{};
miot_port_t port{};
uint8_t macAir[6]{};
uint8_t frame[32]{};
size_t frameLen = 0;
uint32_t frameCounter = 1;
uint32_t lastAdvMs = 0;
uint32_t lastSpecMs = 0;
uint8_t initialSpecReports = 0;
size_t advSlot = 0;
std::atomic<bool> enabled{false}, started{false};
constexpr uint32_t kWakeMs = 120000;
std::atomic<uint32_t> wakeUntil{0};
std::atomic<bool> resumeAdvertising{false};

bool wakeActive(uint32_t now) {
  const uint32_t until = wakeUntil.load(std::memory_order_relaxed);
  return until && static_cast<int32_t>(until - now) > 0;
}
constexpr uint32_t kNewRegistrationPending = 1u << 10;
std::atomic<uint32_t> registrationEvents{0};
std::atomic<uint32_t> pairingStartedAt{0};
std::atomic<bool> hostReady{false}, connected{false};
std::atomic<bool> loggedIn{false};
bool boundState = false;
struct Property {
  uint8_t service;
  uint16_t id;
  uint8_t type;
  uint16_t object;
};

constexpr uint16_t kBatteryBeaconObject = 0x5003;
constexpr Property kProperties[] = {
    {7, 1001, MIOT_TYPE_FLOAT, MB_OBJ_TEMP_F32_5C},
    {7, 1002, MIOT_TYPE_U8, MB_OBJ_HUM_U8_5C},
    {8, 1029, MIOT_TYPE_U16, MB_OBJ_CO2_U16},
    {4, 1003, MIOT_TYPE_U8, kBatteryBeaconObject},
};
constexpr Property kShuseProperties[] = {
    {3, 1001, MIOT_TYPE_FLOAT, 0x4C01},
    {3, 1008, MIOT_TYPE_FLOAT, 0x4C08},
    {3, 1029, MIOT_TYPE_U16, 0x4C1D},
    {3, 1030, MIOT_TYPE_FLOAT, 0x4C1E},
    {3, 1031, MIOT_TYPE_FLOAT, 0x4C1F},
};
const Property *properties() {
  return productId == kMiHomeBleShuse ? kShuseProperties : kProperties;
}
constexpr size_t kPropertyCount = sizeof(kShuseProperties) / sizeof(kShuseProperties[0]);
constexpr size_t kBatterySlot = 3;
constexpr size_t kTvocSlot = 4;
size_t propertyCount() {
  return productId == kMiHomeBleShuse ? kPropertyCount : sizeof(kProperties) / sizeof(kProperties[0]);
}
std::atomic<float> sensorValues[kPropertyCount]{{25.0f}, {50.0f}, {400.0f}, {90.0f}, {0.0f}};

float boundedOrDefault(float value, float minimum, float maximum, float fallback) {
  if (!isfinite(value)) return fallback;
  return fminf(maximum, fmaxf(minimum, value));
}

bool specValue(size_t slot, miot_spec_value_t &out) {
  const float value = sensorValues[slot].load(std::memory_order_relaxed);
  if (!isfinite(value)) return false;
  const auto &property = properties()[slot];
  out.siid = property.service;
  out.piid = property.id;
  out.type = property.type;
  switch (property.type) {
    case MIOT_TYPE_U8: out.val.u8 = static_cast<uint8_t>(value); break;
    case MIOT_TYPE_U16: out.val.u16 = static_cast<uint16_t>(value); break;
    default: out.val.f = value; break;
  }
  return true;
}

bool readSpecProperty(void *, uint8_t siid, uint16_t piid, miot_spec_value_t *out) {
  for (size_t i = 0; i < propertyCount(); ++i) {
    if (properties()[i].service == siid && properties()[i].id == piid)
      return specValue(i, *out);
  }
  return false;
}

uint32_t portTime(void *) {
  return static_cast<uint32_t>(millis());
}

int portRandom(void *, uint8_t *out, size_t len) {
  esp_fill_random(out, len);
  return 0;
}

void registrationEvent(void *, miot_registration_event_t event) {
  if (event == MIOT_REG_STARTED) {
    const bool alreadyPending =
        registrationEvents.load(std::memory_order_relaxed) & kNewRegistrationPending;
    const uint32_t pending = (!auth.bound || alreadyPending) ? kNewRegistrationPending : 0;
    if (pending) pairingStartedAt.store(millis(), std::memory_order_relaxed);
    registrationEvents.store(event | pending, std::memory_order_release);
  } else {
    registrationEvents.fetch_or(event, std::memory_order_relaxed);
  }
}

bool persistIdentity(const miot_auth_identity_t *identity) {
  if (profileChanging) return false;
  nvs_handle_t handle;
  esp_err_t err = nvs_open(kNvsNamespace, NVS_READWRITE, &handle);
  if (err == ESP_OK) {
    const StoredBinding record{productId, true, *identity};
    err = nvs_set_blob(handle, kNvsIdentity, &record, sizeof(record));
    if (err == ESP_OK) err = nvs_commit(handle);
    nvs_close(handle);
  }
  if (err != ESP_OK) ESP_LOGW(TAG, "identity save failed: %d", (int)err);
  return err == ESP_OK;
}

void saveIdentity(void *, const miot_auth_identity_t *identity) {
  // Standard registration can offer the new identity before sending REG_OK.
  if (!(registrationEvents.load(std::memory_order_relaxed) & kNewRegistrationPending))
    persistIdentity(identity);
}

int notifyAuthResult(void *, const uint8_t *data, size_t len) {
  const uint32_t events = registrationEvents.load(std::memory_order_relaxed);
  const bool completesLogin = len == 4 && data[0] == MIOT_AUTH_R_LOGIN_OK;
  const bool completesRegistration =
      len == 4 && data[0] == MIOT_AUTH_R_REG_OK &&
      (events & MIOT_REG_CERT_RECEIVED);
  const bool pending = events & kNewRegistrationPending;
  if (completesRegistration && pending && !(events & MIOT_REG_DID_DECODED))
    return -1;

  const int result = miBleBackendNotify(0x0010, data, len);
  // Auth and GATT writes share the lock, including the first encrypted request.
  if (completesLogin && result == 0) {
    miot_device_set_session_keys(&dev, miot_auth_session_keys(&auth));
    lastSpecMs = 0;
    // The SS006 app can subscribe after login has already completed.
    initialSpecReports = productId == kMiHomeBleShuse ? 3 : 0;
    loggedIn = true;
  }
  if (completesRegistration && result == 0 && pending && persistIdentity(&auth.id))
    registrationEvents.fetch_and(~kNewRegistrationPending, std::memory_order_relaxed);
  return result;
}

bool loadIdentity(void *, miot_auth_identity_t *identity) {
  nvs_handle_t handle;
  if (nvs_open(kNvsNamespace, NVS_READONLY, &handle) != ESP_OK) return false;
  StoredBinding record{};
  size_t size = sizeof(record);
  esp_err_t err = nvs_get_blob(handle, kNvsIdentity, &record, &size);
  nvs_close(handle);
  if (err != ESP_OK) return false;
  if (size == sizeof(*identity) && productId == kMiHomeBle3Pro) {
    memcpy(identity, &record, size);
    return true;
  }
  if (size != sizeof(record) || !record.paired || record.product != productId) return false;
  *identity = record.identity;
  return true;
}

void loadCounter() {
  nvs_handle_t handle;
  uint32_t stored = 1;
  if (nvs_open(kNvsNamespace, NVS_READONLY, &handle) == ESP_OK) {
    if (nvs_get_u32(handle, kNvsCounter, &stored) != ESP_OK) stored = 1;
    nvs_close(handle);
  }
  frameCounter = stored + kBootJump;
  if (nvs_open(kNvsNamespace, NVS_READWRITE, &handle) != ESP_OK) return;
  nvs_set_u32(handle, kNvsCounter, frameCounter);
  nvs_commit(handle);
  nvs_close(handle);
}

void saveCounter() {
  nvs_handle_t handle;
  if (nvs_open(kNvsNamespace, NVS_READWRITE, &handle) != ESP_OK) return;
  nvs_set_u32(handle, kNvsCounter, frameCounter);
  nvs_commit(handle);
  nvs_close(handle);
}

void buildFrame(uint32_t now) {
  if (!hostReady) return;
  miot_beacon_cfg_t config{};
  config.pid = productId;
  memcpy(config.mac_air, macAir, sizeof(macAir));

  if (!miHomeBleBound()) {
    int length = miot_beacon_frame_hello(&config, frameCounter, 2, frame,
                                         sizeof(frame));
    if (length < 0) {
      frameLen = 0;
      return;
    }
    // Solicited: the App waits for this bit before it starts connecting.
    frame[1] = 0x2A;
    frameLen = static_cast<size_t>(length);
    return;
  }

  memcpy(config.beacon_key, auth.id.bind_key, 16);
  miot_spec_value_t value{};
  size_t slot = advSlot;
  if (productId == kMiHomeBleShuse) {
    // Skip absent sensors without leaving a gap in gateway coverage.
    while (!specValue(slot, value)) {
      slot = (slot + 1) % kPropertyCount;
      if (slot == advSlot) {
        frameLen = 0;
        return;
      }
    }
    advSlot = (slot + 1) % kPropertyCount;
  } else {
    // The third 3 Pro slot alternates between CO₂ and available battery data.
    advSlot = (slot + 1) % 3;
    if (slot == 2 && frameCounter % 2 == 0 && specValue(kBatterySlot, value))
      slot = kBatterySlot;
    if (!specValue(slot, value)) {
      frameLen = 0;
      return;
    }
  }
  uint8_t objects[7];
  const uint16_t object = properties()[slot].object;
  size_t used;
  switch (value.type) {
    case MIOT_TYPE_U8: used = miot_beacon_obj_u8(objects, object, value.val.u8); break;
    case MIOT_TYPE_U16: used = miot_beacon_obj_u16(objects, object, value.val.u16); break;
    default: used = miot_beacon_obj_f32(objects, object, value.val.f); break;
  }
  int length = miot_beacon_frame_v5_nomac(&config, frameCounter, objects, used,
                                          frame, sizeof(frame));
  if (length < 0) {
    frameLen = 0;
    return;
  }
  if (wakeActive(now)) frame[1] |= 0x02;
  frameLen = static_cast<size_t>(length);
}

void startAdvertising(uint32_t now) {
  if (!enabled || !hostReady || connected) return;
  lastAdvMs = now;
  if (frameLen == 0) {
    miBleBackendStop();
    return;
  }
  const bool bound = miHomeBleBound();
  const bool solicited = (frame[1] & 0x02) != 0;
  miBleBackendAdvertise(frame, frameLen, bound, solicited, macAir,
                        static_cast<uint8_t>(frameCounter));

}

bool authCommand(const uint8_t *data, size_t len) {
  if (len == 1 && data[0] == 0xA4) return true;
  if (len != 4) return false;
  if (data[1] || data[2] || data[3]) return false;
  return data[0] == 0x24 || (data[0] & 0x7F) == 0x22;
}

void specReport() {
  miot_spec_value_t values[kPropertyCount]{};
  size_t count = 0;
  for (size_t i = 0; i < propertyCount(); ++i) {
    if (specValue(i, values[count])) ++count;
  }
  if (count) miot_device_send_props_changed(&dev, values, count);
}

}  // namespace

uint16_t miHomeBleProductId() { return productId; }

void miHomeBleLoadProfile(bool existingInstallation) {
  nvs_handle_t handle;
  StoredBinding record{};
  size_t size = sizeof(record);
  esp_err_t err = nvs_open(kNvsNamespace, NVS_READONLY, &handle);
  if (err == ESP_OK) {
    err = nvs_get_blob(handle, kNvsIdentity, &record, &size);
    nvs_close(handle);
  }
  if (err == ESP_OK && size == sizeof(record) &&
      (record.product == kMiHomeBle3Pro || record.product == kMiHomeBleShuse)) {
    productId = record.product;
  } else if (existingInstallation ||
             (err == ESP_OK && size == sizeof(miot_auth_identity_t))) {
    productId = kMiHomeBle3Pro;
  }
  // Every property is mandatory for the Mi Home model.  Seed the selected
  // profile before BLE can answer a read or emit its first advertisement.
  sensorValues[0].store(25.0f, std::memory_order_relaxed);
  sensorValues[1].store(50.0f, std::memory_order_relaxed);
  sensorValues[2].store(400.0f, std::memory_order_relaxed);
  sensorValues[3].store(productId == kMiHomeBleShuse ? 0.0f : 90.0f,
                        std::memory_order_relaxed);
  sensorValues[4].store(0.0f, std::memory_order_relaxed);
  // Record the first-boot choice before configuration can be saved.
  if (err == ESP_ERR_NVS_NOT_FOUND) miHomeBleChangeProfile(productId);
  profileChanging = false;
}

bool miHomeBleChangeProfile(uint16_t product) {
  std::lock_guard<std::mutex> lock(authMutex);
  nvs_handle_t handle;
  esp_err_t err = nvs_open(kNvsNamespace, NVS_READWRITE, &handle);
  if (err != ESP_OK) return false;
  const StoredBinding record{product, false, {}};
  err = nvs_set_blob(handle, kNvsIdentity, &record, sizeof(record));
  if (err == ESP_OK) err = nvs_commit(handle);
  nvs_close(handle);
  if (err != ESP_OK) return false;
  profileChanging = true;
  return true;
}

static void initProfile() {
  miot_port_esp32_crypto_init();
  loadCounter();

  port.send_notify = [](void *, const uint8_t *data, size_t len) {
    return miBleBackendNotify(0x0010, data, len);
  };
  port.time_now = portTime;
  port.random = portRandom;

  miot_device_init(&dev, &port);
  miot_device_attach(&dev, nullptr, 0, readSpecProperty, nullptr, nullptr);

  miot_auth_port_t authPort{};
  authPort.notify_0010 = notifyAuthResult;
  authPort.notify_0019 = [](void *, const uint8_t *data, size_t len) {
    return miBleBackendNotify(0x0019, data, len);
  };
  authPort.save = saveIdentity;
  authPort.load = loadIdentity;
  authPort.random = portRandom;
  authPort.registration_event = registrationEvent;
  miot_auth_init(&auth, &authPort);

  miot_auth_prepare(&auth);
}

#ifdef IOTCLOUD_BRY88_SCREEN
void miHomeBleReleaseForWeather() {
  if (!enabled && started && !connected && miBleBackendRelease()) {
    started = false;
    hostReady = false;
    ++frameCounter;
  }
}
#endif

static void begin() {
  if (started) return;
  // Recreate only the radio stack after weather. Keep the live identity,
  // sensor values and beacon counter across these short pauses.
  static bool initialized = false;
  if (!initialized) {
    initProfile();
    initialized = true;
  }
  started = true;
  int backend = miBleBackendBegin();
  if (backend != 0) {
    ESP_LOGE(TAG, "BLE backend failed: %d", backend);
    started = false;
    return;
  }
}


bool miHomeBleSetEnabled(bool wanted) {
  bool wasEnabled = enabled.exchange(wanted);
  if (wanted) {
    if (!wasEnabled) {
      lastAdvMs = 0;
      begin();
    }
    return started;
  }
  return !started || miBleBackendStop();
}

void miHomeBlePoll(uint32_t now) {
  if (!miHomeBleStarted()) return;
  bool authFailed = false;
  {
    std::lock_guard<std::mutex> lock(authMutex);
    if (connected) {
      miot_auth_poll(&auth, now);
      authFailed = auth.tx_failed;
    }
  }
  if (authFailed) {
    miBleBackendStop();
    return;
  }

  const bool shuse = productId == kMiHomeBleShuse;
  const bool bound = miHomeBleBound();
  if (bound != boundState) {
    boundState = bound;
    advSlot = 0;
    buildFrame(now);
    if (!connected) startAdvertising(now);
  }

  if (connected) {
    if ((registrationEvents.load(std::memory_order_relaxed) & kNewRegistrationPending) &&
        !miHomeBlePairingActive()) {
      miBleBackendStop();
      return;
    }
    std::lock_guard<std::mutex> lock(authMutex);
    const uint32_t steadyGap = shuse ? kShuseSpecGapMs : kSpecGapMs;
    const uint32_t specGap = initialSpecReports == 2 ? 300 :
                             initialSpecReports == 1 ? 700 : steadyGap;
    if (connected && loggedIn && (lastSpecMs == 0 || now - lastSpecMs >= specGap)) {
      lastSpecMs = now;
      if (initialSpecReports) --initialSpecReports;
      specReport();
    }
    return;
  }

  if (!hostReady) return;
  const bool wakeChanged = bound && frameLen &&
      wakeActive(now) != ((frame[1] & 0x02) != 0);
  const uint32_t frameGap = bound && shuse ? kShuseFrameGapMs : kFrameGapMs;
  if (!resumeAdvertising.exchange(false) && !wakeChanged && lastAdvMs != 0 &&
      now - lastAdvMs < frameGap) return;
  if (!boundState) {
    // The unbound heartbeat is also the scan response the App filters on.
    buildFrame(now);
    startAdvertising(now);
    frameCounter++;
    return;
  }
  frameCounter++;
  // Keep counter checkpoints at roughly 15 seconds despite faster rotation.
  if (frameCounter % (shuse ? 25 : 10) == 0) saveCounter();
  buildFrame(now);
  startAdvertising(now);
}

void miHomeBleUpdate(float temperature, float humidity, float co2, float battery, float hcho, float tvocPpb) {
  const bool shuse = productId == kMiHomeBleShuse;
  bool changed = false;
  const auto update = [&](size_t slot, float value) {
    const float previous = sensorValues[slot].exchange(value, std::memory_order_relaxed);
    if (isfinite(value) && previous != value) changed = true;
  };
  const float temperatureDefault = 25.0f;
  const float safeTemperature = boundedOrDefault(temperature, shuse ? -30.0f : -40.0f,
                                                 shuse ? 100.0f : 85.0f,
                                                 temperatureDefault);
  update(0, roundf(safeTemperature * 10.0f) / 10.0f);

  const float safeHumidity = boundedOrDefault(humidity, 0.0f, 100.0f, 50.0f);
  update(1, shuse ? safeHumidity : roundf(safeHumidity));

  const float co2Limit = shuse ? 8000.0f : 65535.0f;
  update(2, boundedOrDefault(co2, 0.0f, co2Limit, 400.0f));

  if (shuse) {
    // Match the SS006 reference firmware's SGP30 conversion and 0.01 mg/m³ steps.
    const float mg = boundedOrDefault(tvocPpb * 0.003f, 0.0f, 2.0f, 0.0f);
    update(kTvocSlot, roundf(mg * 100.0f) / 100.0f);
    update(kBatterySlot, boundedOrDefault(hcho, 0.0f, 2.0f, 0.0f));
  } else {
    update(kBatterySlot, boundedOrDefault(battery, 0.0f, 100.0f, 90.0f));
  }
  if (shuse && changed) wakeUntil.store(millis() + kWakeMs, std::memory_order_relaxed);
}

bool miHomeBleStarted() { return enabled && started && !profileChanging; }
bool miHomeBlePairingActive() {
  if (!(registrationEvents.load(std::memory_order_acquire) & kNewRegistrationPending))
    return false;
  return millis() - pairingStartedAt.load(std::memory_order_relaxed) < kPairingTimeoutMs;
}
bool miHomeBleBound() {
  std::lock_guard<std::mutex> lock(authMutex);
  return auth.bound && !(registrationEvents.load(std::memory_order_relaxed) &
                         kNewRegistrationPending);
}
bool miHomeBleRequestPhoneConnection() {
  if (!miHomeBleStarted() || !miHomeBleBound()) return false;
  wakeUntil.store(millis() + kWakeMs, std::memory_order_relaxed);
  return true;
}

bool miHomeBleForgetBinding() {
  nvs_handle_t handle;
  esp_err_t err = nvs_open(kNvsNamespace, NVS_READWRITE, &handle);
  if (err == ESP_OK) {
    const StoredBinding record{productId, false, {}};
    err = nvs_set_blob(handle, kNvsIdentity, &record, sizeof(record));
    if (err == ESP_OK) {
      err = nvs_erase_key(handle, kNvsCounter);
      if (err == ESP_ERR_NVS_NOT_FOUND) err = ESP_OK;
    }
    if (err == ESP_OK) err = nvs_commit(handle);
    nvs_close(handle);
  }
  if (err != ESP_OK) return false;
  {
    std::lock_guard<std::mutex> lock(authMutex);
    memset(&auth.id, 0, sizeof(auth.id));
    auth.bound = 0;
    miot_auth_on_disconnect(&auth);
    registrationEvents.fetch_and(~kNewRegistrationPending, std::memory_order_relaxed);
    loggedIn = false;
    miot_device_session_reset(&dev);
  }
  if (started) miBleBackendStop();
  boundState = false;
  wakeUntil = 0;
  lastAdvMs = 0;
  frameCounter = 1;
  buildFrame(millis());
  return true;
}

void miHomeBleOnHostSync(const uint8_t mac[6]) {
  for (unsigned i = 0; i < 6; i++) macAir[i] = mac[5 - i];
  hostReady = true;
  advSlot = 0;
  boundState = miHomeBleBound();
  buildFrame(millis());
  startAdvertising(millis());
}

void miHomeBleOnConnect() {
  connected = true;
}

void miHomeBleOnDisconnect() {
  std::lock_guard<std::mutex> lock(authMutex);
  const uint32_t events = registrationEvents.load(std::memory_order_relaxed);
  if (events & kNewRegistrationPending) {
    memset(&auth.id, 0, sizeof(auth.id));
    auth.bound = 0;
    registrationEvents.store(0, std::memory_order_relaxed);
  }
  if (productId == kMiHomeBleShuse) {
    wakeUntil.store(millis() + kWakeMs, std::memory_order_relaxed);
    resumeAdvertising = true;
  }
  connected = false;
  loggedIn = false;
  miot_auth_on_disconnect(&auth);
  miot_device_session_reset(&dev);
}

void miHomeBleOnGattWrite(uint16_t chr, const uint8_t *data, size_t len) {
  if (!miHomeBleStarted() || !data || !len) return;
  std::lock_guard<std::mutex> lock(authMutex);
  switch (chr) {
    case 0x0010:
      if (authCommand(data, len)) {
        if (data[0] == MIOT_AUTH_CMD_LOGIN && !auth.rx_paused && !auth.tx_failed) {
          loggedIn = false;
          miot_device_session_reset(&dev);
        }
        miot_auth_on_0010(&auth, data, len);
        break;
      }
      [[fallthrough]];
    case 0x001A:
    case 0x001B:
      miot_device_on_rx(&dev, data, len);
      break;
    case 0x0019:
      miot_auth_on_0019(&auth, data, len);
      break;
    default:
      break;
  }
}

#endif
#endif
