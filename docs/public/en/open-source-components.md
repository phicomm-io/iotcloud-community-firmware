# Open-source component notices

Community-maintained IoTCloud firmware code is licensed under GPL-3.0. Third-party components retain their own licenses. The [third-party notices](https://github.com/phicomm-io/iotcloud-community-firmware/blob/main/THIRD_PARTY_NOTICES.md) list licenses, copyrights and sources for firmware and build dependencies.

## Mi Home Bluetooth for Daikin G2 and G3

Mi Home Bluetooth has a separate build option. Standard firmware builds omit it by default. After installing a Mi Home build, open **Connection services** in the WebUI and enable **Mi Home Bluetooth**. [Build instructions](https://github.com/phicomm-io/iotcloud-community-firmware/tree/dev/DAIKIN)

| Component or reference project | Use in the firmware |
| --- | --- |
| [MIoT BLE SDK](https://github.com/haohaozi328-arch/miot-ble-sdk) | Implements the Mi Home Bluetooth protocol for pairing, GATT communication and data advertising. The SDK has a [separate noncommercial research license](https://github.com/haohaozi328-arch/miot-ble-sdk/blob/main/LICENSE). |
| [daikin-t3pro](https://github.com/MYHealer/daikin-t3pro) | Reference for product configuration, sensor mapping and permitted values. |
| [airm_daikin_ss006](https://github.com/Van64-A/airm_daikin_ss006) | Reference for Daikin BLE pairing and communication. |
| [daikin-air-sensor](https://github.com/louliangsheng/daikin-air-sensor) | Reference for device pins and particulate sensor protocols. |
