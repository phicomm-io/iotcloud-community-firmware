# Release Log

各版本的功能、修复与升级要求。

## v1.1.3-beta.1

- **修复大金 G3 甲醛读数缺失 / Fix missing formaldehyde readings on Daikin G3**。装有 BRY88HB111 甲醛模块的 G3，请将主控（标准版或米家版）和屏幕固件一并升级。预热完成后，可在屏幕、设备网页和 Home Assistant 查看甲醛浓度。网页的屏幕预览和图表也支持甲醛。
  If your G3 has the BRY88HB111 formaldehyde module, update both the main firmware (standard or Mi Home) and the screen firmware. After warm-up, you can view formaldehyde readings on the screen, in the web interface and in Home Assistant. The web interface also supports formaldehyde in the screen preview and charts.

## v1.1.2-beta.5

- **修复大金 G3 户外天气刷新失败 / Fix outdoor weather refreshes on Daikin G3**。G3 在请求天气前会短暂暂停 MQTT、UDP 和米家蓝牙，按需释放内存，缓解 `insufficient_byte_heap` 导致的天气缺失。刷新结束后服务自动恢复。开机时若内存仍不足，设备会在 30 秒后首次重试。米家版实测通过 Open-Meteo 自动重试、手动刷新和保存设置后的刷新。
  G3 briefly pauses MQTT, UDP and Mi Home Bluetooth to free memory before fetching weather data. This helps prevent missing weather data due to `insufficient_byte_heap`. Services resume after the refresh. If memory is still low at startup, the first retry runs after 30 seconds. On a Mi Home device, Open-Meteo updates succeeded on automatic retry, on manual refresh and after saving settings.

## v1.1.2-beta.4

- **修复米家实时数据无效 / Keep Mi Home live data valid**。大金 G1、G2、G3 米家版为必需的传感器属性提供合法初始值，并对温度、湿度、CO₂、甲醛、TVOC 和电量进行范围限制，避免米家收到 `NaN` 后拒绝显示实时数据。
  Daikin G1, G2 and G3 Mi Home builds now seed required sensor properties with legal values and clamp temperature, humidity, CO₂, formaldehyde, TVOC and battery readings to valid ranges, preventing Mi Home from rejecting live data after receiving `NaN`.

## v1.1.2-beta.2

- **加快树色读数更新 / Faster Shuse updates**。大金 G1、G2、G3 米家版选择树色 SS006 后，蓝牙直连的常规推送间隔从 5 秒缩短到 1 秒。读数变化时，设备会加快向蓝牙网关广播。
  With the Shuse SS006 profile, Daikin G1, G2 and G3 Mi Home builds send readings every second over a direct Bluetooth connection, up from once every five seconds. They also advertise more frequently to Bluetooth gateways when readings change.
- **修复树色实时读数缺失 / Restore missing Shuse readings**。修复大金 G2、G3 米家版使用树色 SS006 时，部分设备在米家中只能查看历史记录、看不到当前读数的问题。
  Fixed an issue where Mi Home showed only historical data for some Daikin G2 and G3 devices using the Shuse SS006 profile.

## v1.1.2-beta.1

- **弱网下减少 MQTT 重连 / Fewer MQTT retries on unstable networks**。A1、TC1、M1 和 S30M-V1B 在连接反复中断时逐步延长重试间隔，并错开重连时间。连续在线一分钟后恢复快速重连。
  A1, TC1, M1 and S30M-V1B gradually space out and stagger MQTT retries after repeated disconnects. Fast retries resume after one minute online.
- **修复树色实时读数缺失 / Restore live readings for Shuse**。大金 G1、G2、G3 米家版选择树色 SS006 后，蓝牙登录成功时会补发实时读数，修复米家中只有历史数据的问题。
  Daikin G1, G2 and G3 Mi Home builds resend current readings after Bluetooth login with the Shuse SS006 profile so the app can show live values alongside history.
- **减少网页繁忙提示 / Reduce busy responses in the web interface**。大金 G1、G2、G3 米家版降低了网页请求的内存占用。MQTT 消息积压时暂停周期上报，积压消退后发送最新读数。
  Daikin G1, G2 and G3 Mi Home builds use less memory for web requests. They pause periodic reports when MQTT messages back up and send the latest readings once the backlog clears.
- **修复 G3 屏幕设置保存失败 / Fix repeated G3 screen settings changes**。修复大金 G3 连续修改屏幕设置时保存失败的问题。
  Daikin G3 now saves screen settings reliably when you make several changes in succession.

## v1.1.1-beta.5

- **修复树色档案的 TVOC 上报 / Fix TVOC reporting for the Shuse profile**。大金 G2、G3 米家版选择树色 SS006 后，会上报有效的 TVOC 浓度。
  Daikin G2 and G3 Mi Home builds report valid TVOC concentrations when set to the Shuse SS006 profile.

## v1.1.1-beta.4

- **大金米家版支持树色空气检测仪（BLE） / Shuse Air Quality Monitor (BLE) support**。G1、G2、G3 米家版在「设置 → 连接服务」开启米家蓝牙后，可选择米家智能温湿度计 3 Pro 或树色 SS006，并查看各型号支持的读数。OTA 升级保留现有型号和配对，首次安装默认使用树色。
  Daikin G1, G2 and G3 Mi Home builds let you choose the Mi Home Temperature and Humidity Monitor 3 Pro or Shuse SS006 and see their available readings. Enable Mi Home Bluetooth under Settings → Connection services. OTA updates preserve the existing profile and pairing. First-time installs default to Shuse.
- **切换型号 / Switching profiles**。切换时设备清除本机配对并重启。请在米家 App 删除旧设备，再添加新型号。
  Switching clears the pairing on the device and restarts it. Remove the old entry in the Mi Home app, then add the new model.

## v1.1.1-beta.3

**自 v1.0.0 正式版以来的累计变更 / Changes since v1.0.0**

- **大金 G3 米家版在线升级 / Daikin G3 Mi Home online updates**。修复在线升级后变回普通版的问题。旧版用户请先在设备管理页手动上传 `daikin_BRY88BBA15G-mi-home.signed.bin`。此后在线升级只会选择米家版。首个受影响的预编译版本为 v1.1.0-beta.2（2026-12-11）。
  Fixes online updates switching Mi Home devices to the standard edition. On older builds, first upload `daikin_BRY88BBA15G-mi-home.signed.bin` in the device WebUI. Future online updates will select only Mi Home images. The first affected prebuilt release was v1.1.0-beta.2 (2026-12-11).

- **大金手动切换固件 / Switching Daikin editions manually**。手动上传同型号的目标签名包即可切换版本。G2 支持普通版、米家版和中枢版互切。旧中枢版请先升级到本版中枢固件，再切换。G1 和 G3 支持普通版与米家版互切。
  Upload a signed package for the same model to switch editions. G2 supports Standard, Mi Home and Hub. On an older Hub build, update to this Hub release first. G1 and G3 can switch between Standard and Mi Home.

- **大金 G1（BRY88AA151K）实验支持 / Experimental Daikin G1 (BRY88AA151K) support**。新增普通版和米家版，支持温湿度、颗粒物、CO₂ 和 VOC 等级。VOC 预热约 5 分钟，等级为 1、2、4。G1 实机和原厂分区仍待验证。首次安装请先备份 Flash，再用串口将 AA 完整镜像写入 0x0。
  Standard and Mi Home builds show temperature, humidity, particulate matter, CO₂ and VOC levels. VOC readings use levels 1, 2 and 4 after about five minutes of warm-up. G1 hardware and the original partition layout await verification. Back up flash before the first installation and write the AA full image at 0x0 over serial.

- **大金 G2（BRY88AB151K）升级 / Daikin G2 (BRY88AB151K) upgrades**。G2 普通版、Hub 版和米家版文件名由 AX 改回 AB。已安装旧 AX 固件的 G2 可直接上传对应版本的 AB 签名包。G1 和 G2 分开下载，设备会在擦除前拒绝另一型号的 OTA 包。
  G2 standard, Hub and Mi Home filenames now use AB. G2 devices running an older AX build can upload the matching signed AB package directly. G1 and G2 have separate downloads and reject cross-model OTA packages before erasing flash.

- **固件下载页 / Firmware downloads**。下载页默认展开测试版，可分别查看版本变化和校验文件。
  The download page opens the beta section by default and shows release changes and checksums separately.

- **大金米家版蓝牙认证 / Daikin Mi Home Bluetooth authentication**。修复 G2、G3 米家版在蓝牙发送失败时丢失认证通知的问题。设备按原顺序重试，连续失败后断开并清理队列。Android 米家在 v1.1.0-beta.3 上报告的「标准认证失败（-55）」仍待手机实测确认。
  G2 and G3 Mi Home builds now retry failed authentication notifications in order and clear the queue on disconnect after repeated failures. The Android Mi Home authentication error (−55) reported on v1.1.0-beta.3 still needs confirmation on a phone.

- **局域网完整状态查询 / Full LAN status queries**。各机型在内存紧张时可暂存一条 UDP 完整状态查询，最多等待约 200 毫秒。轻量采样和控制命令继续直接处理。
  When memory is tight, all models can hold one full UDP status request for about 200 ms. Sampling and control commands still run directly.

- **大金并发查询 / Concurrent Daikin requests**。G2、G3 复用状态快照，减少重复发布传感器说明。普通版和米家版按消息大小分配 MQTT 接收缓冲。G3 在内存紧张时推迟状态刷新，升级结束后恢复采样。
  G2 and G3 reuse status snapshots and publish sensor metadata less often. Standard and Mi Home builds allocate MQTT receive buffers by message size. G3 defers refreshes under memory pressure and resumes sampling after OTA.

- **M1 网页直传升级 / M1 direct uploads**。M1 随上传进度擦除闪存，减少其他连接对上传的干扰，并加快签名验证。
  M1 erases flash as the upload progresses, limits competing connections and verifies signatures faster.

- **TC1、A1 和 M1 空间优化 / TC1, A1 and M1 memory use**。减少 MQTT 配置副本，精简 TC1 控制回包和日志，缩小 A1 和 M1 固件。
  Reduce MQTT configuration copies, streamline TC1 control replies and logging, and shrink A1 and M1 firmware.

- **S30 并发回包 / Concurrent S30 replies**。MQTT 与局域网查询同时到达时，S30 可短暂等待缓冲释放，减少回包失败。
  S30 can briefly wait for buffer space when MQTT and LAN requests overlap, reducing failed replies.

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

- **Beta 和固件下载 / Beta and firmware downloads**。Beta 用于提前试用，RC 用于正式发布前验收。下载页提供独立的 G1、G2、G3 米家版卡片，点入可下载 `.raw.bin`、`.signed.bin` 和 `.all.bin`。构建说明与参考仓库见 [开源组件使用说明](https://phicomm-io.github.io/guides/open-source-components.html)。
  Beta is for early testing and RC is for release qualification. Separate G1, G2 and G3 Mi Home download cards offer raw OTA, signed OTA and full serial images. See the [open-source component notices](https://phicomm-io.github.io/guides/en/open-source-components.html) for build instructions and upstream references.

[完整提交对比 / Full comparison](https://github.com/phicomm-io/iotcloud-community-firmware/compare/v1.0.0...v1.1.1-beta.3)

## v1.1.1-beta.2

**自 v1.0.0 正式版以来的累计变更 / Changes since v1.0.0**

- **大金 G1（BRY88AA151K）实验支持 / Experimental Daikin G1 (BRY88AA151K) support**。新增普通版和米家版，支持温湿度、颗粒物、CO₂ 和 VOC 等级。VOC 预热约 5 分钟，等级为 1、2、4。G1 实机和原厂分区仍待验证。首次安装请先备份 Flash，再用串口将 AA 完整镜像写入 0x0。
  Standard and Mi Home builds show temperature, humidity, particulate matter, CO₂ and VOC levels. VOC readings use levels 1, 2 and 4 after about five minutes of warm-up. G1 hardware and the original partition layout await verification. Back up flash before the first installation and write the AA full image at 0x0 over serial.

- **大金 G2（BRY88AB151K）升级 / Daikin G2 (BRY88AB151K) upgrades**。G2 普通版、Hub 版和米家版文件名由 AX 改回 AB。已安装旧 AX 固件的 G2 可直接上传对应版本的 AB 签名包。G1 和 G2 分开下载，设备会在擦除前拒绝另一型号的 OTA 包。
  G2 standard, Hub and Mi Home filenames now use AB. G2 devices running an older AX build can upload the matching signed AB package directly. G1 and G2 have separate downloads and reject cross-model OTA packages before erasing flash.

- **固件下载页 / Firmware downloads**。下载页默认展开测试版，可分别查看版本变化和校验文件。
  The download page opens the beta section by default and shows release changes and checksums separately.

- **大金米家版蓝牙认证 / Daikin Mi Home Bluetooth authentication**。修复 G2、G3 米家版在蓝牙发送失败时丢失认证通知的问题。设备按原顺序重试，连续失败后断开并清理队列。Android 米家在 v1.1.0-beta.3 上报告的「标准认证失败（-55）」仍待手机实测确认。
  G2 and G3 Mi Home builds now retry failed authentication notifications in order and clear the queue on disconnect after repeated failures. The Android Mi Home authentication error (−55) reported on v1.1.0-beta.3 still needs confirmation on a phone.

- **局域网完整状态查询 / Full LAN status queries**。各机型在内存紧张时可暂存一条 UDP 完整状态查询，最多等待约 200 毫秒。轻量采样和控制命令继续直接处理。
  When memory is tight, all models can hold one full UDP status request for about 200 ms. Sampling and control commands still run directly.

- **大金并发查询 / Concurrent Daikin requests**。G2、G3 复用状态快照，减少重复发布传感器说明。普通版和米家版按消息大小分配 MQTT 接收缓冲。G3 在内存紧张时推迟状态刷新，升级结束后恢复采样。
  G2 and G3 reuse status snapshots and publish sensor metadata less often. Standard and Mi Home builds allocate MQTT receive buffers by message size. G3 defers refreshes under memory pressure and resumes sampling after OTA.

- **M1 网页直传升级 / M1 direct uploads**。M1 随上传进度擦除闪存，减少其他连接对上传的干扰，并加快签名验证。
  M1 erases flash as the upload progresses, limits competing connections and verifies signatures faster.

- **TC1、A1 和 M1 空间优化 / TC1, A1 and M1 memory use**。减少 MQTT 配置副本，精简 TC1 控制回包和日志，缩小 A1 和 M1 固件。
  Reduce MQTT configuration copies, streamline TC1 control replies and logging, and shrink A1 and M1 firmware.

- **S30 并发回包 / Concurrent S30 replies**。MQTT 与局域网查询同时到达时，S30 可短暂等待缓冲释放，减少回包失败。
  S30 can briefly wait for buffer space when MQTT and LAN requests overlap, reducing failed replies.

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

- **Beta 和固件下载 / Beta and firmware downloads**。Beta 用于提前试用，RC 用于正式发布前验收。下载页提供独立的 G1、G2、G3 米家版卡片，点入可下载 `.raw.bin`、`.signed.bin` 和 `.all.bin`。构建说明与参考仓库见 [开源组件使用说明](https://phicomm-io.github.io/guides/open-source-components.html)。
  Beta is for early testing and RC is for release qualification. Separate G1, G2 and G3 Mi Home download cards offer raw OTA, signed OTA and full serial images. See the [open-source component notices](https://phicomm-io.github.io/guides/en/open-source-components.html) for build instructions and upstream references.

[完整提交对比 / Full comparison](https://github.com/phicomm-io/iotcloud-community-firmware/compare/v1.0.0...v1.1.1-beta.2)

## v1.1.1-beta.1

**自 v1.0.0 正式版以来的累计变更 / Changes since v1.0.0**

- **大金米家版蓝牙认证 / Daikin Mi Home Bluetooth authentication**。修复 G2、G3 米家版在蓝牙发送失败时丢失认证通知的问题。设备按原顺序重试，连续失败后断开并清理队列。Android 米家在 v1.1.0-beta.3 上报告的「标准认证失败（-55）」仍待手机实测确认。
  G2 and G3 Mi Home builds now retry failed authentication notifications in order and clear the queue on disconnect after repeated failures. The Android Mi Home authentication error (−55) reported on v1.1.0-beta.3 still needs confirmation on a phone.

- **局域网完整状态查询 / Full LAN status queries**。各机型在内存紧张时可暂存一条 UDP 完整状态查询，最多等待约 200 毫秒。轻量采样和控制命令继续直接处理。
  When memory is tight, all models can hold one full UDP status request for about 200 ms. Sampling and control commands still run directly.

- **大金并发查询 / Concurrent Daikin requests**。G2、G3 复用状态快照，减少重复发布传感器说明。普通版和米家版按消息大小分配 MQTT 接收缓冲。G3 在内存紧张时推迟状态刷新，升级结束后恢复采样。
  G2 and G3 reuse status snapshots and publish sensor metadata less often. Standard and Mi Home builds allocate MQTT receive buffers by message size. G3 defers refreshes under memory pressure and resumes sampling after OTA.

- **M1 网页直传升级 / M1 direct uploads**。M1 随上传进度擦除闪存，减少其他连接对上传的干扰，并加快签名验证。
  M1 erases flash as the upload progresses, limits competing connections and verifies signatures faster.

- **TC1、A1 和 M1 空间优化 / TC1, A1 and M1 memory use**。减少 MQTT 配置副本，精简 TC1 控制回包和日志，缩小 A1 和 M1 固件。
  Reduce MQTT configuration copies, streamline TC1 control replies and logging, and shrink A1 and M1 firmware.

- **S30 并发回包 / Concurrent S30 replies**。MQTT 与局域网查询同时到达时，S30 可短暂等待缓冲释放，减少回包失败。
  S30 can briefly wait for buffer space when MQTT and LAN requests overlap, reducing failed replies.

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

[完整提交对比 / Full comparison](https://github.com/phicomm-io/iotcloud-community-firmware/compare/v1.0.0...v1.1.1-beta.1)

## v1.1.0-beta.3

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

## v1.1.0-beta.2

- **大金连接服务设置 / Daikin connection services**。修复从已发布的大金 RC 或 0.9 版本升级后，首次保存连接服务开关失败的问题。既有 Wi-Fi 与 MQTT 设置会在升级和保存开关后保留。
  Fix a failure when saving connection service settings for the first time after upgrading from a released Daikin RC or 0.9 build. Existing Wi-Fi and MQTT settings survive the upgrade and the first save.

## v1.1.0-beta.1

- **连接服务 / Connection services**。在 WebUI 的「连接服务」中分别管理 HTTP、MQTT、局域网 UDP 和巴法。全新配置默认仅开启 HTTP，升级保留已配置服务。关闭 HTTP 后可通过设备的基础管理页重新开启。OTA、重新配网和米家配对进行时会暂停相关服务，完成、取消或失败后按用户设置恢复。
  Manage HTTP, MQTT, LAN UDP and Bemfa independently under Connection services. New configurations enable HTTP only. Upgrades retain configured services. The basic management page can re-enable HTTP. OTA, Wi-Fi provisioning and Mi Home pairing pause the applicable services. The configured state resumes after completion, cancellation or failure.

- **大金 G2 / G3 米家版 / Daikin G2 / G3 Mi Home builds**。BRY88AB 和 BRY88BBA15G 可通过独立的本地构建启用米家 BLE 配对、传感器读数上报和清除配对。G3 使用有效的真实电池读数。普通 Beta 下载包使用标准配置。构建选项和开源引用见 [开源组件使用说明](https://phicomm-io.github.io/guides/open-source-components.html)。[米家 BLE SDK](https://github.com/haohaozi328-arch/miot-ble-sdk) · [daikin-t3pro](https://github.com/MYHealer/daikin-t3pro) · [airm_daikin_ss006](https://github.com/Van64-A/airm_daikin_ss006) · [daikin-air-sensor](https://github.com/louliangsheng/daikin-air-sensor)
  Separate local builds for BRY88AB and BRY88BBA15G enable Mi Home BLE pairing, sensor reporting and pairing reset. G3 reports actual battery readings when available. The public Beta downloads use the standard build configuration. See [open-source component notices](https://phicomm-io.github.io/guides/en/open-source-components.html) for build options and upstream links.

## v1.0.0

**v1.0.0 正式版累计包含自 v0.9.27 以来的功能和修复。升级前备份配置，按型号和变体选择镜像。Wi-Fi 固件、前端、云平台、M1 传感器主控与 G3 屏幕分别更新。M1 显示扩展仍需独立的 v1.0.0-rc 主控；原厂 17.x 暂不建议迁移。G1 适配尚未确认。**

**v1.0.0 accumulates features and fixes since v0.9.27. Back up configuration and select the matching model and variant. Wi-Fi firmware, frontend, cloud platform, M1 sensor controller and G3 screen update separately. M1 display extensions still require the separate v1.0.0-rc sensor controller; migration from stock 17.x is discouraged. G1 compatibility remains unconfirmed.**

- **设备网页与配网文案国际化 / Internationalized device and setup pages**：整理设备操作页面和配网页的中英文文案，保留原有界面风格。精简版保留自身配网页面，完整操作页由独立前端提供。
  Expand Chinese and English text coverage in device and setup pages while retaining the existing visual style. Slim images retain their setup pages; the independent frontend provides full device controls.

- **平台界面、服务反馈与邮件国际化 / Internationalized platform, service messages and email**：管理平台界面、服务成功或错误反馈及邮件模板使用中英文文案；程序继续使用稳定错误码。平台服务单独部署，不随设备 OTA 更新。
  The management platform, success and error messages, and email templates use Chinese and English text. Applications continue to use stable error codes. Platform services are deployed separately from device OTA updates.

- **独立设备语言与 MQTT 名称 / Separate device language and MQTT names**：保存设备语言，按该语言重新发布 MQTT / Home Assistant 实体名称。浏览器语言单独设置，实体标识、唯一 ID 和主题保持不变。
  Persist the device language and republish MQTT and Home Assistant entity names in that language. Browser language is configured separately; entity identifiers, unique IDs and topics remain unchanged.

- **按需展开本地连接 / Expand Local connection on demand**：独立设备管理前端、平台与 Pages 演示统一使用 Local connection 按钮，点击后显示 IP 与密码输入并可折叠，保持现有风格。
  The independent device-management frontend, platform and Pages demos use a Local connection button that reveals collapsible IP and password inputs while retaining the existing style.

- **限制新用户名与 MQTT 别名长度 / Limit new usernames and MQTT aliases**：新平台用户名和 MQTT 别名为 3–32 个 ASCII 字母、数字、下划线、点或连字符。已有长账号保留登录，可添加短 MQTT 别名；邮箱登录独立处理。此约束不替代设备连接第三方 Broker 的账号规则。
  New platform usernames and MQTT aliases contain 3–32 ASCII letters, digits, underscores, dots or hyphens. Existing long accounts retain login and may add a short MQTT alias. Email login is handled separately. This does not replace account rules for third-party brokers.

- **分别显示 Wi-Fi 与传感器 MCU 版本 / Show Wi-Fi and sensor MCU versions separately**：分别显示联网模块和传感器 MCU 的原始版本，无法读取时显示未知。原厂 11.x 优先推荐开源主控；17.1.2.3 / 17.x 暂不建议迁移。Wi-Fi OTA 不包含主控升级。
  Show the original Wi-Fi module and sensor MCU versions separately, or unknown when unreadable. The open-source sensor MCU is recommended first for stock 11.x; migration from 17.1.2.3 or 17.x is not currently recommended. Wi-Fi OTA does not update the sensor MCU.

- **传感器 MCU 的 PM2.5 平滑 / PM2.5 smoothing in the sensor MCU**：需单独升级开源传感器 MCU：PM2.5 使用三点中值与自适应平滑抑制尖峰，持续升高时快速跟随；原始传感器帧仍可查询。本项不包含在 Wi-Fi OTA 中。
  Requires a separate open-source sensor MCU update: a three-sample median and adaptive smoothing suppress PM2.5 spikes while following sustained increases quickly. Raw sensor frames remain available. This feature is not included in Wi-Fi OTA.

- **可选的甲醛与 PM2.5 蜂鸣报警 / Optional formaldehyde and PM2.5 buzzer alarms**：甲醛、PM2.5 超阈值蜂鸣报警分别开关，默认关闭。需支持该能力的开源传感器 MCU；色灯、闹钟和手动提示音分别控制。
  Enable formaldehyde and PM2.5 threshold buzzer alarms separately; both are off by default. A capable open-source sensor MCU is required. Lamp colors, scheduled alarms and manual tones remain separate controls.

- **双击停止闹钟与整体切换读数 / Double-press alarm stop and whole-display switching**：配套新版开源传感器 MCU 后，单击开关屏幕。闹钟响铃时，双击只停止闹钟；未响铃时，按配置同时切换甲醛和 PM2.5 区域的原始 / 用户读数。
  With the matching new open-source sensor MCU, a single press toggles the screen. When an alarm is ringing, a double press only stops it. Otherwise, when configured, it switches both formaldehyde and PM2.5 regions between original and user readings.

- **分段长按重新配网与恢复出厂 / Separate long-press reprovisioning and factory reset**：配套新版开源传感器 MCU 后，按住 3 秒至未满 10 秒松手，清除 Wi-Fi 与网页密码并保留 MQTT 等设置；按满 10 秒恢复出厂，主控独立音乐保留。保存成功后两颗 MCU 一起重启，离线也可使用。
  With the matching new open-source sensor MCU, release after holding for at least 3 but under 10 seconds to clear Wi-Fi and the web password while keeping MQTT and other settings. Hold for 10 seconds to factory-reset network-module settings; independent sensor MCU music is retained. Both MCUs restart after settings are saved, including while offline.

- **双区域用户读数与独立有效期 / User readings and independent expiry for both regions**：甲醛 / PM2.5 两区域分别选择本机传感器、已配对局域网设备、已授权 MQTT 设备或 API，独立配置颜色和有效期，双击整体切换。缺失、过期、离线或无效时仅对应区域回退，不改变原始采集和报警。需配套支持此功能的独立传感器主控。
  Configure local sensors, paired LAN devices, authorized MQTT devices or API data separately for the formaldehyde and PM2.5 regions, with independent colors and expiry. Double-press switches both regions together. Missing, expired, offline or invalid data restores only its region without changing acquisition or alarms. A capable separately updated sensor MCU is required.

- **发布 TC1 功率与 A1 生效输出数据 / Publish TC1 power and effective A1 fan output**：为 M1 用户读数提供带身份、新鲜度与有效标记的 TC1 功率和 A1 主风机生效输出数据。A1 为 0–100% 的当前输出，新风变体相同，不表示 RPM；不可用读数不伪装成零。
  Provide M1 user readings with TC1 power and effective A1 primary-fan output carrying identity, freshness and validity. A1 reports the current 0–100% output, including the fresh-air variant, rather than RPM. Unavailable readings are not represented as zero.

- **按物理屏幕选择数字模式与原厂标识 / Display modes and native legends for the physical screen**：PM 区域仅三位整数，最高 999；甲醛区域可选整数、千位自动缩放、两位小数、一位小数末位补零或固定除以 1000。小数点固定在第一位之后；字样与原生单位分别显隐，单位仍为 mg/m³ 和 µg/m³。本地 / MQTT 正数溢出按模式上限显示。
  The PM region supports three integer digits up to 999. The formaldehyde region offers integer, automatic kilo scaling, two decimals, one decimal with a trailing zero, or fixed division by 1000. Its decimal point is fixed after the first digit. Legends and native units have separate visibility controls; the units remain mg/m³ and µg/m³. Positive local or MQTT overflow is limited to the selected mode maximum.

- **每区域九段灯独立配置 / Nine independent lamp segments per region**：每区域左中右三个灯位的红、绿、黄九段可独立开关，并可在同一位置同时开启多色；也可按显示转换前的原始物理值和两个阈值自动配色。
  Control the red, green and yellow segments independently at each of three positions in each region, including multiple colors at one position. Alternatively, apply two thresholds to the original physical value before display conversion.

- **API 直接写入数字与完整灯段 / Write raw digits and complete lamp segments through the API**：display_value.set 按已保存的 API 区域配置接收 0–999 整数、小数点、字样、原生单位显隐及九段灯，不缩放、舍入、钳位或套用阈值配色；PM 禁止小数点。小数或越界数字拒绝。写入需匹配修订号与有效期，TTL 0 单独清除该区域。
  For a saved API-region configuration, display_value.set accepts an integer from 0 to 999, decimal point, legend and native-unit visibility, and all nine lamp segments. It does not scale, round, clamp or apply threshold colors. PM decimal points, fractional numbers and out-of-range digits are rejected. Writes must match the revision and expiry; TTL 0 clears only that region.

- **显示能力协商、修订校验与配置迁移 / Display negotiation, revision checks and configuration migration**：新显示配置使用 revision/CAS，并支持带冒号或连续形式、大小写不敏感的 MAC。先探测主控能力再启用新接口，保留冻结的旧 API / UART；支持已定义旧配置与备份迁移，未知未来布局进入恢复路径。
  New display configuration uses revision/CAS checks and accepts compact or colon-separated MAC addresses in either case. Probe the sensor MCU before enabling new interfaces and retain the frozen legacy API and UART behavior. Defined older configurations and backups migrate; unknown future layouts enter recovery.

- **独立大金中枢与共用网页登录 / Separate DAIKIN hub and shared web login**：独立 hub 变体在传感器功能上增加局域网设备发现、配对与管理。中枢共用设备网页密码和会话；未设密码可直接进入，已有密码仍需认证。中枢用户名用于主题命名空间，不提供云端邮箱注册或 GitHub 登录。
  The separate hub variant adds LAN discovery, pairing and management to sensor functions. It shares the device web password and session: an unset password permits direct access, while an existing password requires authentication. The hub username remains a topic namespace; cloud email registration and GitHub login are not included.

- **中枢设备与服务网页设置 / Hub device and service settings**：从设备网页打开中枢管理，设置局域网设备、上游 MQTT、巴法云映射与可选 Apple 家庭；控制页与中枢页共用设备网页登录会话。
  Open Hub management from the device page to configure LAN devices, upstream MQTT, Bemfa mappings and optional Apple Home. Control and hub pages share the device web session.

- **移除中枢内置 MQTT Broker / Remove the embedded hub MQTT broker**：中枢不再提供本地 TCP 1883 或 WebSocket MQTT Broker。设备、Home Assistant 和其它 MQTT 客户端改用外部 Broker；中枢通过配对 UDP 管理设备。
  The hub no longer provides a local TCP 1883 or WebSocket MQTT broker. Devices, Home Assistant and other MQTT clients use an external broker; the hub manages devices over paired UDP.

- **上游 MQTT 与巴法云转发 / Upstream MQTT and Bemfa forwarding**：中枢作为上游 MQTT 客户端工作，按方向和主题映射转发事件，并支持巴法云设备映射。局域网设备通过 mDNS 发现和配对 UDP 连接，不再依赖内置 Broker。
  The hub acts as an upstream MQTT client, forwarding events by direction and topic mapping and supporting Bemfa device mappings. LAN devices use mDNS discovery and paired UDP instead of an embedded broker.

- **可选 HomeKit HAP 桥接 / Optional HomeKit HAP bridge**：默认关闭的实验性 HAP 桥接支持 TC1 六路开关、S30 插座、A1 净化器及新风、灯与 M1 / 大金 G2 / G3 的有效传感器。净化器采用标准 AirPurifier 服务；与灯编组后的主体图标由 Apple 家庭决定。HomeKit 配对独立保存，不包含在普通配置备份中；不包含 Matter。
  Experimental HAP bridging is off by default and supports six TC1 switches, S30 sockets, A1 purifiers and fresh-air variants, lights and valid M1 / DAIKIN G2 / G3 sensors. Purifiers use the standard AirPurifier service; Apple Home controls the primary icon when grouped with a light. HomeKit pairing is stored separately and excluded from ordinary configuration backups. Matter is not included.

- **明确确认后从普通版切换中枢 / Explicitly confirmed conversion from full to hub**：声明支持的新 full 可通过本地 HTTP、网页密码、匹配实际 OTA 容量的 hub 签名镜像和明确确认切换，保留联网配置。普通升级仍隔离变体，不支持直接 hub → full OTA。
  A new full image advertising this capability can switch to hub over local HTTP using the web password, a signed hub image that fits the installed OTA slot, and explicit confirmation. Network settings are retained. Ordinary updates remain variant-isolated; direct hub-to-full OTA is unsupported.

- **完整配置备份、校验恢复与迁移保护 / Complete configuration backup, validated restore and migration protection**：通过有网页密码的局域网 HTTP 下载或恢复完整配置，先核对机型、变体、配置版本及内容。保留已支持的旧配置迁移；不支持布局保留原存储并要求确认后清空。M1 MCU 音乐和 HomeKit 配对不在普通 Wi-Fi 配置备份中。
  Download or restore complete configuration over local HTTP protected by the web password after validating the model, variant, configuration version and contents. Retain supported older-configuration migration paths. Unsupported layouts preserve storage and require confirmation before clearing it. M1 MCU music and HomeKit pairing are excluded from ordinary Wi-Fi configuration backups.

- **在升级页核对跨版本差异 / Check cross-version differences within the update page**：TC1、A1、M1 的设备升级页由浏览器直接获取并校验结构化发布资料，计算当前到目标版本的差异；资料不可用时说明原因并额外确认后才能继续。已有官网差异入口保留。
  On TC1, A1 and M1, the browser fetches and verifies structured release data in the device update page and computes changes from the current to the target version. If data is unavailable, the page explains the reason and requires additional confirmation before proceeding. The existing website comparison link remains available.

- **EMW3080 release 分配保留 8 KiB / 8 KiB allocation reserve for EMW3080 release images**：A1 / M1 release 的内存分配保留底线调整为 8 KiB。不适用于 TC1 的 EMW3031 或大金 ESP32。
  A1 and M1 release images lower the memory allocation reserve to 8 KiB. This does not apply to TC1’s EMW3031 or Daikin’s ESP32.

- **开源、归档与跨仓库开发规范 / Open source, archives and cross-repository development rules**：归档 v0.9.x，整理 CI、Issue / PR 模板与接口、配置迁移及固定依赖的贡献规范。维护代码采用 GPL-3.0，第三方声明保留；这些仓库与开发资料变更不属于设备 OTA 功能。
  Archive v0.9.x and organize CI, issue and PR templates, and contribution rules for interfaces, configuration migration and pinned dependencies. Maintained code uses GPL-3.0 while third-party notices are retained. Repository and development-material changes are separate from device OTA features.

- **按设备组织指南与集中开发者协议 / Device-organized guides and shared developer protocols**：用户指南按 M1 / A1 / TC1 / 大金组织安装、升级、使用与恢复，保持 Pages 风格；接口、协议、配置兼容性和样例集中提供中英文开发者 Pages。
  Organize installation, updates, daily use and recovery guides by M1, A1, TC1 and Daikin while retaining the Pages style. Centralized Chinese and English developer Pages document interfaces, protocols, configuration compatibility and examples.

- **双区域来源、数字与九段灯设置页 / Settings for two display regions, digits and nine lamp segments**：设备完整网页可为甲醛、PM 区域独立选择来源、有效期、数字模式、字样 / 单位及九段灯，并设置双击整体切换；显示传感器 MCU 支持情况和确认状态，提供固定玻璃布局预览。应用新显示需使用支持该能力的 MCU。
  The full device page configures each formaldehyde or PM region’s source, expiry, display mode, legend and unit visibility, and nine lamp segments, plus whole-display switching on double press. It shows sensor MCU support and confirmation status and previews the fixed glass layout. Applying the new display requires a capable MCU.

- **分别设置两种传感器蜂鸣报警 / Separate controls for both sensor buzzer alarms**：网页分别提供甲醛和 PM2.5 超阈值蜂鸣开关，默认关闭，保存后核对配置；不支持的旧主控明确显示能力限制。
  The page provides separate formaldehyde and PM2.5 threshold buzzer switches, both off by default, and checks saved configuration. Older unsupported sensor MCUs show the capability limitation.

- **中枢本机自动显示在设备列表 / Show the hub itself in the device list**：中枢自动出现在自己的设备列表，可查看本机传感器并进入设备设置。本机项不占用 12 个外部设备名额，不能被当作外部设备删除或重复注册。
  The hub automatically appears in its own device list, where its local sensors and device settings are accessible. The self entry does not consume any of the 12 external-device slots and cannot be removed or registered again as an external device.

- **中枢管理不再强制先设网页密码 / Make the device web password optional for hub setup**：中枢管理不强制预先设置网页密码；未设密码直接进入，已有密码必须认证。中枢共用设备网页登录，不再保留独立的中枢登录密码；UDP 配对与外部 Broker 凭据仍分别配置。
  Hub management does not require setting a web password first. An unset password permits direct access; an existing password requires authentication. The hub shares device web login without a separate hub login password. UDP pairing and external-broker credentials remain separate.

- **普通版切换中枢无需预先设置网页密码 / Allow full-to-hub conversion without first setting a web password**：声明转换能力的新版 full，可在局域网网页选择匹配的 hub 签名包并明确确认切换，无需先设置网页密码；已有密码时仍需鉴权。机型、签名和实际 OTA 容量检查继续有效，联网配置保留，普通 OTA 继续隔离变体且不支持直接 hub → full OTA。
  A new full image advertising conversion support can switch through its LAN web page using a matching signed hub image and explicit confirmation, without first setting a web password. An existing password still requires authentication. Model, signature and installed OTA-slot checks remain in force, network settings are retained, ordinary updates remain variant-isolated, and direct hub-to-full OTA is unsupported.

- **HomeKit 设置后继续刷新真实状态 / Refresh HomeKit status after settings changes**：调整 HomeKit 开关或重置配对后，网页在等待重启期间继续检查状态，服务恢复后显示当前状态，会话失效时提示重新登录。等待期间不重复提交开关或重置请求，也不显示过期配对码。
  After changing the HomeKit switch or resetting pairing, the page continues checking status while the hub restarts, shows the current state when the service returns, and prompts for sign-in if the session expires. It does not replay the change or reset request, or display stale pairing codes while waiting.

- **设备按字段发布通用数值 / Publish generic numeric fields**：设备以 MessagePack schema 3 分别发布保留的 metadata 描述和非保留的 state 实时值，按字段 ID 声明名称、类型和单位，并携带有效性与帧龄。TC1 功率、A1 生效风机输出以及大金 / M1 读数使用 number；A1 输出为 0–100%，不是 RPM。无效值不伪装成零。
  Devices use MessagePack schema 3 with retained metadata and non-retained state snapshots. Field IDs declare names, types and units; readings carry validity and age. TC1 power, effective A1 fan output and DAIKIN / M1 readings use number fields. A1 output is 0–100%, not RPM. Invalid values are not represented as zero.

- **M1 按设备和字段选择数值来源 / Select M1 numeric sources by device and field**：M1 显示配置 schema 4 按“设备 + 字段”选择来源，不再按设备型号适配。来源设备增加数值字段后，无需新增型号映射；M1 仅接受类型和单位匹配的 `number`。缺失、无效或 `unknown` 等非数值字段不再沿用旧读数；协议保留未来类型扩展。
  M1 display-profile schema 4 selects a source by device and field, rather than adapting to its model. New numeric fields do not need another model mapping. M1 accepts only `number` fields matching the configured type and unit. Missing, invalid, `unknown` or other nonnumeric fields revoke the old reading; the protocol reserves future type extensions.

- **M1 恢复模式不再误报网络重置成功 / Reject network-only resets during M1 configuration recovery**：配置不兼容并要求确认清空时，M1 不再将仅重置网络误报为成功或向主控发送成功确认。原始存储继续保留，需在网页明确确认完整清空后重新配网；完整清空仍校验存储提交，失败可重试，结果不确定时继续阻止写入。本次不增加未知第三方配置布局的自动迁移。
  When an incompatible configuration requires confirmation, M1 rejects a network-only reset instead of reporting success or acknowledging success to the controller. Stored bytes remain intact until a full clear is explicitly confirmed in the page. Full clearing still checks the storage commit, allows retry after failure and blocks further writes when the commit result is uncertain. No automatic migration for unknown third-party layouts is added.

- **恢复完整网页的重启与恢复入口 / Restore the full maintenance page**：修复完整网页“重启与恢复”页内容未挂载的问题，使重启、备份和完整清空按钮能够显示。A1 触摸按键长按无响应的问题仍需单独排查。
  Fix missing content in the full Reboot and recovery page so its reboot, backup and full-clear controls are shown. The A1 Wi-Fi touch-key hold issue remains a separate investigation.

- **清空后刷新恢复状态并继续配网 / Refresh recovery state after clearing and resume setup**：完整网页与精简配网页在恢复过程中重新读取状态，明确确认清空后等待重启与重连，再退出旧迁移提示并更新表单，无需另开页面。等待时阻止重复提交，失败可重试；重启后仍需恢复时提示清空结果未确认。普通刷新保留未保存输入。
  The full and minimal setup pages refresh recovery state. After an explicitly confirmed clear, they wait for restart and reconnection before retiring the old migration warning and updating the form in the same tab. Duplicate submissions are blocked while waiting, failures can be retried, and a restart that still requires recovery is reported as an unconfirmed clear. Ordinary refreshes preserve unsaved input.

- **A1 新增短触组合恢复手势 / Add A1 recovery sequences for touch panels with short holds**：A1 Wi-Fi 键新增保留恢复组合：短按两次，第 3 次按住 1–2 秒后松手重置网络；短按三次，第 4 次按住 1–2 秒后松手恢复出厂。每次短按须松手，相邻触碰间隔小于 0.3 秒，最终按住至少 1 秒、不足 5 秒，面板报告松开才触发。绕过童锁，不执行本组连击或最终长按的自定义动作；原 5 秒 / 10 秒恢复手势保留。恢复出厂清除用户设置。此补充手势仍为测试功能。
  A1 reserves two Wi-Fi recovery sequences: tap twice, hold the third touch for 1–2 seconds and release to reset networking; tap three times, hold the fourth touch for 1–2 seconds and release to factory reset. Release each short tap, leave less than 0.3 seconds between touches and hold the final touch for at least 1 second and less than 5 seconds. Recovery runs only when the panel reports release, bypasses child lock and suppresses custom click and hold actions for this sequence. Existing 5 / 10 second recovery holds remain. Factory reset clears user settings. These alternative sequences remain experimental.

- **HTTP、设备 MQTT 与 UDP 统一二进制接口 / Use binary HTTP, device MQTT and UDP interfaces**：设备业务默认使用 MessagePack，内部使用类型化参数视图和直接输出；不再保留旧 JSON 业务接口。Home Assistant 独立保留精简 JSON。升级时必须使用本版配套网页及支持发现协议的云平台；旧 JSON 调用方需改造。
  Device business APIs default to MessagePack with typed parameter views and direct output. Legacy JSON business interfaces are removed; Home Assistant keeps a separate compact JSON path. Use the matching frontend and a discovery-aware cloud platform; migrate custom JSON clients.

- **完整业务状态缓存与独立诊断 / Cache complete business state and separate diagnostics**：完整状态保持可读；状态变化标记后合并编码，无变化时复用缓存。运行时、HTTP、面板及串口诊断通过 diagnostics.get 按需读取，采用所有设备共用的固定数字字段编号，缺失字段跳过。原生 MQTT 与 HA 分别记录发送进度，命令回执独立处理。
  The complete business snapshot remains available. Changes are coalesced before encoding and unchanged snapshots are reused. Read runtime, HTTP, panel and serial diagnostics on demand with diagnostics.get and shared numeric field IDs, skipping absent fields. Native MQTT and HA track delivery separately; command receipts remain independent.

- **减少重复读取并保留切页内容 / Coordinate reads and retain content during tab changes**：公共 HTTP 请求串行合并，优先写操作并进行有限确认；合并重复读取、取消过期只读请求并隔离旧响应，不取消已发出的写操作。联动页保留旧内容和未保存表单，成组数据原子更新；修复登录布局及 busy/503 处理。A1 本地刷新圆环动画，A1/M1 普通状态约每 5 秒读取，调速后短时加快确认。
  The shared HTTP queue coalesces reads, prioritizes writes and bounds confirmation. It cancels stale reads and isolates late responses without cancelling issued writes. Automation pages retain existing content and unsaved forms and apply grouped updates atomically. Login layout and busy/503 handling are corrected. A1 animates locally; ordinary A1/M1 state reads run about every five seconds with brief faster confirmation after control.

- **修复 busy 分类与 MQTT 内存回退 / Correct busy errors and MQTT memory fallback**：A1 将非法参数、版本冲突和存储失败与资源繁忙区分，避免误报 busy。修复 MQTT 缩小接收缓冲失败时的断连处理，保留订阅状态，避免重放保留的工作消息；TC1 二进制 MQTT 不再因消息包含 NUL 字节而拒收。HTTP 最多保留两个等待请求，过载仍有界返回。
  A1 distinguishes invalid parameters, revision conflicts and storage failures from resource contention. MQTT buffer-shrink failure handling preserves subscriptions and avoids replaying retained work. TC1 accepts embedded NUL bytes in binary MQTT messages. HTTP queues at most two waiting requests and returns bounded overload errors.

- **mDNS 发现与经过配对的 UDP 通信 / Discover with mDNS and communicate over paired UDP**：内网业务使用统一二进制封包及有界参数解析，支持管理密码配对和已有 MQTT 下发传感器会话授权。同步请求仅借用输入数据，异步操作持有独立数据；精简 mDNS/UDP 的重复逻辑，同时保留发现、配对和重新发现路径。
  LAN business uses shared binary packets and bounded parsing. It supports administration-password pairing and existing MQTT-granted sensor sessions. Synchronous requests borrow input only during processing; asynchronous work owns its data. Shared mDNS/UDP logic reduces duplication while retaining discovery, pairing and rediscovery.

- **中枢移除内置 Broker，改用 mDNS 与 UDP / Replace the embedded hub broker with mDNS and UDP**：中枢通过 mDNS 自动发现、UDP 配对及通信，提供统一网页设备管理，保留上游 MQTT、巴法云与实验性 HomeKit 桥接。本地 Home Assistant 及 MQTT 客户端须连接外部 Broker。修复配对存储、转发归属/关联、有限队列及空闲 HTTP 连接回收；旧内置 Broker 配置不能继续作为局域网连接入口。
  The hub discovers devices with mDNS, pairs and communicates over UDP, and provides shared web management. Upstream MQTT, Bemfa and experimental HomeKit bridging remain available. Local Home Assistant and MQTT clients must use an external broker. Pair storage, forwarding ownership/correlation, bounded queues and idle HTTP reclamation are corrected. The former embedded broker is no longer a LAN endpoint.

- **可选网页认证与受保护的配置迁移 / Optional web authentication and protected configuration migration**：未设管理密码时直接进入网页且不占登录会话；设密码后使用 token 会话，保留 admin Basic 访问。密码变化、退出及重启按设备认证策略处理。已识别的 0.9.x 配置布局迁移保留原有设置；未知或无法可靠写入的布局进入配置恢复，不盲目覆盖。请在升级前备份，并按各机型迁移/恢复说明操作。
  An unset administration password permits direct web access without consuming login sessions. Configured passwords use token sessions while retaining admin Basic access. Password changes, logout and restart follow device authentication rules. Recognized 0.9.x configuration layouts preserve settings during migration; unknown layouts or unsafe writes enter recovery instead of being overwritten. Back up before upgrading and follow the model-specific migration and recovery guide.

- **精简资源、固定工具链与 iotcloud 主机名 / Trim resources, pin compilers and use iotcloud hostnames**：配套前端按设备能力裁剪，精简未用资源及格式化依赖；MXCHIP 发布构建使用固定 GCC14 编译器及原 GCC5 运行库，S30 使用 GCC5。DHCP 主机名使用 iotcloud、真实型号及本机有效工厂 MAC 尾号，A1/M1/TC1 协议身份统一为 openiot。
  The matching frontend is trimmed by device capability and unused resources and formatting dependencies are reduced. MXCHIP release builds use pinned GCC14 with the existing GCC5 runtime; S30 uses GCC5. DHCP hostnames include iotcloud, the actual model and a valid factory-MAC suffix. A1/M1/TC1 protocol identities use openiot.

- **新增 S30-V1B 计量插座与原厂免拆安装 / Add the S30-V1B metering socket and stock network installation**：新增 ORVIBO S30-V1B（BL2028N/BK7231N/HLW8032）：复用公共网页与二进制 HTTP/MQTT/UDP，提供开关、功率/电压/电流/累计电量及持久化倍率设置。默认采用原厂分区布局，发布原生 RBL 和从 0x11000 写入的 STOCK_UA；原厂 2M.1220 已实测正常网络 OTA 首次安装，首次社区启动需重新配网。保留 S30M_V1B_ 热点前缀；灯语及 5 秒/10 秒松手恢复手势见操作说明。网页仅支持 URL OTA。
  Add ORVIBO S30-V1B (BL2028N/BK7231N/HLW8032) using the shared web UI and binary HTTP/MQTT/UDP services. It provides outlet control, power, voltage, current, energy and persistent meter multipliers. Native RBL and STOCK_UA images use the stock partition layout; write STOCK_UA at 0x11000. First network installation from stock 2M.1220 was physically verified; configure Wi-Fi again on community first boot. The AP retains S30M_V1B_. See the operation guide for LEDs and release-triggered 5/10-second recovery. Web OTA accepts a URL only.

- **大金中枢共用网页认证 / Shared device and hub authentication**：中枢不再单独设置账号密码，改用设备 WebUI 管理密码和会话；未设管理密码时直接进入。同一标签页刷新、切换控制页与中枢页复用有效会话，退出和密码变更清除会话。已有中枢用户名、设备列表、配对与转发设置保留；旧中枢密码停用，用户名继续作为主题命名空间。UDP 配对及外部 MQTT broker 认证继续独立配置。
  The DAIKIN hub uses the device WebUI administration password and session instead of a separate account password. With no password it opens directly. Refreshing or switching between the control and hub pages in the same tab reuses the session; sign-out and password changes clear it. Existing hub usernames, devices, pairing and forwarding settings are retained. The old hub password is retired, while the username remains the topic namespace. UDP pairing and external MQTT broker authentication remain separate.

- **中枢设备参数、功率与 HomeKit 读数 / Hub device state, power and HomeKit readings**：中枢网页通过 HTTP→UDP 读取已配对设备状态并发送控制，浏览器只需访问中枢。TC1 列表补齐功率，新读数到达时不再短暂显示空白，计量数据过期时隐藏读数；M1 优先读取首屏状态，初始能力读取失败后恢复可用控件。HomeKit 按 M1 实际传感器有效位更新温湿度与 PM2.5。请求串行合并并校验设备身份与响应编号，过期响应不会覆盖新设备，已发出的写操作不自动重放。远端页面提供已实现的控制与诊断；网络、认证、自动化、升级及备份从目标设备本地网页操作。
  The hub reads paired-device state and sends controls over HTTP-to-UDP; the browser only needs to reach the hub. TC1 list cards no longer briefly hide power when a new reading arrives, and hide expired meter readings. M1 prioritizes the initial state and restores supported controls after a failed first capability read. HomeKit uses M1 sensor-validity flags for temperature, humidity and PM2.5. Requests are serialized and coalesced, with device identity and response-ID checks. Stale replies cannot replace another device, and issued writes are never automatically replayed. Remote pages expose supported controls and diagnostics. Use the target device’s local page for network settings, authentication, automation, upgrades and backups.

- **HTTP 鉴权与控制回执 / HTTP authorization and control receipts**：HTTP 在排队、业务执行和回复时重新核对认证，退出、密码变化或过期后，排队请求不能继续沿用旧权限。控制回执采用有限预留，TC1 在执行前准备回复空间，减少执行成功却无法确认的情况；收包、按钮与 MQTT 心跳保持独立调度。A1/M1 的连接上限诊断改为报告实际请求值。
  HTTP checks credentials again while queued, at execution and at reply delivery. Requests cannot retain old permissions after sign-out, expiry or a password change. Control receipts use bounded reservations, and TC1 prepares reply space before execution. Packet reception, local buttons and MQTT heartbeats keep their own scheduling. A1/M1 diagnostics report the actual requested TCP connection limit.

- **TC1 MQTT 与 S30 二进制局域网修复 / TC1 MQTT and S30 binary LAN fixes**：TC1 周期上报交由 MQTT owner 线程调度，避免额外上报线程与控制争用。S30 接入共享 UDP v4 的类型化解析、密码配对、原子认证保存及有界回执；可选 SENSOR 订阅被 broker 拒绝时不再断开主 MQTT 连接，并按退避重试。云后端补齐 S30 精确 SENSOR 命令主题 ACL，同时拒绝跨账户与通配符订阅。
  TC1 periodic telemetry runs on the MQTT owner thread to reduce contention. S30 uses the shared typed UDP v4 parser, password pairing, atomic authentication persistence and bounded receipts. A rejected optional SENSOR subscription no longer disconnects the main MQTT connection and retries with backoff. The cloud backend permits the exact S30 SENSOR command topic while rejecting cross-account and wildcard subscriptions.

- **中枢配对持久化与路由一致性 / Consistent hub pairing storage and routing**：中枢将设备配对凭据与确认的 UDP 路由一起提交，存储失败时不提前启用路由，移除配对流程中的临时密码写入。修复旧配置占用存储导致的中枢写入失败，保留有效配置与配对数据。
  The hub commits pairing credentials and the confirmed UDP route together. Failed storage does not activate a route, and temporary password writes are removed. Legacy configuration storage is reclaimed while retaining valid settings and pairing data.

- **网页状态与 UTC 时区 / Web state and UTC settings**：修复状态代次更新后仍沿用旧快照的问题；设置保存后重新取得对应完整状态。UTC 时区的零分钟偏移按原值显示和保存，不再误变成 UTC+8。
  Fix stale snapshots after a state-generation change, and fetch the corresponding complete state after saving settings. A UTC offset of zero displays and saves correctly instead of becoming UTC+8.

- **设备名称与 HomeKit 同步 / Device names and HomeKit synchronization**：设备提供只修改名称的 name.set。中枢同步设备名和 TC1 / S30 插口名，并通知家庭控制器刷新配置，保留既有配对与标识。A1 / M1 / 大金支持经 ConfiguredName 改名，持久化并读回确认后更新；插口名称只读。Apple 家庭普通重命名是本地别名。需要 Hub v1.0.0 及目标设备 rc.6 或更新兼容版本。
  Devices provide name.set to change only the name. The hub synchronizes device names and TC1 / S30 socket names, notifies home controllers to refresh configuration and retains pairings and identities. A1 / M1 / DAIKIN support ConfiguredName writes with persistence and readback; socket names are read-only. Ordinary Apple Home renames are local aliases. Requires hub v1.0.0 and target devices running rc.6 or a newer compatible release.

- **修复中枢 HomeKit 处理时重启 / Fix hub restarts while processing HomeKit data**：修复中枢处理 HomeKit 数据时主循环栈占用过大导致的重启。
  Fix hub restarts caused by excessive main-loop stack use when processing HomeKit data.

- **S30 来电保持、功率规则与 M1 远程读数 / S30 power restoration, power rules and M1 readings**：S30 增加来电关闭／开启／保持和最多 8 条本地功率规则；功率严格高于或低于阈值、持续指定秒数后开关，0 秒为立即触发。规则无需 MQTT 或校时，本地按键优先。S30 通过 MessagePack schema 3 发布电压、电流、功率和累计电量的字段描述与数值；同一外部 broker、同一账户的 M1 可独立订阅显示，网页可关闭。保持恢复最近一次已保存的输出，规则计时不跨重启恢复。
  S30 adds off, on and restore power-on modes and up to eight local power rules. Power strictly above or below a threshold for the specified number of seconds triggers switching; zero seconds means immediate triggering. Rules need neither MQTT nor a synced clock, and local buttons take priority. MessagePack schema 3 publishes voltage, current, power and energy metadata and readings for M1 devices on the same external broker and account without an open web page. Restore uses the last saved output; rule timers restart after reboot.

- **TC1 本地功率条件自动化 / TC1 local power-condition automation**：TC1 增加最多 8 条总功率条件规则，可对单路或全部插座执行开／关，支持高于／低于阈值及立即／持续触发。条件连续满足期间只执行一次，条件解除后重新计时；无效采样中断计时，本地按键优先。原有定时任务与二进制备份格式保留。
  TC1 adds up to eight total-power rules targeting one or all outlets, with above/below thresholds and immediate or sustained triggering. Each continuous matching condition triggers once and rearms after the condition clears. Invalid samples interrupt timing, and local buttons take priority. Existing timed tasks and binary backup layouts are retained.

- **S30 Wi-Fi 扫描与配置升级 / S30 Wi-Fi scanning and settings migration**：修复 S30 扫描结果长度、释放与 STA 状态处理，保存配置完成后才执行延迟重启。新配置使用独立 PBL4，自动读取已识别的 PBL1／2／3 布局，保留网络、管理密码、双向配对、名称、计量倍率和累计量。连接清理保留 MQTT 认证／ACL 失败原因，便于排查断连。
  Fix S30 scan-result bounds, allocation release and STA state handling, and defer reboot until settings are saved. The distinct PBL4 layout imports recognized PBL1/2/3 records while retaining networks, administration password, inbound and outbound pairing, names, meter multipliers and energy. MQTT cleanup retains authentication and ACL failure reasons for troubleshooting.

- **网页在线升级按钮与版本路径 / Web update availability and upgrade path**：在线升级仅在检查成功、版本明确且确有可用更新时显示安装按钮，点击时再次核对状态；已是最新版、检查失败或信息缺失时不会安装。保留升级差异确认，并提示 0.9.x 经 1.0.0 升级至后续稳定版的路径。
  Online updates show Install only after a successful check identifies an available version, and recheck availability on click. Up-to-date, failed or incomplete results cannot start installation. The change confirmation remains, with guidance to upgrade 0.9.x through 1.0.0 before later stable releases.

- **大金 G3 屏幕与传感器支持 / Daikin G3 screen and sensor support**：新增带屏幕 BRY88BBA15G 的 ESP32 固件和独立屏幕 MCU，支持原厂协议与能力协商的扩展协议、传感器读数、电池状态、RTC 校时、触摸换页、模块启停和启动维护窗口。新增媒体与显示策略需配套 v1.0.0 屏幕 MCU 和 WebUI。
  Adds ESP32 firmware and a separate screen MCU for BRY88BBA15G, with stock and capability-negotiated extended protocols, sensor readings, battery status, RTC synchronization, touch page navigation, module control and a startup maintenance window. New media and display policies require matching v1.0.0 screen MCU and WebUI.

- **可编排屏幕、天气与提醒 / Screen composition, weather and reminders**：网页可组合时钟、数值、文字、折线和堆叠图表、天气与提醒，按真实屏幕比例预览。支持六组主题、组件配色、壁纸、语言、亮度和每周调光计划；外部字库失败时降级显示，通信和恢复服务继续工作。新增布局（行 × 列）：天气 1×4、2×4，时钟 1×4，reading 1×2；网页预览与 MCU 同步。
  Compose clocks, readings, text, line and stacked charts, weather and reminders with a preview at the real screen aspect ratio. Includes six themes, per-widget colors, wallpaper, language, brightness and weekly dimming. Font resource failures degrade display while communication and recovery services remain available. New layouts (rows × columns): weather 1×4 and 2×4, clock 1×4, and reading 1×2, with matching WebUI and MCU rendering.

- **ESP32、屏幕和字库在线更新 / Online updates for ESP32, screen and font**：ESP32 可从 GitHub、国内和国际镜像检查并安装签名更新，RC 构建使用独立候选通道。屏幕和字库可在局域网页资源页检查、下载并校验后安装；屏幕大文件上传需要本地直连。免拆迁移先更新 ESP32 并保留原厂屏幕，再按需直接安装社区屏幕应用，保留原厂引导区。安装工具与固件从同一版本下载页配套获取，或使用更新的兼容版本。
  ESP32 can check and install signed updates from GitHub, China and global mirrors; RC builds use a separate candidate channel. Screen applications and fonts can be checked, downloaded and verified from the LAN resource page; large screen uploads require direct LAN access. Wireless migration updates ESP32 first while preserving the stock screen, then optionally installs the community screen application directly while preserving the stock boot region. Get matching tools and firmware from the same release download page, or use a newer compatible release.

- **M1 校时恢复重试 / M1 clock recovery retries**：主控时间读回暂时失败时有界重试，网络校时失败后独立安排重试，减少短暂通信异常造成的时间不同步。
  Retries transient MCU clock readback failures within a bound and schedules network time retries independently, reducing clock desynchronization after temporary communication failures.

- **S30 定时、功率自动化与原厂安装 / S30 schedules, power automation and stock installation**：S30 的插座定时和功率自动化与 TC1 行为对齐，补齐原厂 HTTP 80 端口 OTA 安装工具及教程；继续使用原生 RBL/STOCK_UA 镜像。
  Aligns S30 socket schedules and power automation with TC1 and adds a stock OTA installer using HTTP port 80 with instructions. S30 continues to use native RBL/STOCK_UA images.

- **统一网页与 G3 演示 / Shared WebUI and G3 demos**：更新公共网页的插座自动化和功率刷新，新增 G3 布局、亮度、天气、提醒与在线更新设置，提供屏幕设计和设备网页演示。大金下载分为已验证 G2 与带屏幕 G3，G1 适配尚未确认。
  Updates shared socket automation and power refresh, adds G3 layout, brightness, weather, reminder and online update settings, and provides screen design and device WebUI demos. Daikin downloads distinguish verified G2 from the G3 display model; G1 compatibility remains unconfirmed.

- **G3 NOR 与壁纸上传修复 / G3 NOR and wallpaper upload fixes**：修复壁纸上传失败，以及上传后 PM2.5/TVOC 读数未恢复、后续 OTA 受阻的问题。NOR 默认使用四线硬件 SFC。
  Fixes wallpaper upload failures and the PM2.5/TVOC readings failing to resume afterward, which also blocked later OTA uploads. NOR defaults to hardware quad SFC.

- **G3 原厂天气与 Linux 迁移 / G3 stock weather and Linux migration**：保留原厂屏幕 MCU 时，ESP32 将真实当前天气转换为原厂温度、湿度和天气图标；室外 PM2.5 保留缺测。新增 Linux 蓝牙配网脚本，免拆迁移教程补齐实际 STA MAC、2.4 GHz Wi-Fi 和原厂网关应答步骤。修复 ESP32 以 80 MHz 运行时 TLS 握手超时导致的天气缺测。
  With the stock screen MCU, ESP32 converts real current weather into factory temperature, humidity and condition fields; outdoor PM2.5 remains missing. Adds Linux Bluetooth provisioning and documents the actual STA MAC, 2.4 GHz Wi-Fi and factory gateway responses for wireless migration. Fixes missing weather caused by TLS handshake timeouts with the ESP32 running at 80 MHz.

- **G3 启动与在线升级负载 / G3 startup and online update load**：ESP32 按原厂使用 10–80 MHz 动态调频和自动轻睡眠，Wi-Fi 稳定后关闭恢复热点；MCU 空闲时浅层等待，并协调 ESP32 唤醒。屏幕先完成字库加载再开启传感器，降低初始化并发负载。修复 OTA 准备失败和上传中断；支持屏幕正常运行时连续更新，完成后恢复传感器。
  ESP32 follows the stock 10–80 MHz dynamic frequency and automatic light-sleep policy, closing the recovery access point after Wi-Fi stabilizes. The MCU waits in shallow sleep while idle and coordinates ESP32 wake. The screen loads fonts before enabling sensors to reduce concurrent startup load. Fixes OTA preparation failures and interrupted uploads. Consecutive updates work while the screen runs normally, with sensors resuming afterward.

- **G3 充电与网络图标 / G3 charging and network icons**：电池图标在 USB 供电时显示闪电，联网圆点改为 Wi-Fi 图标，断网时显示斜线。修正外部供电与电池对应的熄屏时间选择，网页预览同步屏幕显示。修复拔掉 USB 后充电图标仍亮的问题。
  The battery icon shows a lightning mark while powered by USB. A Wi-Fi icon replaces the network dot and shows a slash while offline. Corrects the external-power and battery screen-timeout selection and keeps the WebUI preview aligned with the display. Fixes the charging icon remaining on after USB is disconnected.

- **G3 长按关机 / G3 long-press shutdown**：修复长按关机后立即重新启动。关机后等待松键，USB 保持供电时需重新长按约 2 秒开机；短按切页和唤醒保持可用。从熄屏开始持续长按也可关机，不再只执行唤醒。最小维护黑屏状态下也支持长按关机和重新开机；传输固件时禁止按键关机。
  Fixes immediate restart after a long-press shutdown. Shutdown waits for key release; when USB keeps the MCU powered, a new press of about 2 seconds turns it on. Short-press paging and wake remain available. A sustained press from a sleeping display now shuts down instead of only waking it. Long-press shutdown and restart also work in minimal recovery with a black display; power-key shutdown is disabled during firmware transfer.

- **G3 屏幕网页直接安装 / G3 direct screen installation from the WebUI**：首次从原厂屏幕安装和后续社区屏幕升级均可直接选择在线安装或上传文件。一次确认后自动校验、传输并激活，确认新 MCU 正常启动后显示安装成功。修复首次安装后偶发黑屏，以及在线下载误报参数无效的问题。更新提示的换行不再显示为问号。
  Both first installation from stock screen firmware and later community updates support online installation or file upload. One confirmation starts verification, transfer and activation; success appears after the new MCU starts normally. Fixes intermittent black screens after first installation and invalid-parameter errors during online downloads. Update-message line breaks no longer appear as question marks.

- **G3 云端实时读数 / G3 live cloud readings**：同时连接局域网和 MQTT 时，云端卡片和详情页使用较新的传感器读数，避免旧局域网快照使 G3 显示无数据；按硬件型号选择 G3 详情页。
  When LAN and MQTT are both connected, cloud cards and details use the newer sensor readings, preventing an older LAN snapshot from leaving G3 with no data. The G3 detail page is selected by hardware identity.

- **G3 传感器校准 / G3 sensor calibration**：新增原厂 CO₂ 400 ppm 与 TVOC 校准入口。网页简要说明预热和参考环境条件，显示采样及发送、应答状态，发命令前可取消。TVOC 完整厂家校准条件尚未公开，页面同步说明。
  Adds factory CO₂ 400 ppm and TVOC calibration controls. The WebUI explains warmup and reference conditions, reports sampling, command transmission and acknowledgement, and permits cancellation before transmission. Complete manufacturer conditions for TVOC calibration remain unpublished and are identified in the UI.

- **中枢请求调度与 HomeKit 状态恢复 / Hub request scheduling and HomeKit recovery**：修复 HTTP / UDP 请求的回执匹配、忙状态处理和设备状态刷新，约束临时内存与等待队列；过期或其它设备的响应不能覆盖当前状态，已发送控制不自动重放。补齐 S30、A1 新风与 G3 的能力和有效传感器映射。
  Fix HTTP / UDP receipt matching, busy handling and device-state refresh with bounded temporary memory and waiting queues. Expired or other-device responses cannot replace current state, and issued controls are not automatically replayed. Complete capability and valid-sensor mapping for S30, A1 fresh-air variants and G3.

- **中枢计量与 Apple 家庭显示边界 / Hub metering and Apple Home display support**：中枢网页显示 TC1 功率与 S30 电压、电流、功率、电量，计量失效或过期时清除旧值。HAP 通过 Eve 自定义特征提供整机 W / kWh；Apple 家庭不显示这些自定义读数，支持相应特征的第三方客户端可读取。
  Hub web pages show TC1 power and S30 voltage, current, power and energy, clearing invalid or expired readings. HAP exposes whole-device W / kWh through Eve custom characteristics. Apple Home does not display these custom readings; third-party clients supporting them can read the data.

- **G3 媒体、推送与显示策略 / G3 media, push and display policies**：配套 v1.0.0 ESP32、屏幕 MCU 与 WebUI 支持 JPEG / MJPEG 媒体、URL 来源和上传 / 推送流程、通知队列与过期以及显示策略。资源上传和激活前核对能力、容量及校验值；屏幕、恢复镜像和字库使用同一发布的固定资产。
  Matching v1.0.0 ESP32 firmware, screen MCU and WebUI support JPEG / MJPEG media, URL sources and upload / push workflows, notification queues and expiry, and display policies. Check capabilities, capacity and digests before uploading or activating resources. Use pinned screen, recovery and font assets from the same release.

### v0.9.27 起的更新记录 / Changelog from v0.9.27

- **M1** 可从网页编辑和恢复甲醛及 PM2.5 两档阈值。配套传感器主控 v0.9.3 加入四种可试听的短音，以及可导入、播放和设为闹钟的 RTTTL 曲目。传感器主控需独立升级。
  Edit or reset the two formaldehyde and PM2.5 thresholds in the WebUI. The separate v0.9.3 sensor controller added four alarm sounds and a custom RTTTL melody that can be imported, previewed or used for alarms.
- **大金 G1/G2 平台 / Daikin G1/G2 platform** 加入 CO₂ 诊断与参考环境校准、CM1106 兼容性修复及原厂算法的温湿度补偿。温度补偿默认减去 4.9 °C，湿度随补偿后的温度重新计算，可在网页调整。
  Adds CO₂ diagnostics and reference calibration, CM1106 compatibility fixes and factory-style temperature and humidity compensation. The default temperature offset subtracts 4.9 °C. Relative humidity uses the compensated temperature. Both adjustments are available in the WebUI.

#### 各版本原始日志 / Original notes by version

[v0.9.27](https://phicomm-io.github.io/releases/v0.9.27/notes.md) · [v1.0.0-rc](https://phicomm-io.github.io/releases/v1.0.0-rc/notes.md) · [v1.0.0-rc.1](https://phicomm-io.github.io/releases/v1.0.0-rc.1/notes.md) · [v1.0.0-rc.2](https://phicomm-io.github.io/releases/v1.0.0-rc.2/notes.md) · [v1.0.0-rc.3](https://phicomm-io.github.io/releases/v1.0.0-rc.3/notes.md) · [v1.0.0-rc.4](https://phicomm-io.github.io/releases/v1.0.0-rc.4/notes.md) · [v1.0.0-rc.5](https://phicomm-io.github.io/releases/v1.0.0-rc.5/notes.md) · [v1.0.0-rc.6](https://phicomm-io.github.io/releases/v1.0.0-rc.6/notes.md) · [v1.0.0-rc.7](https://phicomm-io.github.io/releases/v1.0.0-rc.7/notes.md) · [v1.0.0-rc.9](https://phicomm-io.github.io/releases/v1.0.0-rc.9/notes.md)

## v1.0.0-rc.9

RC9 为候选测试版本，汇总上一公开候选版 RC7 到 RC9 的累计改动，包含 RC8 标签引入的修复。升级前备份配置，并选择与设备型号及变体一致的镜像。
RC9 is a release candidate. These notes cover all changes since RC7, the previous public candidate, including the fixes introduced at the RC8 tag. Back up your settings and select the image for your model and variant.

- **TC1 和 S30M-V1B 功率显示 / TC1 and S30M-V1B power displays**。设备随功率样本上报采样时间差和上报周期。首页在短暂无新样本时保留最近读数，到两个周期后才显示「—」。TC1 为 10 秒，S30M-V1B 为 30 秒。
  Devices report the sample age and reporting interval with each power reading. The home page keeps the last reading between reports and shows a dash after two reporting intervals, 10 seconds on TC1 and 30 seconds on S30M-V1B.

- **TC1 网络内存余量 / TC1 network memory headroom**。为网络和实时操作系统预留 8 KiB 内存。
  Reserve 8 KiB of memory for networking and the real-time operating system.

- **HTTP、MQTT 与局域网发现内存占用 / HTTP, MQTT, and LAN discovery memory use**。按实际大小分配设备能力数据的缓存，减少 HTTP 和 MQTT 状态回复的复制。MQTT 发送可复用消息缓冲区，局域网发现等到网络就绪后再分配缓冲区。
  Size device capability caches to the encoded data and reduce copies when serving HTTP and MQTT status replies. Reuse MQTT send buffers and defer LAN discovery buffer allocation until the network is ready.

- **A1 与 Home Assistant 控制 / A1 control from Home Assistant**。修复 A1 使用联动主题时收不到 Home Assistant 控制命令的问题。
  Restore Home Assistant command delivery to A1 when linkage topics are in use.

- **大金 G3 免拆迁移 / Daikin G3 wireless migration**。修复迁移工具生成的临时 MQTT 根证书，避免设备因证书缺少 CA 标记而拒绝连接。免拆迁移要求原厂 ESP32 支持下载根证书，已验证 V01.02.00。旧版若不支持，使用串口安装 ESP32。
  Mark the temporary MQTT root certificate as a CA so the stock device accepts it. Wireless migration requires stock ESP32 firmware that can download a root certificate, as verified on V01.02.00. Use serial installation for older builds without that capability.

- **大金 G3 Wi-Fi 恢复和换网 / Daikin G3 Wi-Fi recovery and network changes**。改善已配网设备掉线后的重连。换网时先试连并取得 IP，再写入新配置。试连超时或保存失败会恢复原配置。
  Improve reconnection after a configured device drops off Wi-Fi. Test new credentials and obtain an IP address before saving them. A timeout or save failure restores the previous settings.

- **大金 G3 原厂配网与 MCU 握手 / Daikin G3 stock provisioning and MCU handshake**。恢复对已验证原厂配网流程的支持。在未保存原厂网关标识时，仍向原厂 MCU 返回兼容的网关标识。
  Restore support for the verified stock provisioning flow. The ESP32 supplies a compatible gateway identity to the stock MCU when no original gateway identity is saved.

- **大金 G3 屏幕升级指南 / Daikin G3 screen update guide**。补充 WebUI 升级条件、镜像核对和常见故障的恢复步骤。用局域网浏览器直接打开 G3 设备网页，并选择与 ESP32 固件配套的屏幕镜像。
  Document the WebUI requirements, image checks, and recovery steps for common failures. Open the G3 device page directly over the LAN and select the screen image that matches the ESP32 release.

## v1.0.0-rc.7

### 发布后补充 / Post-publication additions

以下条目依据 RC6→RC7 实际源码差异补录。
The following entries complete the RC6-to-RC7 source audit.

- **S30M-V1B 假在线恢复 / Recover stalled S30M-V1B links**：修复 Wi-Fi 仍关联但单播接收停止、设备无法访问的问题：检查网关连通性并由 Wi-Fi 所有者执行受限自动重连。
  Recover when Wi-Fi remains associated but unicast reception stalls and the device becomes unreachable, using gateway checks and bounded reconnects owned by the Wi-Fi service.

- **S30M-V1B 高读取压力下的网络检查 / Nonblocking S30M-V1B link checks**：修复 TCP/IP 队列满时网络健康检查阻塞局域网接收的问题，避免高频 UDP 读取进一步拖住接收处理。
  Keep link-health checks from blocking LAN reception when the TCP/IP queue is full, including under high-rate UDP reads.

- **S30M-V1B 在线检查与升级 / S30M-V1B online update checks**：增加在线版本检查、升级状态与原生 RBL 升级入口；核对设备型号、镜像大小和 SHA-256，保留 STOCK_UA/RBL 格式。
  Add online version checks, update status and native RBL updates, checking model, image size and SHA-256 while retaining STOCK_UA/RBL formats.

- **TC1 长按不再触发 SDK 提前清参 / Prevent premature SDK resets on TC1**：禁用 SDK EasyLink 的独立按键回调，避免长按约 3 秒就清除参数分区、抢在社区固件的 5 秒/10 秒重置手势之前执行。
  Disable the separate SDK EasyLink button callback so a roughly three-second hold cannot erase parameter partitions before the community firmware handles its five- and ten-second reset gestures.

- **修正设备默认名称与型号显示 / Correct default names and displayed models**：网页标题、默认名称和发现信息使用实际整机型号，修复旧默认名称；保留用户自定义名称，S30M-V1B 不再显示 OpenBK 或模块名称。
  Use actual product models in page titles, default names and discovery; migrate old defaults while preserving custom names. S30M-V1B no longer exposes OpenBK or its module name as its product name.

- **G3 天气请求与内存修复 / Fix G3 weather requests and memory use**：修正天气服务请求与证书配置，降低响应解析的内存压力，并为 Open-Meteo 的 TLS 握手留出足够时间，改善天气长期占位符问题。
  Correct weather-provider requests and certificate configuration, reduce response-parsing memory pressure and allow enough time for Open-Meteo TLS handshakes to improve weather availability.

- **G3 摄像头来源切换后恢复 TLS 校验 / Restore TLS verification after camera changes**：修复复用摄像头连接时跳过证书校验的状态残留；从允许不校验证书的来源切回要求校验的 HTTPS 来源后，重新启用证书验证。
  Clear the lingering insecure state on a reused camera connection so switching back to an HTTPS source that requires verification re-enables certificate checks.

- **G3 屏幕升级期间的串口交接 / Fix UART handoff during G3 screen updates**：屏幕进入原始升级通道前排空旧媒体数据，升级期间拒绝业务回复和迟到视频帧，并按确认的重启事件回到启动波特率；这不等于解决部分设备的暖升级乱码故障。
  Drain old media before raw screen-OTA handoff, reject business replies and late video frames during transfer, and return to boot baud after acknowledged MCU restarts. The separate warm-OTA corruption issue on some devices remains unresolved.

- **G3 屏幕绘制与传输开销优化 / Reduce G3 rendering and transport overhead**：配套屏幕主控优化 JPEG、透明叠图、DMA 与增量绘制，降低空闲轮询开销；实际摄像头帧率仍受图像大小和屏幕处理速度限制，需独立升级配套屏幕主控。
  The matching screen MCU improves JPEG, transparent overlays, DMA and incremental rendering, while reducing idle polling overhead. Camera frame rate still depends on image size and screen throughput; the matching screen MCU needs a separate update.


**RC7 为候选测试版本，包含 RC6 以来的累计变更。升级前备份配置，按型号与变体选择镜像。**

**RC7 is a release candidate with cumulative changes since RC6. Back up configuration and select the matching model and variant.**

- **升级范围与独立主控 / Upgrade scope and separate MCUs**：RC7 累计包含 RC6 之后的有效功能与修复。升级前备份配置并选择对应型号、变体。Wi-Fi OTA 不会自动升级 M1 传感器主控或 G3 屏幕；M1 新增 CRC 修复属于独立、尚未发布的主控更新，不包含在本 Wi-Fi 固件中。原厂 M1 17.x 迁移仍不推荐，G1 适配尚未确认。
  RC7 includes the effective additions and fixes since RC6. Back up configuration and select the matching model and variant. Wi-Fi OTA does not automatically update the M1 sensor MCU or G3 screen. The new M1 CRC fix belongs to a separate, unreleased sensor MCU update and is not bundled in this Wi-Fi firmware. Migration from stock M1 17.x remains discouraged; G1 compatibility remains unconfirmed.

- **中枢请求调度与 HomeKit 恢复 / Hub scheduling and HomeKit recovery**：整理中枢读写请求、能力缓存、设备在线状态与错误反馈，修复 HomeKit 配对及服务恢复；内置 Broker 已移除，局域网设备使用配对 UDP，上游 MQTT 使用外部 Broker。可选 HomeKit 桥接仍为实验功能且默认关闭，不包含 Matter。 精简中枢前端资源，以满足原厂 OTA 容量限制。
  Improve hub read/write scheduling, capability caching, device liveness and errors, and fix HomeKit pairing and service recovery. The embedded broker is removed: LAN peers use paired UDP and upstream MQTT uses an external broker. The optional HomeKit bridge remains experimental and off by default; Matter is not included. Trim hub frontend resources to fit the stock OTA capacity limit.

- **中枢计量与家庭显示 / Hub metering and Home display**：完善 TC1、S30、A1 及空气传感器在中枢中的型号、名称、计量与家庭服务映射；功率更新不刷新其它传感器的采样时间，避免用重复状态维持旧读数。
  Complete model, name, metering and Home service mappings for TC1, S30, A1 and air sensors. Power updates do not refresh other sensors’ sample timestamps, preventing repeated status from keeping old readings alive.

- **M1 内存与主控上传缓存 / M1 memory and MCU upload buffers**：减少 M1 解码过程中的复制，并在主控上传结束后释放上传缓存；保持现有主控升级协议和校验流程。
  Reduce M1 decoder copies and release sensor-MCU upload buffers after transfer, retaining the existing MCU update protocol and verification.

- **原厂依据的传感器补偿与校准 / Factory-informed sensor compensation and calibration**：将可核实的原厂传感器校准、补偿及初始化行为用于 M1 与大金 G2/G3，保留原始数据和有效性判定。读数偏移、恢复与清除按各型号能力执行；M1 主控端改动仍需独立升级。不能把软件补偿当成标准气体标定。
  Apply verified factory calibration, compensation and initialization behavior to M1 and Daikin G2/G3 while retaining raw data and validity checks. Offsets, restoration and reset follow model capabilities; M1 MCU-side changes still require a separate update. Software compensation does not replace reference-gas calibration.

- **PM 休眠与真实采样年龄 / PM sleep and true sample age**：大金 G2 支持 PM 夜间停机与恢复。PM 读数按声明有效期保留真实采样年龄，白天最多 120 秒、夜间最多 1 小时；通信失联仍按短时限失效。M1、局域网、中枢与前端不再用转发或重复回包把旧采样变新。
  Daikin G2 supports scheduled PM shutdown and resume. PM samples retain their true age within the declared lifetime, up to 120 seconds by day or one hour at night; short communication timeouts still apply. M1, LAN, hub and frontend forwarding or repeated replies no longer make old samples appear new.

- **G3 媒体、推送与通知队列 / G3 media, push and notification queues**：完善 JPEG/MJPEG、URL 来源、上传和推送流程，支持稳定通知更新、队列策略及独立过期时间；资源上传与激活检查能力、容量和校验值。摄像头流保留正在发送帧，以最新完整帧替换待发送旧帧，减少积压。
  Complete JPEG/MJPEG, URL sources, upload and push flows with stable notification updates, queue policies and independent expiry. Resource upload and activation check capabilities, capacity and digests. Camera streaming preserves the in-flight frame and replaces queued old frames with the latest complete frame to reduce backlog.

- **摄像头位置与区域适配 / Camera position and region fitting**：从摄像头设置直接打开已有组件，调整位置、大小和画面适配。整行摄像头铺满区域宽度；完整显示模式靠区域顶部，裁剪模式保留居中。网页预览与配套屏幕渲染同步。
  Open the existing camera widget from camera settings to adjust position, size and picture fit. Full-row cameras fill the region width; contain mode aligns to the top while cover remains centered. Web preview and the matching screen renderer agree.

- **指定主页与每页熄屏策略 / Selectable home and per-page standby**：可指定双击返回的主页，并按页独立设置电池与外电等待时间及熄屏亮度；未独立配置的页面继承全局，每周计划继续优先。页面排序保留稳定标识，删除页自动清理引用。旧屏幕仅开放其支持的设置；实际保存改变才递增策略修订号。
  Choose the page reached by double tap and set each page’s battery/external-power idle delays and brightness. Pages without overrides inherit global settings; weekly plans retain priority. Stable page IDs survive reordering and deleted references are pruned. Older screens expose only supported settings; policy revisions advance only for actual changes.

- **TVOC 预热倒计时与时长 / TVOC warmup countdown and duration**：显示真实测量预热倒计时，支持原厂自动或自定义 1–60 分钟，禁止跳过。修改后按已运行时间重算，不重启测量，也不伪造有效读数。预热中的已识别硬件可结束启动加载；失联或未知状态不显示误导倒计时。设置保存于 ESP 并在屏幕新会话时重放，手动校准等待时间保持独立。
  Show measured warmup remaining time and select factory automatic timing or a custom 1–60 minutes; skipping is rejected. Changes use elapsed measurement time without restarting measurement or fabricating valid readings. Identified warming hardware can complete startup loading; unknown/offline states show no misleading countdown. ESP persists and replays settings on a new screen session; manual calibration timing remains separate.

- **串口丢失恢复与状态内存 / UART loss recovery and bounded status memory**：观察到串口硬件溢出或接收环丢字节时，由接收所有者丢弃残片并在边界重同步，保留 CRC、会话与序号验证。维护查询兼容 v3/v4 诊断，额外丢失统计不扩充普通状态；减少视频期间状态编码的内存峰值。
  After observed UART overrun or receive-ring loss, the receive owner discards fragments and resynchronizes at a boundary while preserving CRC, session and sequence validation. Maintenance queries accept v3/v4 diagnostics; extra loss counters stay out of ordinary status. Reduce status-encoding memory peaks during video.

- **时间同步回退 / Time synchronization fallback**：NTP 配置增加 time.windows.com 作为第三来源。完全断电后时间需等待网络授时，天气在时间有效后首次获取；同步恢复后向屏幕下发时间与天气。
  Add time.windows.com as a third NTP source. After complete power loss, time waits for network synchronization and weather starts fetching once time is valid; synchronized time and weather are then delivered to the screen.

- **G3 暖升级已知问题 / Known G3 warm-OTA issue**：部分设备在屏幕 MCU 暖升级安装阶段卡住或出现乱码，需要断开 USB 与电池两路电源后重新上电；只拔 USB 或只重启 ESP 不等于完整断电。最终候选屏幕主控构建仍待实机验收。默认 UART 保持 115200；高波特率和高帧率实验不作为可靠性承诺。升级前保留恢复方法与备份。
  Some devices stall or show garbled output during screen-MCU warm-OTA installation and need complete power removal from both USB and battery before restart. Removing USB alone or restarting only ESP is not complete power removal. The final candidate screen-MCU build still awaits device acceptance. UART remains at 115200 by default; high-baud and high-frame-rate experiments are not a reliability guarantee. Retain recovery access and backups before updating.

- **下载与升级资产核验 / Download and update asset verification**：更新免拆迁移说明和分型号下载，核对所选镜像版本、变体与校验值。S30 继续使用原生 RBL/STOCK_UA；G3 屏幕、恢复镜像、字库与 ESP 资源分别固定来源，不能混用其它型号或版本资产。
  Update migration guides and model-specific downloads with selected image version, variant and digest checks. S30 retains native RBL/STOCK_UA images. G3 screen, recovery, font and ESP resources have separate pinned provenance; do not mix assets from other models or releases.

## v1.0.0-rc.6

**RC6 为候选测试版本，稳定通道仍为 v0.9.27。升级前备份配置；ESP32 与屏幕 MCU 分别更新。**

**RC6 is a release candidate. The stable channel remains v0.9.27. Back up configuration; update ESP32 and screen MCU separately.**

- **大金 G3 屏幕与传感器支持 / Daikin G3 screen and sensor support**：新增带屏幕 BRY88BBA15G 的 ESP32 固件与独立屏幕 MCU 发布。支持原厂 MCU 协议和当前 RC6 扩展协议、传感器读数、电池状态、RTC 授时、触摸换页、模块启停和启动维护窗口。
  Adds ESP32 firmware and a separate screen MCU release for BRY88BBA15G. Supports the stock MCU and current RC6 extensions, sensor readings, battery status, RTC synchronization, touch page navigation, module control and a startup maintenance window.

- **可编排屏幕、天气与提醒 / Screen composition, weather and reminders**：网页可组合时钟、数值、文字、折线和堆叠图表、天气与提醒，按真实屏幕比例预览。支持六组主题、组件配色、壁纸、语言、亮度和每周调光计划；外部字库失败时降级显示，通信和恢复服务继续工作。新增布局（行 × 列）：天气 1×4、2×4，时钟 1×4，reading 1×2；网页预览与 MCU 同步。
  Compose clocks, readings, text, line and stacked charts, weather and reminders with a preview at the real screen aspect ratio. Includes six themes, per-widget colors, wallpaper, language, brightness and weekly dimming. Font resource failures degrade display while communication and recovery services remain available. New layouts (rows × columns): weather 1×4 and 2×4, clock 1×4, and reading 1×2, with matching WebUI and MCU rendering.

- **ESP32、屏幕和字库在线更新 / Online updates for ESP32, screen and font**：ESP32 可从 GitHub、国内和国际镜像检查并安装签名更新，RC 构建使用独立候选通道。屏幕和字库可在局域网页资源页检查、下载并校验后安装；屏幕大文件上传需要本地直连。免拆迁移先更新 ESP32 并保留原厂屏幕，再按需直接安装社区屏幕应用，保留原厂引导区。安装工具与固件从当前 RC6 下载页配套获取，或使用更新的兼容版本。
  ESP32 can check and install signed updates from GitHub, China and global mirrors; RC builds use a separate candidate channel. Screen applications and fonts can be checked, downloaded and verified from the LAN resource page; large screen uploads require direct LAN access. Wireless migration updates ESP32 first while preserving the stock screen, then optionally installs the community screen application directly while preserving the stock boot region. Get matching tools and firmware from the current RC6 download page, or use a newer compatible release.

- **M1 校时恢复重试 / M1 clock recovery retries**：主控时间读回暂时失败时有界重试，网络校时失败后独立安排重试，减少短暂通信异常造成的时间不同步。
  Retries transient MCU clock readback failures within a bound and schedules network time retries independently, reducing clock desynchronization after temporary communication failures.

- **S30 定时、功率自动化与原厂安装 / S30 schedules, power automation and stock installation**：S30 的插座定时和功率自动化与 TC1 行为对齐，补齐原厂 HTTP 80 端口 OTA 安装工具及教程；继续使用原生 RBL/STOCK_UA 镜像。
  Aligns S30 socket schedules and power automation with TC1 and adds a stock OTA installer using HTTP port 80 with instructions. S30 continues to use native RBL/STOCK_UA images.

- **统一网页与 G3 演示 / Shared WebUI and G3 demos**：更新公共网页的插座自动化和功率刷新，新增 G3 布局、亮度、天气、提醒与在线更新设置，提供屏幕设计和设备网页演示。大金下载分为 1/2 代与带屏幕 3 代。
  Updates shared socket automation and power refresh, adds G3 layout, brightness, weather, reminder and online update settings, and provides screen design and device WebUI demos. Daikin downloads distinguish G1/G2 from the G3 display model.

- **G3 NOR 与壁纸上传修复 / G3 NOR and wallpaper upload fixes**：修复壁纸上传失败，以及上传后 PM2.5/TVOC 读数未恢复、后续 OTA 受阻的问题。NOR 默认使用四线硬件 SFC。
  Fixes wallpaper upload failures and the PM2.5/TVOC readings failing to resume afterward, which also blocked later OTA uploads. NOR defaults to hardware quad SFC.

- **G3 原厂天气与 Linux 迁移 / G3 stock weather and Linux migration**：保留原厂屏幕 MCU 时，ESP32 将真实当前天气转换为原厂温度、湿度和天气图标；室外 PM2.5 保留缺测。新增 Linux 蓝牙配网脚本，免拆迁移教程补齐实际 STA MAC、2.4 GHz Wi-Fi 和原厂网关应答步骤。修复 ESP32 以 80 MHz 运行时 TLS 握手超时导致的天气缺测。
  With the stock screen MCU, ESP32 converts real current weather into factory temperature, humidity and condition fields; outdoor PM2.5 remains missing. Adds Linux Bluetooth provisioning and documents the actual STA MAC, 2.4 GHz Wi-Fi and factory gateway responses for wireless migration. Fixes missing weather caused by TLS handshake timeouts with the ESP32 running at 80 MHz.

- **G3 启动与在线升级负载 / G3 startup and online update load**：ESP32 按原厂使用 10–80 MHz 动态调频和自动轻睡眠，Wi-Fi 稳定后关闭恢复热点；MCU 空闲时浅层等待，并协调 ESP32 唤醒。屏幕先完成字库加载再开启传感器，降低初始化并发负载。修复 OTA 准备失败和上传中断；支持屏幕正常运行时连续更新，完成后恢复传感器。
  ESP32 follows the stock 10–80 MHz dynamic frequency and automatic light-sleep policy, closing the recovery access point after Wi-Fi stabilizes. The MCU waits in shallow sleep while idle and coordinates ESP32 wake. The screen loads fonts before enabling sensors to reduce concurrent startup load. Fixes OTA preparation failures and interrupted uploads. Consecutive updates work while the screen runs normally, with sensors resuming afterward.

- **G3 充电与网络图标 / G3 charging and network icons**：电池图标在 USB 供电时显示闪电，联网圆点改为 Wi-Fi 图标，断网时显示斜线。修正外部供电与电池对应的熄屏时间选择，网页预览同步屏幕显示。修复拔掉 USB 后充电图标仍亮的问题。
  The battery icon shows a lightning mark while powered by USB. A Wi-Fi icon replaces the network dot and shows a slash while offline. Corrects the external-power and battery screen-timeout selection and keeps the WebUI preview aligned with the display. Fixes the charging icon remaining on after USB is disconnected.

- **G3 长按关机 / G3 long-press shutdown**：修复长按关机后立即重新启动。关机后等待松键，USB 保持供电时需重新长按约 2 秒开机；短按切页和唤醒保持可用。从熄屏开始持续长按也可关机，不再只执行唤醒。最小维护黑屏状态下也支持长按关机和重新开机；传输固件时禁止按键关机。
  Fixes immediate restart after a long-press shutdown. Shutdown waits for key release; when USB keeps the MCU powered, a new press of about 2 seconds turns it on. Short-press paging and wake remain available. A sustained press from a sleeping display now shuts down instead of only waking it. Long-press shutdown and restart also work in minimal recovery with a black display; power-key shutdown is disabled during firmware transfer.

- **G3 屏幕网页直接安装 / G3 direct screen installation from the WebUI**：首次从原厂屏幕安装和后续社区屏幕升级均可直接选择在线安装或上传文件。一次确认后自动校验、传输并激活，确认新 MCU 正常启动后显示安装成功。修复首次安装后偶发黑屏，以及在线下载误报参数无效的问题。更新提示的换行不再显示为问号。
  Both first installation from stock screen firmware and later community updates support online installation or file upload. One confirmation starts verification, transfer and activation; success appears after the new MCU starts normally. Fixes intermittent black screens after first installation and invalid-parameter errors during online downloads. Update-message line breaks no longer appear as question marks.

- **G3 云端实时读数 / G3 live cloud readings**：同时连接局域网和 MQTT 时，云端卡片和详情页使用较新的传感器读数，避免旧局域网快照使 G3 显示无数据；按硬件型号选择 G3 详情页。
  When LAN and MQTT are both connected, cloud cards and details use the newer sensor readings, preventing an older LAN snapshot from leaving G3 with no data. The G3 detail page is selected by hardware identity.

- **G3 传感器校准 / G3 sensor calibration**：新增原厂 CO₂ 400 ppm 与 TVOC 校准入口。网页简要说明预热和参考环境条件，显示采样及发送、应答状态，发命令前可取消。TVOC 完整厂家校准条件尚未公开，页面同步说明。
  Adds factory CO₂ 400 ppm and TVOC calibration controls. The WebUI explains warmup and reference conditions, reports sampling, command transmission and acknowledgement, and permits cancellation before transmission. Complete manufacturer conditions for TVOC calibration remain unpublished and are identified in the UI.

已知问题：此前在读取多项屏幕配置时观察到过 ESP32 任务看门狗重启，原因仍在排查。
Known issue: An ESP32 task watchdog reset was previously observed while reading multiple screen configuration items. Its cause remains under investigation.

[RC6 下载 / Downloads](https://github.com/phicomm-io/iotcloud-community-firmware/releases/tag/v1.0.0-rc.6) · [G3 安装 / G3 installation](https://phicomm-io.github.io/guides/daikin-g3-guide.html)

## v1.0.0-rc.5

**RC 为 Beta 测试版本，稳定通道仍为 v0.9.27。** 本版修复 rc.4 验收中发现的认证、通信与网页问题；重新发布补齐 S30 来电保持、功率自动化和 M1 远程读数，以及 TC1 功率规则。升级前备份配置，设备固件与配套前端一起更新。

### 大金中枢共用网页认证

- 中枢不再单独设置账号密码，改用设备 WebUI 管理密码和会话；未设管理密码时直接进入。同一标签页刷新、切换控制页与中枢页复用有效会话，退出和密码变更清除会话。已有中枢用户名、设备列表、配对与转发设置保留；旧中枢密码停用，用户名继续作为主题命名空间。UDP 配对及外部 MQTT broker 认证继续独立配置。

### 中枢设备参数、功率与 HomeKit 读数

- 中枢网页通过 HTTP→UDP 读取已配对设备状态并发送控制，浏览器只需访问中枢。TC1 列表补齐功率，新读数到达时不再短暂显示空白，计量数据过期时隐藏读数；M1 优先读取首屏状态，初始能力读取失败后恢复可用控件。HomeKit 按 M1 实际传感器有效位更新温湿度与 PM2.5。请求串行合并并校验设备身份与响应编号，过期响应不会覆盖新设备，已发出的写操作不自动重放。远端页面提供已实现的控制与诊断；网络、认证、自动化、升级及备份从目标设备本地网页操作。

### 设备名称与 HomeKit 同步

- 设备提供独立的 name.set 命令，只修改名称。中枢将设备确认的名称同步到 HomeKit；支持写入 ConfiguredName 的客户端可反向修改设备名称，保存成功并读取确认后更新显示。双向同步需要中枢和目标设备均升级到 rc.5，现有配对与设备标识保持。Apple 家庭的普通重命名属于客户端本地别名，不会作为改名命令发送给中枢。

### HTTP 鉴权与控制回执

- HTTP 在排队、业务执行和回复时重新核对认证，退出、密码变化或过期后，排队请求不能继续沿用旧权限。控制回执采用有限预留，TC1 在执行前准备回复空间，减少执行成功却无法确认的情况；收包、按钮与 MQTT 心跳保持独立调度。A1/M1 的连接上限诊断改为报告实际请求值。
- 修复中枢处理 HomeKit 数据时主循环栈占用过大导致的重启。

### TC1 MQTT 与 S30 二进制局域网修复

- TC1 周期上报交由 MQTT owner 线程调度，避免额外上报线程与控制争用。S30 接入共享 UDP v4 的类型化解析、密码配对、原子认证保存及有界回执；可选 SENSOR 订阅被 broker 拒绝时不再断开主 MQTT 连接，并按退避重试。云后端补齐 S30 精确 SENSOR 命令主题 ACL，同时拒绝跨账户与通配符订阅。

### 中枢配对持久化与路由一致性

- 中枢将设备配对凭据与确认的 UDP 路由一起提交，存储失败时不提前启用路由，移除配对流程中的临时密码写入。修复旧配置占用存储导致的中枢写入失败，保留有效配置与配对数据。

### 网页状态与 UTC 时区

- 修复状态代次更新后仍沿用旧快照的问题；设置保存后重新取得对应完整状态。UTC 时区的零分钟偏移按原值显示和保存，不再误变成 UTC+8。

### S30 来电保持、功率规则与 M1 远程读数

- S30 增加来电关闭／开启／保持和最多 8 条本地功率规则；功率严格高于或低于阈值、持续指定秒数后开关，0 秒为立即触发。规则无需 MQTT 或校时，本地按键优先。S30 通过 MessagePack schema 3 发布电压、电流、功率和累计电量的字段描述与数值；同一外部 broker、同一账户的 M1 可独立订阅显示，网页可关闭。保持恢复最近一次已保存的输出，规则计时不跨重启恢复。

### TC1 本地功率条件自动化

- TC1 增加最多 8 条总功率条件规则，可对单路或全部插座执行开／关，支持高于／低于阈值及立即／持续触发。条件连续满足期间只执行一次，条件解除后重新计时；无效采样中断计时，本地按键优先。原有定时任务与二进制备份格式保留。

### S30 Wi-Fi 扫描与配置升级

- 修复 S30 扫描结果长度、释放与 STA 状态处理，保存配置完成后才执行延迟重启。新配置使用独立 PBL4，自动读取已识别的 PBL1／2／3 布局，保留网络、管理密码、双向配对、名称、计量倍率和累计量。连接清理保留 MQTT 认证／ACL 失败原因，便于排查断连。

### 网页在线升级按钮与版本路径

- 在线升级仅在检查成功、版本明确且确有可用更新时显示安装按钮，点击时再次核对状态；已是最新版、检查失败或信息缺失时不会安装。保留升级差异确认，并提示 0.9.x 经 1.0.0 升级至后续稳定版的路径。

### 使用限制

- M1、TC1 在多页面高并发下仍可能返回 busy；M1 的极端并发场景还可能发生连接重置。普通状态读取保持约 5 秒，避免额外开启密集轮询。
- 中枢连续查询多台设备时也可能返回 busy；网页保留已有内容，后续读取恢复后更新。
- S30 使用原生 RBL/STOCK_UA 文件；其他机型按型号与变体选择签名 OTA。M1 普通联网固件升级不更新传感器主控，HomeKit 桥接仍为实验功能。

[RC5 下载与校验文件](https://github.com/phicomm-io/iotcloud-community-firmware/releases/tag/v1.0.0-rc.5) · [按设备查看刷机与使用说明](https://phicomm-io.github.io/)

## v1.0.0-rc.4

**RC 实际属于 Beta 测试版本，稳定通道仍为 v0.9.27。** 本版整理已选择的二进制通信、状态缓存、中枢和网页优化，并新增 S30-V1B。使用前备份配置；设备固件、M1 传感器主控、网页与云平台分别发布。

### HTTP、设备 MQTT 与 UDP 统一二进制接口

- 设备业务默认使用 MessagePack，内部使用类型化参数视图和直接输出；不再保留旧 JSON 业务接口。Home Assistant 独立保留精简 JSON。升级时必须使用本版配套网页及支持发现协议的云平台；旧 JSON 调用方需改造。

### 完整业务状态缓存与独立诊断

- 完整状态保持可读；状态变化标记后合并编码，无变化时复用缓存。运行时、HTTP、面板及串口诊断通过 diagnostics.get 按需读取，采用所有设备共用的固定数字字段编号，缺失字段跳过。原生 MQTT 与 HA 分别记录发送进度，命令回执独立处理。

### 减少重复读取并保留切页内容

- 公共 HTTP 请求串行合并，优先写操作并进行有限确认；合并重复读取、取消过期只读请求并隔离旧响应，不取消已发出的写操作。联动页保留旧内容和未保存表单，成组数据原子更新；修复登录布局及 busy/503 处理。A1 本地刷新圆环动画，A1/M1 普通状态约每 5 秒读取，调速后短时加快确认。

### 修复 busy 分类与 MQTT 内存回退

- A1 将非法参数、版本冲突和存储失败与资源繁忙区分，避免误报 busy。修复 MQTT 缩小接收缓冲失败时的断连处理，保留订阅状态，避免重放保留的工作消息；TC1 二进制 MQTT 不再因消息包含 NUL 字节而拒收。HTTP 最多保留两个等待请求，过载仍有界返回。

### mDNS 发现与经过配对的 UDP 通信

- 内网业务使用统一二进制封包及有界参数解析，支持管理密码配对和已有 MQTT 下发传感器会话授权。同步请求仅借用输入数据，异步操作持有独立数据；精简 mDNS/UDP 的重复逻辑，同时保留发现、配对和重新发现路径。

### 中枢移除内置 Broker，改用 mDNS 与 UDP

- 中枢通过 mDNS 自动发现、UDP 配对及通信，提供统一网页设备管理，保留上游 MQTT、巴法云与实验性 HomeKit 桥接。本地 Home Assistant 及 MQTT 客户端须连接外部 Broker。修复配对存储、转发归属/关联、有限队列及空闲 HTTP 连接回收；旧内置 Broker 配置不能继续作为局域网连接入口。

### 可选网页认证与受保护的配置迁移

- 未设管理密码时直接进入网页且不占登录会话；设密码后使用 token 会话，保留 admin Basic 访问。密码变化、退出及重启按设备认证策略处理。已识别的 0.9.x 配置布局迁移保留原有设置；未知或无法可靠写入的布局进入配置恢复，不盲目覆盖。请在升级前备份，并按各机型迁移/恢复说明操作。

### 精简资源、固定工具链与 iotcloud 主机名

- 配套前端按设备能力裁剪，精简未用资源及格式化依赖；MXCHIP 发布构建使用固定 GCC14 编译器及原 GCC5 运行库，S30 使用 GCC5。DHCP 主机名使用 iotcloud、真实型号及本机有效工厂 MAC 尾号，A1/M1/TC1 协议身份统一为 openiot。

### 新增 S30-V1B 计量插座与原厂免拆安装

- 新增 ORVIBO S30-V1B（BL2028N/BK7231N/HLW8032）：复用公共网页与二进制 HTTP/MQTT/UDP，提供开关、功率/电压/电流/累计电量及持久化倍率设置。默认采用原厂分区布局，发布原生 RBL 和从 0x11000 写入的 STOCK_UA；原厂 2M.1220 已实测正常网络 OTA 首次安装，首次社区启动需重新配网。保留 S30M_V1B_ 热点前缀；灯语及 5 秒/10 秒松手恢复手势见操作说明。网页仅支持 URL OTA。

### 下载与安装

- [RC4 下载与校验文件](https://github.com/phicomm-io/iotcloud-community-firmware/releases/tag/v1.0.0-rc.4)；[S30-V1B 免拆与串口安装](https://phicomm-io.github.io/guides/s30-flash.html)；[S30-V1B 操作、灯语与倍率](https://phicomm-io.github.io/guides/s30-guide.html)。S30 的原生文件不套用其他设备的签名包；请严格按型号、变体与布局选择。

## v1.0.0-rc.3

**Beta 测试版本；稳定版为 v0.9.27。** rc.3 在 rc.2 基础上新增 A1 备用恢复手势，继续包含此前候选版本的功能与修复。

### rc.3 本次新增：A1 备用恢复手势

- 部分 A1 原装触摸面板持续触摸约 2–3 秒后会自行报告松开，无法达到原有 5 秒 / 10 秒恢复门限。本版增加 Wi-Fi 键备用操作：连续短按两次，第 3 次按住 1–2 秒后松手重置网络；连续短按三次，第 4 次按住 1–2 秒后松手恢复出厂。
- 每次短按都要松手，相邻触碰间隔小于 0.3 秒；最后一次按住至少 1 秒、不足 5 秒，并在面板报告松开时才触发。备用手势绕过童锁，不执行本组连击或最终长按的自定义动作。原有 5 秒至不足 10 秒重置网络、至少 10 秒恢复出厂的松手手势继续保留。
- 重置网络后需要重新配网；恢复出厂会清除用户设置。请按 [A1 恢复说明](https://phicomm-io.github.io/guides/a1-guide.html#恢复手势)操作，并先确认可以重新配网。

### rc.3 配套版本

- 联网固件、M1 传感器主控、前端与平台分别发布。测试 M1 v1 功能时使用联网固件 v1.0.0-rc.3、独立传感器主控 v1.0.0-rc 及配套前端；普通 Wi-Fi OTA 不更新传感器主控。HomeKit HAP 仍为实验功能，当前不包含 Matter。

### 继承自 v1.0.0-rc.2（历史完整说明）

**Beta 测试版本。** v1.0.0 的第三个候选版本，主要修复 M1 配置恢复和网页恢复入口，延续 rc.1 的功能与接口。

#### M1 配置恢复

- 配置不兼容、需要确认清空时，仅重置网络不再误报成功或向主控发送成功确认。原始存储继续保留，需在网页明确确认完整清空后重新配网。
- 完整清空仍检查实际存储提交结果；提交失败保留恢复状态并允许重试，提交结果不确定时继续阻止写入。

#### 网页恢复入口

- 修复完整网页“重启与恢复”页没有挂载内容、无法显示清空按钮的问题。
- 完整网页与精简配网页在恢复过程中重新读取配置状态，清空后等待重启并在重连后退出旧的迁移提示。同一页面即可重新配网，普通刷新保留尚未保存的输入。
- 清空请求提交后提示等待重启，防止重复提交；重启后仍需恢复时明确提示清空结果未确认，并允许重试。

#### 已知限制

- 未知第三方配置布局仍需确认清空后重新配置。
- A1 的 Wi-Fi 触摸按键长按无响应仍需另行排查。

### 继承自 v1.0.0-rc.1（历史完整说明）

v1.0.0 的第二个候选版本，延续已发布 v1.0.0-rc 的功能；本节列出通用数值来源、大金中枢与网页入口的增量。HomeKit 对本机传感器的支持沿用已发布 RC。

#### 大金中枢管理列表

- 中枢自动出现在自己的设备列表，可直接查看本机传感器并进入设备设置。本机项不占用 12 个外部设备名额，也不能被当作外部设备删除或重复注册。

#### 本地管理与版本转换

- 首次设置中枢及打开本地管理时，不再强制预先设置设备网页密码；已有网页密码时仍需正确鉴权。中枢本地账户的登录密码仍独立保留。
- 声明转换能力的新版 full，可在局域网网页选择匹配的 hub 签名包并明确确认切换，不再要求先设置网页密码；已有密码时仍需鉴权。机型、签名与实际 OTA 容量检查继续有效，转换保留联网配置；普通 OTA 继续隔离变体，不支持直接 hub → full OTA。

#### HomeKit 状态显示

- 调整 HomeKit 开关或重置配对后，网页会在等待重启期间继续检查状态；服务恢复后显示当前状态，会话失效时提示重新登录。等待期间不重复提交开关或重置请求，也不显示过期配对码。

#### 通用数值来源

- 设备以传感器数据 schema 2 发布任意字段 ID 及其名称、类型、单位、数值、有效标志和读数年龄（`name/type/unit/value/valid/age_ms`）。TC1 功率、A1 主风机生效输出、大金和 M1 的传感器读数均声明为 `number`；A1 输出为 0–100%，不是 RPM。无效数值使用 `null`，不以 0 代替。
- M1 显示配置 schema 4 按“设备 + 字段”选择来源，不再按设备型号适配。来源设备增加数值字段后，无需新增型号映射；M1 仅接受类型和单位匹配的 `number`。缺失、无效或 `unknown` 等非数值字段不再沿用旧读数；协议保留未来类型扩展。

读数沿用启动标识 `boot`、序号 `sequence` 和 `age_ms` 判断新鲜度，区分重启前后数据、重复消息及过期读数。

本版传感器数据采用 schema 2、M1 显示配置采用 schema 4，不兼容 v1.0.0-rc 的对应旧接口；自定义调用方需按 RC1 协议调整，并使用配套前端。

[查看自 0.9.27 以来的功能介绍、设备指南与下载](https://phicomm-io.github.io/)。候选版本与稳定版本分开展示；本节不替代已发布 v1.0.0-rc 的完整说明。

### 继承自 v1.0.0-rc（历史完整说明）

v1.0.0 候选版本，包含设备固件、M1 传感器 MCU、WebUI 与云平台的配套更新。

#### 通用与平台

- 设备网页、管理平台、配网页和服务反馈支持简体中文 / English。新增独立保存的设备语言，用于 MQTT / Home Assistant 通告名称；切换语言保留实体标识和主题。
- 保持原有界面风格；“Local connection”统一为按钮，点击后展开设备 IP 与密码输入。
- 云平台新用户名与 MQTT 别名限制为 3–32 个 ASCII 字母、数字、下划线、点或连字符。已有长账号保留登录，可添加短 MQTT 别名；邮箱登录独立处理。

#### M1 传感器、按键与屏幕

- 分别显示 Wi-Fi 模块与传感器 MCU 版本，无法读取时显示未知。**原厂 11.x 优先推荐开源传感器 MCU；17.1.2.3 / 17.x 暂不建议迁移。** Wi-Fi OTA 不会同时更新传感器 MCU。
- PM2.5 加入尖峰抑制与自适应平滑，持续升高时快速跟随，保留原始传感器帧查询。
- 甲醛、PM2.5 超阈值蜂鸣报警可分别开启，默认关闭；与色灯、闹钟和手动提示音分别控制。
- 配套新版开源传感器 MCU 后，单击开关屏幕；双击优先停止闹钟，并可整体切换两个区域的原始 / 用户读数。按住 3 秒至未满 10 秒松手重新配网，保留 MQTT 等设置；按满 10 秒恢复出厂，保留主控独立音乐。保存设置后两颗 MCU 一起重启，离线也可操作。
- 甲醛与 PM2.5 两个区域可同时配置独立来源、有效期和颜色：本机传感器、同一 MQTT 账户 / Broker 下的其他传感器、TC1 功率、大金读数、A1 主风机生效输出百分比，以及 API / 手动写入。A1 输出是 0–100%，不表示 RPM。
- PM2.5 区域显示三位整数；甲醛区域支持整数、千位自动缩放、两位小数、一位小数末位补零、固定除以 1000。可分别显示或隐藏原厂字样及单位，每个区域的九段色灯可独立设置，也可按原始物理值的阈值自动配色。固定玻璃单位仍为 µg/m³、mg/m³。
- 新增 `display_profile.get/set` 与 `display_value.set` API。直接写入可指定 `0–999` 数字、小数点、字样、单位和完整九段灯；不套用来源转换或阈值配色，PM 区域不允许小数点。两路按有效期独立恢复原读数，支持立即清除与配置修订校验；新配置接受带冒号或连续形式的 MAC，大小写均可。

#### 大金中枢版

- 新增独立 `hub` 变体，在大金传感器功能上提供本地账户、设备管理和中枢设置，可直接通过 WebUI 配置。
- 提供 MQTT TCP `1883` 和 WebSocket `9001/mqtt` Broker，局域网设备与 Home Assistant 可使用本地账户连接。中枢可同时作为上游 MQTT Client，按配置双向转发事件，并提供巴法云设备映射与转发。
- 提供可选的 **HomeKit HAP 桥接（实验功能，默认关闭）**：TC1 六路开关、A1 风机 / 灯，以及 M1 / 大金具备的有效传感器可接入 Apple 家庭。当前不包含 Matter。
- 支持从声明转换能力的新版 `full`，通过本地网页密码、匹配容量的签名 `hub` 镜像和明确确认切换为中枢，保留联网配置。普通 OTA 继续区分变体；不支持直接 `hub → full` OTA。

#### 配置、升级与开发

- 增加受网页密码保护的局域网完整配置备份 / 恢复，先校验机型、变体和配置版本。保留已支持旧配置的迁移路径；不支持的配置进入需确认的恢复模式，保留原存储。M1 传感器 MCU 音乐、HomeKit 配对资料分别保存，不包含在普通 Wi-Fi 配置备份中。
- TC1 / A1 / M1 的设备升级页可直接查看并计算跨版本差异；资料不可用时说明原因并要求额外确认。M1 新显示能力先探测再启用，保留旧 API / UART 的兼容路径。
- A1 / M1 的 EMW3080 release 内存分配保留底线调整为 8 KiB。
- 整理 CI、Issue / PR 模板和贡献规范，明确接口、配置迁移与固定跨仓库依赖；归档 v0.9.x，维护代码采用 GPL-3.0，第三方许可保留。
- 用户文档继续按 M1 / A1 / TC1 / 大金组织安装、升级、使用和恢复入口，保持原有 Pages 风格；接口、协议、配置兼容性与样例集中发布到[开发者文档](https://phicomm-io.github.io/iotcloud-community-protocols/)。

[按设备查看文档与下载](https://phicomm-io.github.io/) · [M1 主控升级说明](https://phicomm-io.github.io/guides/m1-mcu-update.html)

## v1.0.0-rc.2

**Beta 测试版本。** v1.0.0 的第三个候选版本，主要修复 M1 配置恢复和网页恢复入口，延续 rc.1 的功能与接口。

### M1 配置恢复

- 配置不兼容、需要确认清空时，仅重置网络不再误报成功或向主控发送成功确认。原始存储继续保留，需在网页明确确认完整清空后重新配网。
- 完整清空仍检查实际存储提交结果；提交失败保留恢复状态并允许重试，提交结果不确定时继续阻止写入。

### 网页恢复入口

- 修复完整网页“重启与恢复”页没有挂载内容、无法显示清空按钮的问题。
- 完整网页与精简配网页在恢复过程中重新读取配置状态，清空后等待重启并在重连后退出旧的迁移提示。同一页面即可重新配网，普通刷新保留尚未保存的输入。
- 清空请求提交后提示等待重启，防止重复提交；重启后仍需恢复时明确提示清空结果未确认，并允许重试。

### 已知限制

- 未知第三方配置布局仍需确认清空后重新配置。
- A1 的 Wi-Fi 触摸按键长按无响应仍需另行排查。

## v1.0.0-rc.1

v1.0.0 的第二个候选版本，延续已发布 v1.0.0-rc 的功能；本节列出通用数值来源、大金中枢与网页入口的增量。HomeKit 对本机传感器的支持沿用已发布 RC。

### 大金中枢管理列表

- 中枢自动出现在自己的设备列表，可直接查看本机传感器并进入设备设置。本机项不占用 12 个外部设备名额，也不能被当作外部设备删除或重复注册。

### 本地管理与版本转换

- 首次设置中枢及打开本地管理时，不再强制预先设置设备网页密码；已有网页密码时仍需正确鉴权。中枢本地账户的登录密码仍独立保留。
- 声明转换能力的新版 full，可在局域网网页选择匹配的 hub 签名包并明确确认切换，不再要求先设置网页密码；已有密码时仍需鉴权。机型、签名与实际 OTA 容量检查继续有效，转换保留联网配置；普通 OTA 继续隔离变体，不支持直接 hub → full OTA。

### HomeKit 状态显示

- 调整 HomeKit 开关或重置配对后，网页会在等待重启期间继续检查状态；服务恢复后显示当前状态，会话失效时提示重新登录。等待期间不重复提交开关或重置请求，也不显示过期配对码。

### 通用数值来源

- 设备以传感器数据 schema 2 发布任意字段 ID 及其名称、类型、单位、数值、有效标志和读数年龄（`name/type/unit/value/valid/age_ms`）。TC1 功率、A1 主风机生效输出、大金和 M1 的传感器读数均声明为 `number`；A1 输出为 0–100%，不是 RPM。无效数值使用 `null`，不以 0 代替。
- M1 显示配置 schema 4 按“设备 + 字段”选择来源，不再按设备型号适配。来源设备增加数值字段后，无需新增型号映射；M1 仅接受类型和单位匹配的 `number`。缺失、无效或 `unknown` 等非数值字段不再沿用旧读数；协议保留未来类型扩展。

读数沿用启动标识 `boot`、序号 `sequence` 和 `age_ms` 判断新鲜度，区分重启前后数据、重复消息及过期读数。

本版传感器数据采用 schema 2、M1 显示配置采用 schema 4，不兼容 v1.0.0-rc 的对应旧接口；自定义调用方需按 RC1 协议调整，并使用配套前端。

[查看自 0.9.27 以来的功能介绍、设备指南与下载](https://phicomm-io.github.io/)。候选版本与稳定版本分开展示；本节不替代已发布 v1.0.0-rc 的完整说明。

## v1.0.0-rc

v1.0.0 候选版本，包含设备固件、M1 传感器 MCU、WebUI 与云平台的配套更新。

### 通用与平台

- 设备网页、管理平台、配网页和服务反馈支持简体中文 / English。新增独立保存的设备语言，用于 MQTT / Home Assistant 通告名称；切换语言保留实体标识和主题。
- 保持原有界面风格；“Local connection”统一为按钮，点击后展开设备 IP 与密码输入。
- 云平台新用户名与 MQTT 别名限制为 3–32 个 ASCII 字母、数字、下划线、点或连字符。已有长账号保留登录，可添加短 MQTT 别名；邮箱登录独立处理。

### M1 传感器、按键与屏幕

- 分别显示 Wi-Fi 模块与传感器 MCU 版本，无法读取时显示未知。**原厂 11.x 优先推荐开源传感器 MCU；17.1.2.3 / 17.x 暂不建议迁移。** Wi-Fi OTA 不会同时更新传感器 MCU。
- PM2.5 加入尖峰抑制与自适应平滑，持续升高时快速跟随，保留原始传感器帧查询。
- 甲醛、PM2.5 超阈值蜂鸣报警可分别开启，默认关闭；与色灯、闹钟和手动提示音分别控制。
- 配套新版开源传感器 MCU 后，单击开关屏幕；双击优先停止闹钟，并可整体切换两个区域的原始 / 用户读数。按住 3 秒至未满 10 秒松手重新配网，保留 MQTT 等设置；按满 10 秒恢复出厂，保留主控独立音乐。保存设置后两颗 MCU 一起重启，离线也可操作。
- 甲醛与 PM2.5 两个区域可同时配置独立来源、有效期和颜色：本机传感器、同一 MQTT 账户 / Broker 下的其他传感器、TC1 功率、大金读数、A1 主风机生效输出百分比，以及 API / 手动写入。A1 输出是 0–100%，不表示 RPM。
- PM2.5 区域显示三位整数；甲醛区域支持整数、千位自动缩放、两位小数、一位小数末位补零、固定除以 1000。可分别显示或隐藏原厂字样及单位，每个区域的九段色灯可独立设置，也可按原始物理值的阈值自动配色。固定玻璃单位仍为 µg/m³、mg/m³。
- 新增 `display_profile.get/set` 与 `display_value.set` API。直接写入可指定 `0–999` 数字、小数点、字样、单位和完整九段灯；不套用来源转换或阈值配色，PM 区域不允许小数点。两路按有效期独立恢复原读数，支持立即清除与配置修订校验；新配置接受带冒号或连续形式的 MAC，大小写均可。

### 大金中枢版

- 新增独立 `hub` 变体，在大金传感器功能上提供本地账户、设备管理和中枢设置，可直接通过 WebUI 配置。
- 提供 MQTT TCP `1883` 和 WebSocket `9001/mqtt` Broker，局域网设备与 Home Assistant 可使用本地账户连接。中枢可同时作为上游 MQTT Client，按配置双向转发事件，并提供巴法云设备映射与转发。
- 提供可选的 **HomeKit HAP 桥接（实验功能，默认关闭）**：TC1 六路开关、A1 风机 / 灯，以及 M1 / 大金具备的有效传感器可接入 Apple 家庭。当前不包含 Matter。
- 支持从声明转换能力的新版 `full`，通过本地网页密码、匹配容量的签名 `hub` 镜像和明确确认切换为中枢，保留联网配置。普通 OTA 继续区分变体；不支持直接 `hub → full` OTA。

### 配置、升级与开发

- 增加受网页密码保护的局域网完整配置备份 / 恢复，先校验机型、变体和配置版本。保留已支持旧配置的迁移路径；不支持的配置进入需确认的恢复模式，保留原存储。M1 传感器 MCU 音乐、HomeKit 配对资料分别保存，不包含在普通 Wi-Fi 配置备份中。
- TC1 / A1 / M1 的设备升级页可直接查看并计算跨版本差异；资料不可用时说明原因并要求额外确认。M1 新显示能力先探测再启用，保留旧 API / UART 的兼容路径。
- A1 / M1 的 EMW3080 release 内存分配保留底线调整为 8 KiB。
- 整理 CI、Issue / PR 模板和贡献规范，明确接口、配置迁移与固定跨仓库依赖；归档 v0.9.x，维护代码采用 GPL-3.0，第三方许可保留。
- 用户文档继续按 M1 / A1 / TC1 / 大金组织安装、升级、使用和恢复入口，保持原有 Pages 风格；接口、协议、配置兼容性与样例集中发布到[开发者文档](https://phicomm-io.github.io/iotcloud-community-protocols/)。

[按设备查看文档与下载](https://phicomm-io.github.io/) · [M1 主控升级说明](https://phicomm-io.github.io/guides/m1-mcu-update.html)

## v0.9.27

- M1「设置 → 通用」新增甲醛和 PM2.5 两档阈值编辑与分别还原原厂阈值入口；沿用已有持久化接口，保留另一污染物的未保存输入，并处理共享版本冲突。还原值为甲醛 100/300、PM2.5 75/150（主控原始整数）。
- M1 首页和定时闹钟支持四种内置短音选择与试听；同时检查主控版本 ≥0.9.3、扩展能力和 PWM 支持，旧主控保留原蜂鸣声。指定时间、每周执行、到期与手动停止继续有效。
- M1 新增一首 RTTTL 自定义音乐：WebUI 可粘贴或导入文本、写入主控、读取回编辑框、播放和停止；保存后可选作闹钟曲目。最多 1024 ASCII 字节、256 音符、180 秒，存于 MCU 独立双槽数据区，重启和正常应用 OTA 后保留；需另行升级主控至 v0.9.3 并通过能力检测。音乐在部分音区偏小，本版不提供音量放大。
- 配套 MCU v0.9.3 独立发布为开发预览，增加非阻塞 RTTTL 播放、四种短音和每秒一轮的时间冒号闪烁；主控固件不包含在 Wi-Fi OTA 中，网络升级仅更换应用、保留原厂 Bootloader。
- DAIKIN 增加 CO₂ 模块诊断与手动校准：显示原始浓度、通信错误、超时和校准结果；兼容旧版 CM1106 保留状态字节，不再误判为预热。已知参考环境稳定至少两分钟后可填写 400～1500 ppm，需二次确认；超时标记结果未知，不自动重发，校准后用参考仪表检查读数。
- DAIKIN 应用本机原厂温湿度补偿：温度减 4.9 °C；湿度按原始温度计算混合比，经 q × 0.8915 + 0.2632 修正，再按补偿后的温度还原为 0～100% 相对湿度；WebUI 可自定义温度减去值（默认 4.9 °C）及湿度微调（默认 0 %RH），支持恢复默认、持久化保存和读回确认；湿度随温度设置联动，并非固定原厂湿度偏移。
- Wi-Fi OTA 不包含 M1 传感器主控升级。

## v0.9.26

- A1 新增原厂加权滤芯耗损模型、累计风量估算和按运行时间/加权模型切换；旧配置保留原模型与累计使用时间。两种计数持续累计，切换模型不清零，重置滤芯同时重置计数；风量为按风速映射的估算值，并非实测。
- M1 增加指定时间/每周闹钟、网页试听和停止入口；恢复原厂甲醛与 PM2.5 两档阈值写入及掉电保存，补齐负温度、传感器健康、主控版本和蜂鸣器控制。
- M1 支持检测主控能力与 CO₂ 模组后配置实体屏幕：不替换、完全替换或按秒交替，选择甲醛/PM 数字位置及 CO₂ 两档阈值。需配套开源 MCU v0.9.2；四位浓度按千位小数显示，隐藏被替换位置的原污染物标识和单位。
- 新增鉴权后的 M1 主控网络升级桥接及配套工具。MCU v0.9.2 恢复原厂采样/屏幕更新节奏、PM 接收与预热分支，提供阈值灯色/告警、0x70 扩展调试和 CO₂ 渲染；主控仍以开发预览版独立发布。
- DAIKIN 在“设置 → 通用设置 → 指示灯规则”中支持为 CO₂、TVOC、PM 各配置最多两组阈值和常亮、常灭、快闪、慢闪。PM 灯可选择 PM2.5 或 PM10 数据源；检测到甲醛模块后可配置甲醛规则。规则重启保留，未命中或读数过期时熄灯。
- DAIKIN Wi-Fi 灯统一指示系统状态：未配网三长三短、Wi-Fi 断开快闪、已配置 MQTT 未就绪慢闪、就绪常亮；独立于空气质量指示灯开关。
- DAIKIN 恢复热点统一为 `BRY88AX151K-AP-<MAC末六位大写>`，IP 与网关均为 `192.168.0.1`。首次启动、按键恢复和断网重开使用同一配置；保留已保存的 Wi-Fi 与 MQTT 信息。
- 大金新发布文件使用 `daikin_BRY88AX151K` 前缀，日常升级包为 `daikin_BRY88AX151K.ota.bin.signed`；历史归档保留原文件名。同步更新构建、签名、下载目录和中英文安装说明，并区分原厂免拆迁移附带的旧过渡镜像热点。
- IotCloud 前端记住已添加到桌面的确认状态，修复 Safari 重复提示；从桌面以独立窗口打开时限制页面和设备子页面缩放。网站所有演示增加返回首页入口，更新大金设置演示及项目介绍，明确为已淘汰或云服务停止的 IoT 设备提供开源固件。

## v0.9.24

- 新增 DAIKIN BRY88AX151K（ESP32）通用固件，共用本地网页、MQTT 与传感器会话协议；自动识别 PM2005 / PM2105 和可选甲醛模块，无甲醛模块时隐藏对应读数。DAIKIN 仅提供完整版。
- DAIKIN 空气质量页面采用单行传感器卡片、舒适度条和独立 PM10 卡片；显示 PM2.5、PM10、温湿度、CO₂、TVOC 与已连接设备。TVOC 提供 300 ppb 通风参考，指标胶囊固定大小并适配长文案。
- A1 自动化根据提供方实际可用的数据展示选项，不再依赖对方的设备型号；支持 DAIKIN 提供的数据，缺失或过期的数据不参与控制。原有绑定和联动配置保持兼容。
- A1、M1、TC1 在线下载改用内核 TLS，处理短读、短写和非阻塞等待，并限制握手、取消和总下载时间；失败和重试释放会话与 socket。HTTPS 仍不校验证书，OTA 固件签名继续强制验证。
- 修复 TC1 本地按键在低内存下因 JSON 状态查询失败而丢弃动作的问题；本地控制直接执行。另修复未配置 MQTT 主机时端口为 0 的默认配置不能通过配置接口恢复的问题。
- 官网 Release Log 增加中英文审核历史和跨版本升级差异，按型号、固件类型及实际发布链汇总；资料不足、翻译缺失或归档不一致时明确提示。旧 OTA 元数据、原始单版本说明、下载地址及固件文件保持兼容。
- 完整版设备的固件设置新增「查看升级差异」入口，将真实版本和固件类型带到官网；说明由浏览器计算，设备不保存发布历史，也不增加说明下载任务。官网可选读取一次内网设备信息，失败时仍可手动选择，密码不保存。

## v0.9.23

- A1 新增可选新风版，使用用户串口 TX 输出 PWM、RX 接收风扇转速反馈；需按新风接线指南连接兼容风扇。普通版保留原有用途，原风机驱动板映射不变。A1 PWM 统一为 25 kHz。
- 新风支持独立开关、手动和自动调速、PWM 极性及输出上下限映射，转速以 RPM 显示，每转脉冲数可设置，默认 2。
- 可选择独立调速、按原风机比例限制新风，或由新风提高原风机最低转速；整机关机仍关闭两路。已有联动设置保持不变。
- 原风机与新风自动设置合并到同一页，PM2.5、甲醛和 CO₂ 使用多选框；改善调速切换及受限时的自动控制，支持网页、MQTT 和 Home Assistant 新风实体。
- 减少新风策略配置的临时内存分配和网页资源占用。内存保护仍保留 16 KiB；高负载时可能返回 busy。
- 新风风机在冷上电及引导阶段的关机电平无法保证。
- 新风完整版空间余量很小；另提供不含内置网页资源的新风精简版。0.9.x 为 beta 版本，升级前请备份重要配置。

## v0.9.21

- 修复 M1 从原厂固件首次迁移时可能在启动阶段反复重启的问题，为原厂配置初始化提供足够的启动栈空间。
- M1 原厂免拆迁移必须从 0.9.21 或更新版本开始；首次上传使用 M1 完整版原生 OTA 镜像，不能使用全量 Flash 镜像或社区签名封装。已运行社区固件的设备继续使用签名 OTA 包。
- 首次迁移后可能需要连接 M1-AP 热点重新配置 Wi-Fi；按免拆指南核对社区版本和设备状态。
- 0.9.x 为 beta 版本，升级前请保留重要配置备份。

## v0.9.20

- 修复 A1 使用自定义亮度、关闭“亮度随风速变化”时，净化器关机后业务灯效仍保持点亮的问题；保留自动模式零转速等待与关机状态的区别。
- A1 新增彩色呼吸灯效：整圈灯光随呼吸明暗逐渐变换颜色，支持自定义亮度和动画速度，原有单色呼吸灯保持可选。
- 修复 TC1 通过 MQTT／IotCloud 关闭插座后，Home Assistant 状态仍恢复为打开的问题；控制保存成功后刷新六路开关、总开关等状态，设备或插座重命名后重新发布发现配置。
- IotCloud 修复 M1 卡片在四位气压读数下的溢出换行问题。公共 MQTT 服务补齐 Home Assistant 启动通知的发布权限，并同步更新已有账号，支持重新加载集成后触发设备重新发现。
- 0.9.x 为 beta 版本，升级前请保留重要配置备份。

## v0.9.19

- 简化 A1 读取 M1 的配置：在 A1 填写 M1 的 MAC，可选填写内网 IP，无需再到 M1 配对或维护 A1 白名单；M1 页面改为显示当前会话。
- 保留 A1 通过 MQTT 向 M1 下发临时会话令牌，授权后通过局域网读取传感器。移除传感器联动的联合主题和 MQTT 数据回退，减少订阅、通信和内存占用；A1 群组控制保持可用。
- A1 不再主动转发每台 M1 的完整数据，只随自身状态上报自动控制需要的汇总值；页面同步精简，升级后清理旧的代理 Home Assistant 实体。需要每台 M1 的完整读数或 Home Assistant 实体时，请直接使用 M1。
- M1 新增 BMP388／BMP390 气压数值的 MQTT 上报和 Home Assistant 实体，气压以 hPa 显示，传感器失联或数据过期时独立标记不可用。
- A1 与 M1 必须配套升级至本版本，建议先升级 M1，再升级 A1；新会话建立和 M1 重启后的重新授权需要 MQTT。已有有效会话可在 MQTT 暂时断开时继续通过局域网读取，局域网读取失败时按离线联动策略处理。
- 0.9.x 为 beta 版本，升级前请保留重要配置备份。

## v0.9.18

- 修复 A1 运行一段时间后电源键短按、双击偶发无响应的问题；短按灯环提示与双击自动／手动模式切换恢复正常。
- 统一 A1 本地按键、HTTP、MQTT 与自动化控制路径，减少按键处理中的内存分配和阻塞，保留童锁、自定义按键、风速及灯环行为。
- TC1、A1 增加可选的设备直连巴法云接入，原 MQTT 与巴法云可分别开关、同时使用；保留现有连接与配置，M1 继续使用原接入方式。
- 继续减少状态查询和内置网页的内存、空间开销，并在构建时检查 A1 升级包是否符合实际 OTA 暂存区容量。
- 0.9.x 为 beta 版本，升级前请保留重要配置备份。

## v0.9.17

- 修复 TC1 首次配置或恢复出厂设置后，已保存 MQTT 服务器却无法连接 IotCloud、Home Assistant 或自建 MQTT 服务的问题。
- 适用于完整版与精简版；已有 Wi-Fi、MQTT、定时和插座设置保持不变。

## v0.9.16

- 优化 A1、M1、TC1 网页状态刷新：首次打开读取完整状态，日常刷新按需读取实时数据，网络与诊断信息按页面加载或降低刷新频率，减少设备负担与传输量。
- 统一 A1、M1、TC1 的 HTTP 服务后端，共用连接管理、请求解析和异常处理逻辑，减少重复代码与机型间的行为差异。
- HTTP 与 MQTT 复用设备现有的权威状态结构体，通过统一的状态快照接口和 JSON 编码器生成数据，减少重复采集与编码逻辑。采集仅短时间持锁，编码和网络发送不持有状态锁，减少各环节之间的相互牵制。
- 统一 MQTT 的连接、重连、命令队列与发送调度，改善网页与 MQTT 同时访问时的响应和资源管理，优先处理命令确认；高负载时允许返回繁忙，负载下降后恢复服务。
- 修复 TC1 异常 HTTP 连接处理与资源回收问题，减少功率、电量读取及数字转换的内存开销，降低长时间运行时卡死、内存持续占用或异常重启的风险。
- 优化 MQTT 命令去重与回执的内存占用，保留重复执行保护和冲突检查；修复 M1 改名后命令已执行、调用方却未收到确认的问题。
- M1 新增外接 BMP388／BMP390 气压传感器支持，可自动识别型号并在重新接入后恢复识别；在现有概览与设备摘要显示气压（hPa），失联或读数过期后自动隐藏，型号随探测结果更新。
- 修正绑定页面的 4 台设备上限，满额后禁止继续添加，并改善手机窄屏布局。

- 三款设备完成至少 4 小时只读 HTTP/MQTT 混合压力与恢复检查，未观察到非预期整机重启、死锁或持续内存增长；过载时可能返回 busy 或超时，降载后恢复。测试结论限于已测设备与负载，不保证所有情况均安全。
- 0.9.x 为 beta 版本，后续可能调整或移除功能、变更接口；请保留重要配置备份。

## v0.9.15

- 修复 TC1 打开网页、查看实时功率或电量时可能卡死、重启的问题。
- 同步改善 A1、M1 的读数和通信稳定性，保留已有 Wi-Fi、MQTT、定时、按键与设备设置。

## v0.9.14

- 优化设备内存占用，减少联动和 MQTT 通信的内存开销。A1 应用静态 RAM 减少约 10.8 KiB，TC1 减少约 1.0 KiB。
- A1、M1 的设备联动上限统一为 4 台。升级后，已有超过 4 台的联动配置仅启用前 4 台。
- 优化网页请求排队和 MQTT 命令回包，降低同时操作时的资源占用；设备繁忙或内存不足时可返回 busy，提示稍后重试。
- 增加内存余量和命令回包队列的诊断信息，方便排查设备繁忙问题。保留已有 Wi-Fi、MQTT、定时、按键和自动控制设置。
- 压缩 A1、M1、TC1 的内置网页，保留原有功能、中英文和操作方式，减少网页占用的固件空间。
- 提供完整版和精简版固件。完整版自带完整操作页面，可直接打开设备 IP 管理；文件名带 `no-frontend-resources` 的精简版保留离线配网、首次 MQTT 配置和网页密码设置，日常控制与完整设置通过本地设备管理页面或 IotCloud 使用。在线升级会保持当前固件类型。
- 完整版和精简版都支持内网管理：在本地设备管理页面填写设备内网 IP 和网页管理密码，即可直接操作，无需账号、后端或 MQTT 服务。浏览器需要允许访问本地网络。
- IotCloud 支持为设备配置内网地址，优先通过局域网连接；直连不可用时继续使用 MQTT，也可选择始终使用 MQTT。

## v0.9.13

- A1 呼吸灯和彩虹跑马灯支持 1–10 档变化速度，默认 5 档延续原有速度；网页预览同步变化，保存后重启保留。
- 定时任务新增“倒计时关闭”，可设置 1 分钟至 24 小时，显示剩余时间并支持取消、删除及重新计时，适用于手动和自动模式。
- 倒计时独立于网络校时，关闭网页后仍继续；编辑或重新启用会从完整时长重新计时，设备重启会取消活动倒计时。
- 本地网页与集中管理平台共用的 A1 页面提供上述设置；同步中英文说明，保留已有 CO₂ 联动及其他配置。

## v0.9.12

- A1 联动支持读取已绑定 M1 的 CO₂，可单独或与 PM2.5、甲醛组合用于固定、线性及 PID 自动调速；组合指标按最高需求调速，启停回差沿用任一启动、全部达标后待机的规则。
- CO₂ 独立判断有效期；未接 SCD40 的 M1 不参与 CO₂ 均值，所选 CO₂ 全部失效时使用离线风速，原有传感器过期不阻断仍有效的 CO₂。
- A1 为 CO₂ 发布 Home Assistant 标准二氧化碳实体（ppm），可通过 HA HomeKit Bridge 选入 Apple 家庭；已有固定导出白名单的用户需将新增 CO₂ 实体加入。
- SCD40 仅展示和转发 CO₂，不展示、不向 HA 转发 SCD40 自身温湿度；温湿度继续使用 M1 原有传感器。升级后自动清理此前发布的 SCD40 温湿度实体。
- 本地网页与 IotCloud 共用的 A1 页面支持 CO₂ 均值、组合指标及 ppm 阈值设置；保留 Wi-Fi、MQTT、绑定、定时、灯效、滤芯累计使用时间及其他已有配置。
- 包含 main 已有的 A1/M1 首次配网内存及网页响应修复，补齐网站图标、缓存重新验证和有界非阻塞 HTTP 响应，保留 dad0514 的首次刷入配置初始化修复。

## v0.9.11

- M1 支持外接 SCD40 二氧化碳传感器，通过 I²C 读取 CO₂ 浓度；使用 GPIO8 接 SDA、GPIO7 接 SCL，信号上拉至 3.3 V。接线说明见 M1 使用指南。
- 本地网页自动显示已检测到的 CO₂，将五项空气指标放入原有区域，统一标题与质量胶囊排布，并显示 CO₂ 舒适度范围。当前页面保留灰色过期读数，重新打开时隐藏过期 CO₂ 卡片。
- IotCloud 设备摘要同步显示新鲜 CO₂ 数据；Home Assistant 自动发现 CO₂ 实体，单位 ppm，读数过期后标为不可用，新读数到达后恢复。
- 保留 A1 从其他固件首次刷入时的配置初始化修复（dad0514），以及现有自动调速、电源键和配置迁移功能。
- 保留现有 Wi-Fi、MQTT、绑定与定时配置；未外接 SCD40 的 M1 保持原有四项显示。

## v0.9.10

- A1 默认电源键：关机时单击开机，开机时单击查看模式与当前实际风量，长按 1–4 秒后松手关机；双击继续切换自动／手动，保留电源状态。
- 查看状态先以青色双脉冲／暖橙色单脉冲提示自动／手动，再用同色风速条显示实际风量；开机状态不再叠加绿色按键灯效，仅关机后按键开机保留绿色提示；自动待机显示零风量，提示后恢复原灯效，遵守童锁和夜间亮度限制。
- 升级原默认电源键映射，保留已有自定义按键和其他设置；本地网页与管理平台可重新分配“开机／查看当前模式与风量”。
- 修复自动调速设置首次保存后未更新配置版本号，导致同一页面第二次保存失败的问题；同步中英文使用说明及 Wiki。

## v0.9.9

- A1 在 Home Assistant 中新增独立的中文“运行模式”选择器，自动／手动切换与电源独立，继续同步风扇预设模式和 HomeKit Bridge。
- 集中管理平台的自动调速卡片提供明确设置按钮，标题也可进入；读取期间立即显示提示，失败可重试，关机时仍能配置自动调速。
- 补充模式入口与 HomeKit Bridge 控制项刷新说明；保留 Wi-Fi、MQTT、绑定、风速、自动规则、滤芯、按键与定时设置。

## v0.9.8

- A1 自动与手动模式独立于电源，自动模式按空气质量调速，支持风速上下限、离线风速及独立夜间范围；手动关机后不会被空气质量联动打开。
- 新增可选启停回差：达到启动阈值后运行，降到目标值后待机，区间内保持原状态；支持 PM2.5、甲醛和组合指标，条件持续时间及最短运行／待机时间共同抑制频繁启停。运行期间按固定、线性或 PID 算法调速。
- 本地网页和集中管理平台均可切换模式、调整自动上限、设置目标与启动阈值；平台列表显示自动／手动及运行／待机／关机状态。
- 电源键默认双击切换自动／手动，模式设置以青色双脉冲／暖橙色单脉冲确认；Home Assistant 模式与 HomeKit Bridge 同步，保留电源状态与手动风速记忆。
- 保留 Wi-Fi、MQTT、绑定、滤芯、按键与定时配置；启停回差默认关闭，升级后可按需启用。

## v0.9.7

- A1 新增滤芯寿命预估：按风机运行时间累计，可调整额定寿命，并在更换滤芯后重置；设备页面、MQTT 和 Home Assistant 同步显示。
- A1 电源键、Wi-Fi 键和双键组合支持自定义连击及长按动作，包括灯效、风机、灯环、童锁、滤芯重置和重启；组合键避免误触单键及网络恢复。
- 改进 Home Assistant 中 A1 的中文名称、净化器图标和型号，绑定控制与滤芯实体显示在同一设备下；滤芯命令仍只作用于对应的物理 A1。
- 三型号统一使用 MiCO 3.6.4；修复 TC1 旧配置中未分配按键的迁移，恢复通用设置导航并改善触屏交互。
- 保留现有 Wi-Fi、MQTT、绑定、定时和按键配置；滤芯数据与新增组合键映射兼容迁移。

## v0.9.6

- 新增设备直接从 GitHub Pages HTTPS 检查版本、读取发布说明和下载签名 OTA；保留境内、境外 HTTP 镜像，网页提供三个来源按钮。
- 下载支持终止，DNS、连接和网络收发有超时限制。更新失败或取消后恢复日常服务；提交启动镜像后不能终止，重新下载从头开始。
- 更新期间释放 A1/M1 联动线程及动态资源，MQTT/HTTP 保留升级状态与取消响应；日志字典节省 3584 B RAM，TC1 HTTP 栈缩减约 12 KiB。
- 修复 TC1 签名 OTA 的启动槽校验，保留固件签名、型号及 Flash 读回校验。HTTPS 不校验证书，固件验签保持强制。
- 汇总 v0.9.5 后主分支改进：A1 面板、风速环与触摸反馈修正，A1/M1 稳定性与关键线程看门狗，独立前端版本锁定、IotCloud 授权连接和中英文指南。
- 升级期间减少并发访问；高并发可能导致下载中断。

## v0.9.5

- 统一三个固件的 WebUI 设计与中英文交互，完善状态、平均读数、定时任务和按键映射。
- 更新 TMCP 通信、绑定与 A1/M1 联动；管理平台复用设备界面，兼容 Legacy 设备名称和计量读数。
- 改进 MQTT 报文处理、回执与连接状态指示，补充主机场景和浏览器回归验证。
- 增加按构建宏配置的国内外 OTA 来源、异步版本检查及签名固件下载入口。
- 建立 Cloudflare R2/Worker 发布源与境内 HTTP 缓存镜像；保留手动文件和 URL 升级。
- 发布说明由 Wiki 维护并在打 tag 前冻结，发布流程校验快照、固件校验和及镜像下载。
- 新增项目介绍、三个固件及管理平台交互演示、最新版下载和历史版本归档。

## v0.9.4

三型号签名 OTA 固件 v0.9.4，基于 main 提交 d50e937；与 v0.9.3 使用相同实现，本次更新版本号并由 CI 重新构建、签名。

- `.ota.bin.signed`：用于 MQTT/URL 和默认 Web 上传，强制验证 P-256/SHA-256 签名。
- `.ota.bin.raw`：用于旧固件首次过渡；新 Web 勾选“允许未签名的固件”即可上传，无二次弹窗。
- `.all.bin`：原生完整烧录镜像。

只有签名、Flash 读回摘要及兼容性检查通过后才启用新镜像。生产私钥位于仓库外，并通过受 v* tag 限制的 GitHub environment 使用。

本版允许重装和降级，直链需直接 HTTP 200 + Content-Length。

## v0.9.3

首个签名 OTA 版本，覆盖 TC1、M1、A1。

- `.ota.bin.signed`：P-256/SHA-256 签名包，用于新固件 Web 默认上传及 MQTT/URL 安装。
- `.ota.bin.raw`：原生 OTA。旧固件首次过渡请通过可信本地 Web 上传；新固件勾选“允许未签名的固件”后即可上传，无二次弹窗。
- `.all.bin`：完整原生烧录镜像，不能把签名外壳交给 bootloader。

CI 私钥位于仓库外，并只在受 tag 限制的 GitHub 签名环境中使用；仓库只含公钥。设备擦除前验证头部签名，Flash 读回 SHA-256 和兼容性检查通过后才启用镜像。

本版本允许重装和降级，URL 下载使用直接 HTTP 200 + Content-Length。

实现：[PR #26](https://github.com/phicomm-io/iotcloud-community-firmware/pull/26)。

## v0.9.2

### M1 网页与 MQTT 改进

### 本次改动

- WebUI 首页展示实时空气信息及屏幕亮度，二级菜单管理 Wi-Fi、MQTT、设备、绑定联动、升级和诊断；切换页面保留未保存的输入。
- 修正 Wi-Fi 与错误图标的通道映射和熄灭输出：正常连接时 Wi-Fi 常亮、错误标志灭；Wi-Fi 故障时两者同步闪烁；已配置 MQTT 连接异常时 Wi-Fi 常亮、仅错误标志两长两短，未配置 MQTT 不报 MQTT 故障。
- 修复 MQTT 空闲超时误断线及 TCP 分包超过短 yield 期限引发的断线，增加错误计数与最近错误诊断。

### 已知范围

- 实体长按重置、恢复出厂和重置网络尚未实现。
- M1 原屏幕甲醛/PM2.5 彩色指示灯的阈值和手动颜色控制尚无已验证协议，当前不支持。

### 下载

M1 网页升级请选择 **phicomm_m1.ota.bin**，不要上传 `.all.bin`；按 `SHA256SUMS` 核对下载文件。升级保留 Wi-Fi、MQTT 与亮度配置。

## v0.9.1

## What's Changed
* treewide: archive TC1 SDK and unify firmware build entry points by @FUjr in https://github.com/FUjr/phicomm-community-firmware/pull/1
* feat: account-scoped MQTT and Git tag firmware versions by @FUjr in https://github.com/FUjr/phicomm-community-firmware/pull/2

## New Contributors
* @FUjr made their first contribution in https://github.com/FUjr/phicomm-community-firmware/pull/1

**Full Changelog**: https://github.com/FUjr/phicomm-community-firmware/compare/0.0.0...v0.9.1

## v0.9.0

**Full Changelog**: https://github.com/FUjr/phicomm-community-firmware/commits/v0.9.0
