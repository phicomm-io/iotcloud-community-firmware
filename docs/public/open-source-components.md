# 开源组件使用说明

IoTCloud 社区维护的固件代码采用 GPL-3.0。第三方组件沿用各自的许可证。固件和构建依赖的原始许可、版权和源码记录见 [第三方组件清单](https://github.com/phicomm-io/iotcloud-community-firmware/blob/main/THIRD_PARTY_NOTICES.md)。

## 大金 G2 / G3 米家蓝牙

米家蓝牙为独立构建选项。普通固件的构建默认关闭米家。米家固件刷入后，可在 WebUI 的「连接服务」开启「米家蓝牙」。[构建说明](https://github.com/phicomm-io/iotcloud-community-firmware/tree/dev/DAIKIN)

| 组件或参考项目 | 在固件中的用途 |
| --- | --- |
| [MIoT BLE SDK](https://github.com/haohaozi328-arch/miot-ble-sdk) | 米家蓝牙协议实现，用于配对、GATT 通信和数据广播。SDK 采用[独立的非商业研究许可](https://github.com/haohaozi328-arch/miot-ble-sdk/blob/main/LICENSE)。 |
| [daikin-t3pro](https://github.com/MYHealer/daikin-t3pro) | 参考设备产品配置、数据映射和取值范围。 |
| [airm_daikin_ss006](https://github.com/Van64-A/airm_daikin_ss006) | 参考大金设备的 BLE 绑定与通信流程。 |
| [daikin-air-sensor](https://github.com/louliangsheng/daikin-air-sensor) | 参考设备引脚与颗粒物传感器协议。 |
