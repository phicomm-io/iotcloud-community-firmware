#ifdef PHICOMM_MIOT_BLE
#include "mi_home_ble.h"

#if !defined(IOTCLOUD_BRY88_SCREEN) && !defined(IOTCLOUD_HUB)

#include <string.h>

#include <NimBLEDevice.h>

namespace {

NimBLEServer *server = nullptr;
NimBLECharacteristic *characteristic10 = nullptr;
NimBLECharacteristic *characteristic19 = nullptr;
NimBLECharacteristic *characteristic1A = nullptr;
NimBLECharacteristic *characteristic1B = nullptr;
NimBLEAdvertising *advertising = nullptr;
uint16_t connection = BLE_HS_CONN_HANDLE_NONE;

class ServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *, NimBLEConnInfo &info) override {
    connection = info.getConnHandle();
    miHomeBleOnConnect();
  }
  void onDisconnect(NimBLEServer *, NimBLEConnInfo &, int) override {
    connection = BLE_HS_CONN_HANDLE_NONE;
    miHomeBleOnDisconnect();
  }
};

class CharacteristicCallbacks : public NimBLECharacteristicCallbacks {
 public:
  explicit CharacteristicCallbacks(uint16_t chr) : chr_(chr) {}
  void onWrite(NimBLECharacteristic *characteristic, NimBLEConnInfo &) override {
    const NimBLEAttValue value = characteristic->getValue();
    miHomeBleOnGattWrite(chr_, value.data(), value.length());
  }

 private:
  uint16_t chr_;
};

ServerCallbacks serverCallbacks;
CharacteristicCallbacks callbacks10(0x0010);
CharacteristicCallbacks callbacks19(0x0019);
CharacteristicCallbacks callbacks1A(0x001A);
CharacteristicCallbacks callbacks1B(0x001B);

NimBLECharacteristic *makeCharacteristic(NimBLEService *service, uint16_t uuid,
                                         NimBLECharacteristicCallbacks *callbacks,
                                         bool notify) {
  uint32_t properties = NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR;
  if (notify) properties |= NIMBLE_PROPERTY::NOTIFY;
  auto *characteristic = service->createCharacteristic(NimBLEUUID(uuid), properties);
  characteristic->setCallbacks(callbacks);
  return characteristic;
}

}  // namespace

extern "C" int miBleBackendBegin() {
  if (!NimBLEDevice::init(miHomeBleDeviceName())) return -1;
  NimBLEDevice::setMTU(247);
  server = NimBLEDevice::createServer();
  if (!server) return -1;
  server->setCallbacks(&serverCallbacks);
  server->advertiseOnDisconnect(false);

  NimBLEService *service = server->createService(NimBLEUUID((uint16_t)0xFE95));
  if (!service) return -1;
  characteristic10 = makeCharacteristic(service, 0x0010, &callbacks10, true);
  characteristic19 = makeCharacteristic(service, 0x0019, &callbacks19, true);
  characteristic1A = makeCharacteristic(service, 0x001A, &callbacks1A, true);
  characteristic1B = makeCharacteristic(service, 0x001B, &callbacks1B, false);
  server->start();

  advertising = NimBLEDevice::getAdvertising();
  if (!advertising) return -1;
  advertising->enableScanResponse(true);

  uint8_t address[6];
  const NimBLEAddress bleAddress = NimBLEDevice::getAddress();
  const uint8_t *value = bleAddress.getVal();
  for (unsigned i = 0; i < 6; i++) address[i] = value[5 - i];
  miHomeBleOnHostSync(address);
  return 0;
}

extern "C" int miBleBackendAdvertise(const uint8_t *frame, size_t length,
                                     bool bound, bool solicited,
                                     const uint8_t mac[6], uint8_t counter) {
  if (!miHomeBleStarted() || !advertising || server->getConnectedCount()) return -1;
  advertising->stop();

  NimBLEAdvertisementData data;
  data.addServiceUUID(NimBLEUUID((uint16_t)0xFE95));
  data.setServiceData(NimBLEUUID((uint16_t)0xFE95), frame, length);
  advertising->setAdvertisementData(data);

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

  NimBLEAdvertisementData response;
  response.setName(miHomeBleDeviceName());
  response.setManufacturerData(manufacturer, used);
  advertising->setScanResponseData(response);

  advertising->setConnectableMode(BLE_GAP_CONN_MODE_UND);
  advertising->setDiscoverableMode(BLE_GAP_DISC_MODE_GEN);
  const auto interval = miHomeBleInterval(bound, solicited);
  advertising->setMinInterval(interval.minimum);
  advertising->setMaxInterval(interval.maximum);
  if (!advertising->start()) return -1;
  return 0;
}

extern "C" bool miBleBackendStop() {
  if (advertising && advertising->isAdvertising()) {
    advertising->stop();
    return false;
  }
  if (!server || !server->getConnectedCount()) return true;
  for (uint16_t peer : server->getPeerDevices()) server->disconnect(peer);
  return false;
}

extern "C" int miBleBackendNotify(uint16_t chr, const uint8_t *data,
                                  size_t length) {
  if (connection == BLE_HS_CONN_HANDLE_NONE) return -1;
  NimBLECharacteristic *characteristic = nullptr;
  switch (chr) {
    case 0x0010:
      characteristic = characteristic10;
      break;
    case 0x0019:
      characteristic = characteristic19;
      break;
    case 0x001A:
      characteristic = characteristic1A;
      break;
    default:
      return -1;
  }
  if (!characteristic) return -1;
  const uint16_t mtu = server->getPeerMTU(connection);
  size_t limit = mtu > 3 ? mtu - 3 : 20;
  if (length > limit) return -1;
  return characteristic->notify(data, length, connection) ? 0 : -1;
}

#endif
#endif
