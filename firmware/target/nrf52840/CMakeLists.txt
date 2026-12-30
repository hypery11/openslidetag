cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS "$ENV{ZEPHYR_BASE}")
project(openslidetag)

set(OST_CORE "${CMAKE_CURRENT_SOURCE_DIR}/../../src")
target_include_directories(app PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${OST_CORE}")
target_compile_definitions(app PRIVATE OST_FLASH_ONLY=1)

# Keep the POSIX backend and host HAL out of the device image.
target_sources(app PRIVATE
    src/main.c
    port.c
    "${OST_CORE}/ost_app.c"
    "${OST_CORE}/ble_proto.c"
    "${OST_CORE}/xtek.c"
    "${OST_CORE}/gallery.c"
    "${OST_CORE}/epd_spectra6.c"
    "${OST_CORE}/finder.c"
)
