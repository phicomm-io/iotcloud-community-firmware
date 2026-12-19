- **修复米家实时数据无效 / Keep Mi Home live data valid**。大金 G1、G2、G3 米家版为必需的传感器属性提供合法初始值，并对温度、湿度、CO₂、甲醛、TVOC 和电量进行范围限制，避免米家收到 `NaN` 后拒绝显示实时数据。
  Daikin G1, G2 and G3 Mi Home builds now seed required sensor properties with legal values and clamp temperature, humidity, CO₂, formaldehyde, TVOC and battery readings to valid ranges, preventing Mi Home from rejecting live data after receiving `NaN`.
