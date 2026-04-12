cmake_minimum_required(VERSION 3.16)
project(qt-gsusb-plugin LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_custom_target(sync_compile_commands ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_BINARY_DIR}/compile_commands.json
            ${CMAKE_SOURCE_DIR}/compile_commands.json
    COMMENT "Sync compile_commands.json to source root"
)

set(CMAKE_AUTOMOC ON)  # 处理 Q_OBJECT 宏
set(CMAKE_AUTOUIC ON)  # 处理 .ui 文件
set(CMAKE_AUTORCC ON)  # 处理 .qrc 资源文件

find_package(Qt5 REQUIRED COMPONENTS Core SerialBus)

add_subdirectory(gsusb)

add_library(qt-gsusb-plugin MODULE
  plugin/gsusbCanBusPlugin.cpp
  plugin/gsusbCanBusPlugin.h
  plugin/gsusbCanBusDevice.cpp
  plugin/gsusbCanBusDevice.h
)

target_link_libraries(qt-gsusb-plugin PRIVATE
  libgsusb
  Qt5::Core
  Qt5::SerialBus
)
