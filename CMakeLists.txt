cmake_minimum_required(VERSION 3.16)
set(PROJECT_VER "0.2.0-rc.76")
option(PASSPORT_RADIO_HLS_TEST "Use curated HLS/global radio test stations" OFF)
option(PASSPORT_PUBLIC_RELEASE "Build with distribution-safe defaults and no personal configuration" OFF)
option(PASSPORT_MUSE_USE_JOLLYBOT "Build Muse with the official Jollybot artwork" ON)
set(PASSPORT_LOCALE "zh-CN" CACHE STRING "Firmware UI locale: zh-CN (default) or zh-TW")
set_property(CACHE PASSPORT_LOCALE PROPERTY STRINGS "zh-CN" "zh-TW")
if(NOT PASSPORT_LOCALE STREQUAL "zh-CN" AND NOT PASSPORT_LOCALE STREQUAL "zh-TW")
    message(FATAL_ERROR "PASSPORT_LOCALE must be zh-CN or zh-TW (got '${PASSPORT_LOCALE}')")
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# LVGL's default assert handler is `while(1);`, which freezes the screen with
# the LVGL lock held when an allocation fails on a nearly full heap. Panic
# instead so the device resets predictably and logs a backtrace. No `;` here:
# CMake would split the definition; the empty block ends the statement.
idf_build_set_property(COMPILE_DEFINITIONS "LV_ASSERT_HANDLER=while((__builtin_trap(),1)){}" APPEND)
if(PASSPORT_LOCALE STREQUAL "zh-TW")
    idf_build_set_property(COMPILE_DEFINITIONS "PASSPORT_LOCALE_ZH_TW=1" APPEND)
else()
    idf_build_set_property(COMPILE_DEFINITIONS "PASSPORT_LOCALE_ZH_TW=0" APPEND)
endif()
project(passport-os)
include(tools/esp_tls_workaround.cmake)

# Untrusted JSON (LAN UDP before authentication, the phone setup page, cloud
# replies) must never recurse deep enough to overflow a task stack. cJSON's
# default limit is 1000 levels and each level costs ~80 B (parse_value on
# RISC-V -Os), so ~1.5 KB of "[[[[" crashed the 9 KiB input task. Real payloads
# nest at most ~6 levels (Xiaozhi MCP); 20 levels is ~1.6 KB of stack.
idf_component_get_property(passport_cjson_lib json COMPONENT_LIB)
target_compile_definitions(${passport_cjson_lib} PRIVATE CJSON_NESTING_LIMIT=20)

# [YN056 port] C3-only memory-budget guards removed: the S3 has 8MB PSRAM so
# these internal-SRAM constraints are neither required nor all valid on S3.
# (Original guards required BT_CTRL_RUN_IN_FLASH_ONLY, DYNAMIC_RX_MGMT_BUFFER,
# MBEDTLS_DYNAMIC_BUFFER, ASYMMETRIC_CONTENT_LEN and SSL_IN_CONTENT_LEN=16384.)

