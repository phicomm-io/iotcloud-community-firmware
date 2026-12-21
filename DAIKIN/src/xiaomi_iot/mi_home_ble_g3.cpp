#ifdef PHICOMM_MIOT_BLE
#include "mi_home_ble.h"

#ifdef IOTCLOUD_BRY88_SCREEN

#include <atomic>
#include <string.h>

#include "esp_bt.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_nimble_hci.h"
#include "host/ble_hs.h"
#include "host/ble_l2cap.h"
#include "host/util/util.h"
#include "os/os_mbuf.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

// The Arduino core releases the BT controller DRAM at startup when the weak
// btInUse() returns false. Referencing the strong implementation keeps that
// memory available for the native NimBLE controller we start below.
extern "C" bool btInUse();
static const bool kBtMemoryKept = btInUse();

namespace {

constexpr const char *TAG = "mi-home-ble";

ble_uuid16_t kServiceUuid{};
ble_uuid16_t kChar10Uuid{};
ble_uuid16_t kChar19Uuid{};
ble_uuid16_t kChar1AUuid{};
ble_uuid16_t kChar1BUuid{};
uint16_t handle10 = 0;
uint16_t handle19 = 0;
uint16_t handle1A = 0;
uint16_t handle1B = 0;

void setUuid(ble_uuid16_t &uuid, uint16_t value) {
  uuid.u.type = BLE_UUID_TYPE_16;
  uuid.value = value;
}

uint16_t notifyHandle(uint16_t chr) {
  if (chr == 0x0010) return handle10;
  if (chr == 0x0019) return handle19;
  if (chr == 0x001A) return handle1A;
  return 0;
}
std::atomic<uint16_t> connection{BLE_HS_CONN_HANDLE_NONE};
std::atomic<uint32_t> subscriptions{0};

uint32_t subscriptionBit(uint16_t handle) {
  if (handle == handle10) return 1;
  if (handle == handle19) return 2;
  if (handle == handle1A) return 4;
  return 0;
}

int gattAccess(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt,
               void *arg) {
  (void)arg;
  if (ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return BLE_ATT_ERR_READ_NOT_PERMITTED;
  if (conn == BLE_HS_CONN_HANDLE_NONE || conn != connection)
    return BLE_ATT_ERR_UNLIKELY;
  uint16_t length = OS_MBUF_PKTLEN(ctxt->om);
  if (length > 512) return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
  uint8_t data[512];
  uint16_t got = 0;
  if (ble_hs_mbuf_to_flat(ctxt->om, data, sizeof(data), &got) != 0)
    return BLE_ATT_ERR_UNLIKELY;
  if (attr != handle10 && attr != handle19 && attr != handle1A && attr != handle1B)
    return BLE_ATT_ERR_INVALID_HANDLE;
  miHomeBleOnGattWrite(ble_uuid_u16(ctxt->chr->uuid), data, got);
  return 0;
}

const struct ble_gatt_chr_def characteristics[] = {
    {.uuid = &kChar10Uuid.u,
     .access_cb = gattAccess,
     .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP |
              BLE_GATT_CHR_F_NOTIFY,
     .val_handle = &handle10},
    {.uuid = &kChar19Uuid.u,
     .access_cb = gattAccess,
     .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP |
              BLE_GATT_CHR_F_NOTIFY,
     .val_handle = &handle19},
    {.uuid = &kChar1AUuid.u,
     .access_cb = gattAccess,
     .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP |
              BLE_GATT_CHR_F_NOTIFY,
     .val_handle = &handle1A},
    {.uuid = &kChar1BUuid.u,
     .access_cb = gattAccess,
     .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
     .val_handle = &handle1B},
    {0},
};

const struct ble_gatt_svc_def services[] = {
    {.type = BLE_GATT_SVC_TYPE_PRIMARY,
     .uuid = &kServiceUuid.u,
     .characteristics = characteristics},
    {0},
};

int gapEvent(struct ble_gap_event *event, void *arg);

int advertise(const uint8_t *frame, size_t length, bool bound,
              bool solicited, const uint8_t mac[6], uint8_t counter) {
  if (connection != BLE_HS_CONN_HANDLE_NONE) return BLE_HS_EBUSY;
  if (!frame || length == 0) return BLE_HS_EINVAL;
  if (ble_gap_adv_active()) {
    const int rc = ble_gap_adv_stop();
    if (rc != 0 && rc != BLE_HS_EALREADY) return rc;
  }

  uint8_t serviceData[32];
  size_t serviceLength = 0;
  serviceData[serviceLength++] = 0x95;
  serviceData[serviceLength++] = 0xFE;
  memcpy(serviceData + serviceLength, frame, length);
  serviceLength += length;

  struct ble_hs_adv_fields fields;
  memset(&fields, 0, sizeof(fields));
  fields.uuids16 = &kServiceUuid;
  fields.num_uuids16 = 1;
  fields.uuids16_is_complete = 1;
  fields.svc_data_uuid16 = serviceData;
  fields.svc_data_uuid16_len = static_cast<uint8_t>(serviceLength);
  int rc = ble_gap_adv_set_fields(&fields);
  if (rc != 0) {
    ESP_LOGE(TAG, "advertising fields failed: %d (%u bytes)", rc,
             static_cast<unsigned>(serviceLength));
    return rc;
  }

  uint8_t manufacturer[16];
  size_t used = 0;
  manufacturer[used++] = 0x8F;
  manufacturer[used++] = 0x03;
  manufacturer[used++] = 0x30;
  manufacturer[used++] = bound ? 0x00 : 0x20;
  manufacturer[used++] = static_cast<uint8_t>(miHomeBleProductId() & 0xFF);
  manufacturer[used++] = static_cast<uint8_t>(miHomeBleProductId() >> 8);
  manufacturer[used++] = counter;
  for (unsigned i = 0; i < 6; i++) manufacturer[used++] = mac[i];
  manufacturer[used++] = 0x08;

  struct ble_hs_adv_fields response;
  memset(&response, 0, sizeof(response));
  response.name = reinterpret_cast<const uint8_t *>(miHomeBleDeviceName());
  response.name_len = strlen(miHomeBleDeviceName());
  response.name_is_complete = 1;
  response.mfg_data = manufacturer;
  response.mfg_data_len = static_cast<uint8_t>(used);
  rc = ble_gap_adv_rsp_set_fields(&response);
  if (rc != 0) {
    ESP_LOGW(TAG, "scan response failed: %d", rc);
    return rc;
  }

  struct ble_gap_adv_params params;
  memset(&params, 0, sizeof(params));
  params.conn_mode = BLE_GAP_CONN_MODE_UND;
  params.disc_mode = BLE_GAP_DISC_MODE_GEN;
  const auto interval = miHomeBleInterval(bound, solicited);
  params.itvl_min = interval.minimum;
  params.itvl_max = interval.maximum;
  rc = ble_gap_adv_start(BLE_OWN_ADDR_PUBLIC, nullptr, BLE_HS_FOREVER, &params,
                         gapEvent, nullptr);
  if (rc == 0) return 0;
  ESP_LOGE(TAG, "advertising start failed: %d", rc);
  return rc;
}

int gapEvent(struct ble_gap_event *event, void *arg) {
  (void)arg;
  switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
      if (event->connect.status == 0) {
        subscriptions = 0;
        connection = event->connect.conn_handle;
        miHomeBleOnConnect();
        ble_gap_adv_stop();
      } else {
        ESP_LOGW(TAG, "connect failed status=%d", event->connect.status);
      }
      return 0;
    case BLE_GAP_EVENT_DISCONNECT:
      if (event->disconnect.conn.conn_handle != connection) return 0;
      connection = BLE_HS_CONN_HANDLE_NONE;
      subscriptions = 0;
      miHomeBleOnDisconnect();
      return 0;
    case BLE_GAP_EVENT_SUBSCRIBE: {
      if (event->subscribe.conn_handle != connection) return 0;
      uint32_t bit = subscriptionBit(event->subscribe.attr_handle);
      if (event->subscribe.cur_notify)
        subscriptions.fetch_or(bit);
      else
        subscriptions.fetch_and(~bit);
      return 0;
    }
    default:
      return 0;
  }
}

void onReset(int reason) {
  const uint16_t peer = connection.exchange(BLE_HS_CONN_HANDLE_NONE);
  subscriptions = 0;
  if (peer != BLE_HS_CONN_HANDLE_NONE) miHomeBleOnDisconnect();
  ESP_LOGW(TAG, "host reset: %d", reason);
}

void onSync() {
  ble_hs_util_ensure_addr(0);
  // The identity MAC in MiBeacon frames is the over-the-air (LSB) order. The
  // efuse MAC is display order; miHomeBleOnHostSync reverses it exactly once.
  uint8_t address[6] = {};
  esp_read_mac(address, ESP_MAC_BT);
  miHomeBleOnHostSync(address);
}

void hostTask(void *) {
  nimble_port_run();
  nimble_port_freertos_deinit();
}

}  // namespace


extern "C" int miBleBackendBegin() {
  int priorStatus = static_cast<int>(esp_bt_controller_get_status());
  if (priorStatus == ESP_BT_CONTROLLER_STATUS_ENABLED)
    esp_bt_controller_disable();
  if (esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_IDLE)
    esp_bt_controller_deinit();
  esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT);
  esp_bt_controller_config_t controllerConfig = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
  esp_err_t controllerInit = esp_bt_controller_init(&controllerConfig);
  if (controllerInit != ESP_OK) {
    ESP_LOGE(TAG, "BT controller init failed: %d (prior %d)", controllerInit,
             priorStatus);
    return -1000 - priorStatus * 100 - static_cast<int>(controllerInit);
  }
  esp_err_t controllerEnable = esp_bt_controller_enable(ESP_BT_MODE_BLE);
  if (controllerEnable != ESP_OK) {
    ESP_LOGE(TAG, "BT controller enable failed: %d", controllerEnable);
    return -200 - static_cast<int>(controllerEnable);
  }
  esp_err_t hciInit = esp_nimble_hci_init();
  if (hciInit != ESP_OK) {
    ESP_LOGE(TAG, "NimBLE HCI init failed: %d", hciInit);
    return -300 - static_cast<int>(hciInit);
  }
  nimble_port_init();
  setUuid(kServiceUuid, 0xFE95);
  setUuid(kChar10Uuid, 0x0010);
  setUuid(kChar19Uuid, 0x0019);
  setUuid(kChar1AUuid, 0x001A);
  setUuid(kChar1BUuid, 0x001B);
  ble_hs_cfg.sync_cb = onSync;
  ble_hs_cfg.reset_cb = onReset;
  ble_svc_gap_init();
  ble_svc_gatt_init();
  ble_svc_gap_device_name_set(miHomeBleDeviceName());
  int count = ble_gatts_count_cfg(services);
  if (count != 0) {
    ESP_LOGE(TAG, "GATT count failed: %d", count);
    return -200 - count;
  }
  int added = ble_gatts_add_svcs(services);
  if (added != 0) {
    ESP_LOGE(TAG, "GATT add failed: %d", added);
    return -300 - added;
  }
  ble_att_set_preferred_mtu(247);
  nimble_port_freertos_init(hostTask);
  return 0;
}

extern "C" int miBleBackendAdvertise(const uint8_t *frame, size_t length,
                                     bool bound, bool solicited,
                                     const uint8_t mac[6], uint8_t counter) {
  if (!miHomeBleStarted()) return BLE_HS_EBUSY;
  return advertise(frame, length, bound, solicited, mac, counter);
}

extern "C" bool miBleBackendRelease() {
  if (!ble_hs_synced() || nimble_port_stop() != 0) return false;
  nimble_port_deinit();
  // Keep the controller's reserved BLE region available for the next init.
  esp_err_t err = esp_nimble_hci_and_controller_deinit();
  if (err != ESP_OK) ESP_LOGE(TAG, "BLE controller shutdown failed: %d", err);
  return true;  // The host is down even if the controller needs cleanup on init.
}

extern "C" bool miBleBackendStop() {
  if (ble_hs_synced() && ble_gap_adv_active()) {
    ble_gap_adv_stop();
    return false;
  }
  uint16_t peer = connection.load();
  if (peer == BLE_HS_CONN_HANDLE_NONE) return true;
  ble_gap_terminate(peer, BLE_ERR_REM_USER_CONN_TERM);
  return false;
}


extern "C" int miBleBackendNotify(uint16_t chr, const uint8_t *data,
                                  size_t length) {
  uint16_t peer = connection.load();
  if (!miHomeBleStarted() || peer == BLE_HS_CONN_HANDLE_NONE) return BLE_HS_ENOTCONN;
  uint16_t handle = notifyHandle(chr);
  if (!handle) return BLE_HS_ENOENT;
  if (!(subscriptions.load() & subscriptionBit(handle))) {
    ESP_LOGW(TAG, "notify chr=%04x before subscription", chr);
    return BLE_HS_EAPP;
  }
  uint16_t mtu = ble_att_mtu(peer);
  if (mtu < BLE_ATT_MTU_DFLT) return BLE_HS_ENOTCONN;
  if (length > static_cast<size_t>(mtu - 3)) {
    ESP_LOGW(TAG, "notify chr=%04x len=%u mtu=%u", chr,
             static_cast<unsigned>(length), mtu);
    return BLE_HS_EMSGSIZE;
  }

  // This ESP-IDF version names the server-side custom notify API ble_gattc_*.
  // NimBLE takes ownership of the mbuf and keeps this frame with its handle.
  struct os_mbuf *packet = ble_hs_mbuf_from_flat(data, static_cast<uint16_t>(length));
  int rc = packet ? ble_gattc_notify_custom(peer, handle, packet) : BLE_HS_ENOMEM;
  if (rc != 0)
    ESP_LOGW(TAG, "notify chr=%04x len=%u rc=%d", chr,
             static_cast<unsigned>(length), rc);
  return rc;
}

#endif  // IOTCLOUD_BRY88_SCREEN
#endif
