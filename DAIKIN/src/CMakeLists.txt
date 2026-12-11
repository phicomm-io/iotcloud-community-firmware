file(GLOB sources "*.c" "*.cpp")
set(private_dependencies nvs_flash mbedtls)
set(include_dirs ".")
if(PHICOMM_MIOT_BLE)
  set(MIOT_BLE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../common/xiaomi_iot/miot-ble-sdk")
  file(GLOB miot_sources "${MIOT_BLE_DIR}/src/*.c")
  list(APPEND sources "xiaomi_iot/mi_home_ble.cpp" "xiaomi_iot/mi_home_ble_g3.cpp"
       ${miot_sources} "${MIOT_BLE_DIR}/port/esp32/miot_port_esp32.c")
  list(APPEND include_dirs "${MIOT_BLE_DIR}/include")
  list(APPEND private_dependencies bt)
endif()

idf_component_register(SRCS ${sources} INCLUDE_DIRS ${include_dirs}
  PRIV_REQUIRES ${private_dependencies})
if(PHICOMM_MIOT_BLE)
  if(NOT CONFIG_BT_NIMBLE_ENABLED)
    message(FATAL_ERROR "Mi Home requires the NimBLE SDK configuration")
  endif()
  target_compile_definitions(${COMPONENT_LIB} PRIVATE PHICOMM_MIOT_BLE=1)
endif()
# Existing shared wire codecs also build under Arduino without this IDF Werror.
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error=misleading-indentation -Wno-error=parentheses)
