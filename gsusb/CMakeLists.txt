cmake_minimum_required(VERSION 3.16)

# set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(LIBUSB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/libusb")

add_library(libgsusb STATIC gs_usb.cpp)

target_include_directories(libgsusb PUBLIC
    "${LIBUSB_ROOT}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

# 链接 Windows 原生的 libusb 静态库
target_link_libraries(libgsusb PRIVATE "${LIBUSB_ROOT}/MinGW64/static/libusb-1.0.a")

# 链接 Windows 系统必要的库 (libusb 静态链接时必须包含这些)
target_link_libraries(libgsusb PUBLIC setupapi advapi32)
