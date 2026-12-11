file(GLOB sources "*.c" "*.cpp")

# Mi Home BLE protocol and the ESP-IDF GATT backend.
set(MIOT_BLE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../common/xiaomi_iot/miot-ble-sdk")
list(APPEND sources
  "xiaomi_iot/mi_home_ble.cpp"
  "xiaomi_iot/mi_home_ble_g3.cpp"
  "${MIOT_BLE_DIR}/src/miot_ag2.c"
  "${MIOT_BLE_DIR}/src/miot_auth.c"
  "${MIOT_BLE_DIR}/src/miot_beacon.c"
  "${MIOT_BLE_DIR}/src/miot_crypto.c"
  "${MIOT_BLE_DIR}/src/miot_device.c"
  "${MIOT_BLE_DIR}/src/miot_profiles.c"
  "${MIOT_BLE_DIR}/src/miot_props.c"
  "${MIOT_BLE_DIR}/src/miot_spec.c"
  "${MIOT_BLE_DIR}/port/esp32/miot_port_esp32.c")

idf_component_register(SRCS ${sources}
  INCLUDE_DIRS "." "${MIOT_BLE_DIR}/include"
  PRIV_REQUIRES bt nvs_flash mbedtls)
# Existing shared wire codecs also build under Arduino without this IDF Werror.
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error=misleading-indentation -Wno-error=parentheses)
