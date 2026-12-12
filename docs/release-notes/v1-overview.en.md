This page describes **cumulative v1.0.0 features since v0.9.27**; check Downloads for available releases. Wi-Fi firmware, the M1 sensor controller, frontend and cloud platform are released separately. Updating one does not update the others. RC builds are for beta testing.

[Releases and update notes](release-log.html) · [Choose an update image](firmware-update.html)

#### Changelog from v0.9.27

- **M1**. Edit or reset the two formaldehyde and PM2.5 thresholds in the WebUI. The separate v0.9.3 sensor controller added four alarm sounds and a custom RTTTL melody that can be imported, previewed or used for alarms.
- **Daikin G1/G2 platform**. Adds CO₂ diagnostics and reference calibration, CM1106 compatibility fixes and factory-style temperature and humidity compensation. The default temperature offset subtracts 4.9 °C. Relative humidity uses the compensated temperature. Both adjustments are available in the WebUI.

##### Original notes by version

[v0.9.27](https://phicomm-io.github.io/releases/v0.9.27/notes.md) · [v1.0.0-rc](https://phicomm-io.github.io/releases/v1.0.0-rc/notes.md) · [v1.0.0-rc.1](https://phicomm-io.github.io/releases/v1.0.0-rc.1/notes.md) · [v1.0.0-rc.2](https://phicomm-io.github.io/releases/v1.0.0-rc.2/notes.md) · [v1.0.0-rc.3](https://phicomm-io.github.io/releases/v1.0.0-rc.3/notes.md) · [v1.0.0-rc.4](https://phicomm-io.github.io/releases/v1.0.0-rc.4/notes.md) · [v1.0.0-rc.5](https://phicomm-io.github.io/releases/v1.0.0-rc.5/notes.md) · [v1.0.0-rc.6](https://phicomm-io.github.io/releases/v1.0.0-rc.6/notes.md) · [v1.0.0-rc.7](https://phicomm-io.github.io/releases/v1.0.0-rc.7/notes.md) · [v1.0.0-rc.9](https://phicomm-io.github.io/releases/v1.0.0-rc.9/notes.md)

#### v1.0.0: communication, web interface and S30-V1B

- **Binary business interfaces.** HTTP, device MQTT and UDP default to MessagePack. Legacy JSON business paths are removed; compact JSON remains for Home Assistant. Use the matching frontend and a cloud platform supporting device discovery. Existing JSON scripts require changes.
- **Separate business state and diagnostics.** Coalesce changes before encoding, reuse unchanged snapshots, and fetch shared numeric diagnostic fields on demand with `diagnostics.get`. MQTT and HA track delivery independently; command receipts are separate.
- **Fewer duplicate web requests.** Serialize and coalesce HTTP reads, prioritize writes and bound confirmation reads. Cancel stale reads and isolate old responses. Automation settings retain previous content and unsaved edits. A1 renders animation locally; ordinary A1/M1 state reads run about every five seconds, with faster confirmation after controls.
- **Authentication and LAN automation.** Unset device passwords permit direct access without consuming login sessions. Configured passwords use tokens with admin Basic retained. mDNS discovery and password-paired UDP coexist with existing MQTT sensor-session grants. All three MXCHIP products allow at most two waiting requests and return bounded overload responses.
- **Migration and builds.** Recognized 0.9.x layouts can migrate; unknown layouts enter protected recovery. Frontend resources follow device capabilities. MXCHIP uses the GCC14 compiler with GCC5 runtime libraries; S30 uses GCC5.
- **S30-V1B outlet.** ORVIBO S30-V1B uses BL2028N/BK7231N/HLW8032 and provides outlet control, voltage, current, power, energy and persistent multiplier settings. Native RBL and bootloader-preserving STOCK_UA files use the stock layout by default. Supports network installation from stock `2M.1220` and community URL OTA; configure Wi-Fi again after first installation.

[S30-V1B network and serial installation](s30-flash.html) · [Operation, LEDs and recovery](s30-guide.html)

#### All devices and the platform

- **Chinese and English interfaces and device language.** Device controls, setup pages, platform screens, service responses and email support Simplified Chinese / English while retaining the existing design. A separately saved device language controls MQTT / Home Assistant names. Browser language is independent; entity identifiers, unique IDs and topics remain unchanged. Compact images retain their setup pages; the separate frontend provides full controls.
- **Local connection opens on demand.** The standalone device manager, platform and Pages demos use a Local connection button that reveals collapsible IP and password inputs.
- **Complete configuration backup and restore.** Download or restore settings over LAN HTTP protected by the device web password, validating model, variant, configuration version and contents first. Supported older configurations migrate. Unsupported layouts retain storage until clearing is confirmed. Sensor MCU music and HomeKit pairing are excluded from ordinary Wi-Fi backups.
- **Review differences before upgrading.** TC1 / A1 / M1 update pages fetch and verify structured release data in the browser and calculate changes from the current version to the target. Unavailable data is explained and requires additional confirmation before continuing.
- **New platform names fit MQTT topics.** New usernames and MQTT aliases contain 3–32 ASCII letters, digits, underscores, dots or hyphens. Existing longer accounts retain login and may add a shorter MQTT alias. Email login is separate. This does not change account rules for third-party brokers. Platform services deploy separately from device OTA.

#### M1: sensors, buttons and both display regions

- **Separate firmware versions.** The page shows the original Wi-Fi and sensor MCU versions separately, or unknown when unreadable. The open-source controller is recommended first for stock **11.x; migration from 17.1.2.3 / 17.x is currently discouraged**. Wi-Fi OTA does not update the sensor MCU.
- **Steadier PM2.5 and optional buzzer alarms.** The matching open-source controller uses a three-sample median and adaptive smoothing to suppress spikes while following sustained increases quickly. Raw sensor frames remain available. Formaldehyde / PM2.5 threshold buzzer switches are separate and off by default, independent of lamps, scheduled alarms and manual tones. Web controls verify saved settings and show capability limits on older controllers.
- **Single press, double press and separate holds.** With the matching controller, a single press toggles the screen. A double press first stops a ringing alarm; otherwise it can switch both regions between original and user readings. Release after holding at least 3 but under 10 seconds to clear Wi-Fi and the web password while retaining MQTT and other settings. Hold for 10 seconds to reset network-module settings, retaining independent controller music. Both MCUs restart after settings save successfully, including offline.
- **Independent data for each region.** Configure local sensors, paired LAN devices or authorized MQTT sensors, or API / manual values for both formaldehyde and PM2.5 regions. Sources include external CO₂ and other sensors, DAIKIN readings, TC1 power and effective A1 main-fan output. Each region has its own expiry. Missing, expired, offline or invalid data restores only that region without changing physical acquisition or alarms.
- **Formats and legends match the glass.** PM2.5 supports three integer digits up to 999. The formaldehyde region supports integer, automatic kilo scaling, two decimals, one decimal with a trailing zero, and fixed division by 1000. Its decimal point is fixed after the first digit. Native legends and units can be hidden separately; the glass still has only µg/m³ and mg/m³, with no new ppm, W or % symbols. Positive local / MQTT overflow is limited to the selected mode maximum.
- **Nine lamp segments per region.** Red, green and yellow segments at each of three positions can be controlled independently, including multiple colors at one position. Alternatively, apply two thresholds to the original physical value before display conversion.
- **Web configuration and raw API.** The full page configures sources, expiry, format, legend / unit visibility, lamps and double-press action for both regions, with a fixed-glass preview and MCU support / confirmation status. `display_profile.get/set` uses revision checks and accepts compact or colon-separated MACs in either case. Probe capabilities first; raw API / UART and defined configuration migration remain available, with separate schema 3 metadata and live snapshots. For regions configured as API inputs, `display_value.set` writes integer digits 0–999, the decimal point, legends and nine lamps directly, without scaling, rounding, clamping or threshold colors. Fractional / out-of-range digits and PM decimal points are rejected; TTL 0 clears only that region.
- **Buffered controller image forwarding.** Supporting Wi-Fi firmware receives the complete image uploaded by the computer, then forwards it to the sensor MCU over UART. The existing per-frame HTTP bridge remains available. The controller updates independently; first check device capabilities and image requirements. Application OTA retains the stock Boot. See the [controller update guide](m1-mcu-update.html) for the stock 11.x tool, capacity and runtime requirements.

[M1 operation](m1-guide.html) · [Controller features and version requirements](m1-mcu-firmware.html)

#### TC1: provide power to other devices

TC1 publishes power for M1 user readings with device identity, freshness and validity markers. Pair the LAN devices or use an existing MQTT sensor-session grant. Unavailable readings are not represented as zero.

[TC1 operation and connection](tc1-guide.html)

#### A1: provide effective fan output

A1 publishes the main fan's effective **0–100%** output, including the fresh-air variant, for M1 displays. This is neither RPM nor a requested level that has not taken effect. Data includes identity, freshness and validity; unavailable values are not represented as zero.

[A1 operation and connection](a1-guide.html)

#### DAIKIN: a separate hub edition

- **Independent hub image and console.** Adds device discovery, pairing, management and hub settings alongside sensor functions. The embedded `/iotcloud/#/` console configures upstream MQTT, Bemfa and HomeKit, without cloud email registration or GitHub login.
- **mDNS and UDP replace the embedded Broker.** The hub does not host MQTT TCP 1883 or a WebSocket Broker. The hub discovers devices through mDNS, uses paired UDP communication and forwards upstream MQTT and Bemfa messages. Local Home Assistant and MQTT clients must use an external Broker; change old embedded-Broker connections.
- **Optional HomeKit HAP bridge.** Off by default, this experimental feature provides TC1's six switches, S30 switches, A1 purifiers / fresh-air variants and lights, and valid M1 / DAIKIN G2 / G3 sensors. Socket names synchronize while retaining pairings; standalone purifiers use the standard service. Apple Home controls grouped icons and does not display Eve custom power / energy readings; the hub web interface shows metering. The hub’s own sensors are included automatically. **Matter is not included.**
- **Explicit conversion to hub.** Supporting `full` firmware accepts a signed `hub` image that fits the installed slot, with explicit confirmation and retained network settings. Device Web passwords are optional; configured passwords require authentication. Ordinary OTA preserves variants; direct `hub → full` OTA is unsupported. Conversion does not enlarge OTA partitions: check the actual slot capacity.

[DAIKIN operation, installation and hub settings](daikin-guide.html)


#### DAIKIN G3: screen and independent updates

- Matching v1.0.0 ESP32, screen MCU and WebUI provide custom layouts, pages and widgets, clocks, notifications and screen controls.
- JPEG / MJPEG media supports configured URL sources and upload / push workflows, queues, expiry and display policies.
- ESP32 firmware, screen application, recovery image and external font have distinct update paths. Use files from the same release and verify checksums; preserve the stock boot region.

[G3 installation and operation](daikin-g3-guide.html) · [Screen layouts](daikin-g3-layout.html) · [Media protocol](https://phicomm-io.github.io/iotcloud-community-protocols/en/daikin-g3-media/)

#### Documentation and development

Installation, updates, use and recovery guides remain grouped by M1 / A1 / TC1 / DAIKIN / S30-V1B. Bilingual [developer documentation](https://phicomm-io.github.io/iotcloud-community-protocols/en/) centralizes interfaces, protocols, configuration compatibility and examples. The v0.9.x artifacts and notes remain archived. CI, issue / PR templates, contribution rules and pinned cross-repository dependencies have been organized. Maintained code uses GPL-3.0; third-party notices remain applicable.

#### Local power rules and recovery

- TC1 and S30-V1B can switch after power stays strictly above / below a threshold for a configured duration. Rules run locally using fresh measurements.
- S30-V1B supports off, on and restore power-on policies; restore uses the saved output state.
- A1 supports two short Wi-Fi taps followed by a hold-and-release to reset networking, or three short taps followed by a hold-and-release to factory reset. See [A1 recovery gestures](a1-guide.html#recovery-gestures).
- M1 protects unsupported configuration layouts. Explicitly confirm clearing in the web recovery flow, then reboot and configure Wi-Fi again.

See [device interfaces and protocols](device-api.html) for protocol versions and code examples for v1.0.0 and historical stable 0.9.27.
