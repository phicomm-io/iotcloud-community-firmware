**自 v1.0.0 正式版以来的累计变更 / Changes since v1.0.0**

- **大金 G2 米家配对后无读数 / Daikin G2 readings missing after Mi Home pairing**。修复蓝牙广播中的设备地址，恢复已绑定 G2 向米家网关上报读数。问题由 [v1.1.0-beta.1](https://github.com/phicomm-io/iotcloud-community-firmware/releases/tag/v1.1.0-beta.1)（2026-12-11）引入。升级后，曾遇到此问题的 G2 需在米家删除旧设备条目，在设备 WebUI 清除米家配对，再重新添加。
  Correct the Bluetooth advertising address so a paired G2 can report sensor readings through a Mi Home gateway. The issue was introduced in v1.1.0-beta.1 on 2026-12-11. After upgrading an affected G2, remove its old entry from Mi Home, clear pairing on the device WebUI and add it again.

- **连接服务 / Connection services**。WebUI 可独立开关 HTTP、MQTT、局域网 UDP 和巴法。全新配置默认仅启用 HTTP。关闭 HTTP 后可在基础管理页重新开启。OTA、重新配网和米家配对期间会临时暂停相关服务，结束后按用户设置恢复。
  Toggle HTTP, MQTT, LAN UDP and Bemfa independently in the WebUI. Fresh configurations enable HTTP only. The basic management page can re-enable HTTP. OTA, Wi-Fi provisioning and Mi Home pairing pause applicable services and restore the configured state when they end.

- **大金 G2 / G3 米家版 / Daikin G2 / G3 Mi Home builds**。在「连接服务」中启用米家蓝牙后，可配对、上报传感器数据和清除配对。G3 在读数有效时上报实际电量。两个机型均提供独立的预构建下载和本地构建选项。
  The separate G2 and G3 builds support pairing, sensor reporting and clearing pairing when Mi Home Bluetooth is enabled under Connection Services. G3 reports actual battery readings when available. Both models have prebuilt downloads and local build options.

- **大金连接服务设置迁移 / Daikin connection service settings migration**。v1.1.0-beta.2 已修复从已发布的 RC 或 0.9 升级后首次保存服务开关失败的问题，并保留原有 Wi-Fi 和 MQTT 设置。问题由 v1.1.0-beta.1（2026-12-11）引入。
  v1.1.0-beta.2 fixed the first save of connection service settings after upgrading from a public RC or 0.9 build, preserving existing Wi-Fi and MQTT settings. The issue was introduced in v1.1.0-beta.1 on 2026-12-11.

- **大金 Wi-Fi 恢复与 G3 配网 / Daikin Wi-Fi recovery and G3 setup**。大金连接失败时会退避重试。G3 可在配网页提交 Wi-Fi 设置，验证局域网连接后保存，并显示 DHCP 分配的地址。G3 原厂 MCU 握手也可在尚无保存配置时启动。
  Daikin devices back off after Wi-Fi connection failures. G3 setup verifies the LAN connection before saving Wi-Fi settings and displays the address assigned by DHCP. The G3 stock MCU handshake also starts without saved configuration.

- **大金传感器与 G3 屏幕 / Daikin sensors and G3 screen**。改善原厂传感器补偿和颗粒物采样时效。G3 增加可配置的 TVOC 测量预热、首页与页面闲置策略，改善屏幕 UART 丢帧恢复和 MJPEG 转发，并增加校时备用服务器。部分显示能力需要配套的屏幕固件。
  Improve stock sensor compensation and particulate sample freshness. G3 adds configurable TVOC warm-up, a home page and per-page idle policies, improves screen UART recovery and MJPEG forwarding, and adds a time sync fallback server. Some display features require the matching screen firmware.

- **A1 与 Home Assistant / A1 and Home Assistant**。A1 接收 Home Assistant 从联动主题发送的控制命令。
  A1 accepts Home Assistant commands on linkage topics.

- **TC1 与 S30 功率 / TC1 and S30 power**。展示功率读数的采样时间和更新间隔信息。S30 在计量数据有效时保持最近一次功率读数，过期后清除。
  Expose power sample age and reporting interval. S30 retains the last power sample while the meter data is fresh and clears it on expiry.

- **Beta 和固件下载 / Beta and firmware downloads**。Beta 用于提前试用，RC 用于正式发布前验收。下载页提供独立的 G2、G3 米家版卡片，点入可下载 `.raw.bin`、`.signed.bin` 和 `.all.bin`。构建说明与参考仓库见 [开源组件使用说明](https://phicomm-io.github.io/guides/open-source-components.html)。
  Beta is for early testing and RC is for release qualification. Separate G2 and G3 Mi Home download cards offer raw OTA, signed OTA and full serial images. See the [open-source component notices](https://phicomm-io.github.io/guides/en/open-source-components.html) for build instructions and upstream references.

[完整提交对比 / Full comparison](https://github.com/phicomm-io/iotcloud-community-firmware/compare/v1.0.0...v1.1.0-beta.3)
