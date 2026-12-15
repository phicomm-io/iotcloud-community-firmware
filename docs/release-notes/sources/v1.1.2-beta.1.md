- **弱网下减少 MQTT 重连 / Fewer MQTT retries on unstable networks**。A1、TC1、M1 和 S30M-V1B 在连接反复中断时逐步延长重试间隔，并错开重连时间。连续在线一分钟后恢复快速重连。
  A1, TC1, M1 and S30M-V1B gradually space out and stagger MQTT retries after repeated disconnects. Fast retries resume after one minute online.
- **修复树色实时读数缺失 / Restore live readings for Shuse**。大金 G1、G2、G3 米家版选择树色 SS006 后，蓝牙登录成功时会补发实时读数，修复米家中只有历史数据的问题。
  Daikin G1, G2 and G3 Mi Home builds resend current readings after Bluetooth login with the Shuse SS006 profile so the app can show live values alongside history.
- **减少网页繁忙提示 / Reduce busy responses in the web interface**。大金 G1、G2、G3 米家版降低了网页请求的内存占用。MQTT 消息积压时暂停周期上报，积压消退后发送最新读数。
  Daikin G1, G2 and G3 Mi Home builds use less memory for web requests. They pause periodic reports when MQTT messages back up and send the latest readings once the backlog clears.
- **修复 G3 屏幕设置保存失败 / Fix repeated G3 screen settings changes**。修复大金 G3 连续修改屏幕设置时保存失败的问题。
  Daikin G3 now saves screen settings reliably when you make several changes in succession.
