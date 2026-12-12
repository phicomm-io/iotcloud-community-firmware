# OpenIoT 固件

[English](README.en.md)

OpenIoT 是由社区维护的开放 IoT 固件，支持 TC1 智能排插、M1 空气检测仪、A1 空气净化器、DAIKIN 大金空气检测仪和 ORVIBO S30M-V1B 计量插座。配网后直接访问设备网页，也可接入 MQTT、Home Assistant 或 IoTCloud；局域网使用无需平台账号。

**[设备与功能](https://phicomm-io.github.io/#devices) · [安装升级与现有下载](https://phicomm-io.github.io/#install) · [常见问题](https://phicomm-io.github.io/#faq) · [参与开发](https://phicomm-io.github.io/#develop)**

## 设备与功能

| 设备 | 日常功能 | 安装与使用 |
| --- | --- | --- |
| TC1 智能排插（A1 硬件版本） | 六路插口、功率与电量、定时、童锁、按键操作 | [安装](https://phicomm-io.github.io/guides/tc1-no-disassembly.html) · [操作](https://phicomm-io.github.io/guides/tc1-guide.html) |
| M1 空气检测仪 | PM2.5、甲醛、温湿度、屏幕亮度与 A1 联动；配套开源主控可扩展颗粒物详情、CO₂ 显示和音乐 | [安装](https://phicomm-io.github.io/guides/m1-no-disassembly.html) · [操作](https://phicomm-io.github.io/guides/m1-guide.html) |
| A1 空气净化器 | 风机、自动模式、滤芯、灯环、夜间模式与多检测仪联动；另有新风版 | [安装](https://phicomm-io.github.io/guides/a1-no-disassembly.html) · [操作](https://phicomm-io.github.io/guides/a1-guide.html) |
| DAIKIN 大金空气检测仪 | PM2.5、PM10、CO₂、温湿度、TVOC 与可选甲醛，支持 A1 联动 | [安装与操作](https://phicomm-io.github.io/guides/daikin-guide.html) |
| ORVIBO S30M-V1B 计量插座 | 单路开关、电压 / 电流 / 功率 / 电量、功率规则和来电策略 | [安装](docs/public/s30-flash.md) · [操作](docs/public/s30-guide.md) |

TC1 的 A1 硬件版本与 A1 空气净化器是不同产品，固件不能混用。TC1 A2 暂不支持。M1 / A1 适用于原装 EMW3080B / MK3080B 模组；大金已验证 G2 BRY88AB151K 的 ESP32 / 4 MB Flash 版本，G1 适配尚未确认；G3 使用独立镜像。

**M1 的 Wi-Fi 模块与传感器主控分别升级。** [GPL-3.0 开源主控](https://github.com/phicomm-io/phicomm_m1_mcu_atsamd20)推荐用于原厂 **11.x**；原厂 **17.1.2.3 / 17.x** 差异较大，尚待分析，暂不建议迁移。按实际读到的主控版本判断，未知版本不作推测。普通 Wi-Fi OTA 不更新主控，基本空气读数无需另刷主控。详见[主控兼容说明](https://phicomm-io.github.io/guides/m1-mcu-firmware.html)。

新增设备 **ORVIBO S30M-V1B**（BL2028N 模块）：使用 OpenBeken / BK7231N、HLW8032 计量及二进制 MQTT/HTTP/UDP 协议，单独构建；已验证原电源下的真实负载计量，默认系数尚未经过标准仪表校准。[拆机串口刷机](docs/public/s30-flash.md) · [功能与操作](docs/public/s30-guide.md) · [构建与协议](BL2028N/README.md)。

## 安装与更新


1. 阅读[刷机前准备](https://phicomm-io.github.io/guides/flash-prep.html)，确认硬件、备份、供电和恢复方式。
2. 从[现有下载](https://phicomm-io.github.io/#releases)选择机型与变体，核对 `SHA256SUMS`，按对应教程安装。
3. 按[快速开始](https://phicomm-io.github.io/guides/quick-start.html)配网，访问设备 IP；按需接入 [MQTT / Home Assistant](https://phicomm-io.github.io/guides/mqtt-link.html) 或 [IoTCloud](https://phicomm-io.github.io/guides/iotcloud-connect.html)。

已安装 OpenIoT 固件的日常网页更新使用匹配产品的 `.ota.bin.signed`；原生应用 `.ota.bin.raw` 仅用于教程明确支持的迁移或救援入口。`.all.bin` 是有线安装的完整镜像，不能用于网页 OTA。更新和恢复见[固件更新](https://phicomm-io.github.io/guides/firmware-update.html)。S30M-V1B 使用本设备的 `.rbl` URL 升级，当前不支持本地文件上传或签名验证；首次安装见[免拆与串口教程](docs/public/s30-flash.md)。

大金原厂 OTA 布局的应用槽为 **`0x180000`（1.5 MiB）**，普通版首次迁移按[原厂 OTA 教程](https://phicomm-io.github.io/guides/daikin-stock-ota.html)执行。v1.0.0 的 `full → hub` 签名切换见[中枢指南](https://phicomm-io.github.io/guides/daikin-guide.html#普通版切换为中枢)，需支持该入口的新固件和符合设备容量的镜像。

## v1.0.0 功能与升级条件

本文介绍 v1.0.0 功能，实际已发布版本以[下载页](https://phicomm-io.github.io/#releases)为准。日常使用选择与设备匹配的最新稳定版；RC 仅用于 Beta 测试。联网固件、M1 传感器主控、前端和平台分别发布，配套版本以说明为准。

| 方向 | 功能 |
| --- | --- |
| 使用与升级 | 中英文界面、设备语言、配置备份恢复、迁移失败保护与升级差异 |
| M1 | 甲醛 / PM2.5 两位置分别选本机传感器、TC1 功率、A1 主风机生效输出（0–100%）、大金 CO₂ 等数据或 API；双击整体切换原始 / 用户读数，各自过期回退，颜色按阈值或固定值；PM2.5 稳定处理，甲醛 / PM2.5 超阈值蜂鸣独立开关、默认关闭，色灯阈值、闹钟与手动鸣叫独立 |
| A1 恢复 | Wi-Fi 键支持短触组合：短按两次、第三次按住 1–2 秒后松手重置网络；短按三次、第四次按住 1–2 秒后松手恢复出厂。保留原 5 秒 / 10 秒长按，新增手势尚待实机验收 |
| DAIKIN `hub` | 独立中枢变体：mDNS 发现、配对 UDP 设备控制、上游 MQTT 与巴法云转发；使用设备网页密码和会话，支持 TC1 / S30 名称与计量、A1 新风和 G3 传感器；普通版继续用于传感器 |
| 配套接口与恢复 | HTTP / MQTT 使用 MessagePack，传感器描述与实时值分开发送；M1 使用 profile4 显示配置，提供配置备份与恢复入口 |

Apple 家庭采用 `hub` 的实验性 HomeKit HAP 桥接，支持插座、空气净化器及有效传感器，名称更新保留配对。Apple 家庭不显示桥接的功率 / 电量读数，详见[中枢指南](docs/public/daikin-guide.md#中枢版本)；当前不包含 Matter。

## 构建与参与

接口、协议、配置兼容性和测试向量集中维护在[中英文开发文档](https://phicomm-io.github.io/iotcloud-community-protocols/)。先阅读[贡献指南](CONTRIBUTING.md)，使用 `feature/* → dev → main` 工作流。

| 项目 | 内容 |
| --- | --- |
| [iotcloud-community-firmware](https://github.com/phicomm-io/iotcloud-community-firmware) | 固件、构建与用户指南 |
| [iotcloud-community-frontend](https://github.com/phicomm-io/iotcloud-community-frontend) | 设备 WebUI、IoTCloud 与在线演示 |
| [iotcloud-community-mqtt](https://github.com/phicomm-io/iotcloud-community-mqtt) | 平台服务、MQTT 与部署 |
| [iotcloud-community-protocols](https://github.com/phicomm-io/iotcloud-community-protocols) | 跨仓库开发约定 |
| [phicomm_m1_mcu_atsamd20](https://github.com/phicomm-io/phicomm_m1_mcu_atsamd20) | M1 传感器主控 |

新增设备和后续开发遵循 [统一设备开发规范](AGENTS.md)，包括项目与协议标识、统一前端、版本规则、配网及重置手势。

按[构建依赖](docs/public/build-deps.md)准备 Linux 工具链与 SDK，然后执行：


```sh
python3 -m pip install -r requirements-build.txt
./build.sh                  # TC1、M1、A1
./DAIKIN/build.sh           # DAIKIN 普通版，需要 PlatformIO
```

单机型构建与产物说明见 [TC1](TC1/README.md)、[M1](M1/README.md)、[A1](A1/README.md)、[DAIKIN](DAIKIN/README.md)。前端由 `frontend.lock.json` 的完整提交和 SHA-256 固定，协议由 `protocols.lock.json` 固定；不要手改生成的网页或演示。

用户文档源在 `docs/public/`，站点布局源在 `site/`。文档检查运行 `python3 -m unittest discover -s tests -p test_site_docs.py`；固件改动按贡献指南运行对应测试与构建。

## 许可

本项目维护的代码采用 [GPL-3.0](LICENSE)。SDK 与第三方组件按各自原声明适用，保留原版权与许可，详见[第三方索引](THIRD_PARTY_NOTICES.md)。

接口与可运行示例：[v1.0.0 / 0.9.27 接入指南](docs/public/device-api.md)。
