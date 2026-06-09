cmake_minimum_required(VERSION 3.24)

project(TS3WhisperIndicatorPlugin LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "TS3 Whisper Indicator supports Windows x64 only.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "TS3 Whisper Indicator supports x64 builds only.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(TS3_PLUGIN_SDK_DIR "" CACHE PATH "Path to the TeamSpeak 3 Client Plugin SDK root directory")
if(NOT TS3_PLUGIN_SDK_DIR)
    message(FATAL_ERROR "Set TS3_PLUGIN_SDK_DIR to the TeamSpeak 3 Client Plugin SDK root directory, for example -DTS3_PLUGIN_SDK_DIR=C:/dev/ts3client-pluginsdk")
endif()

find_package(websocketpp CONFIG REQUIRED)
find_package(asio CONFIG REQUIRED)

add_library(ts3_whisper_indicator SHARED
    plugin.cpp
    plugin.h
    websocket_server.cpp
    websocket_server.h
)

target_include_directories(ts3_whisper_indicator PRIVATE
    "${TS3_PLUGIN_SDK_DIR}/include"
)

target_compile_definitions(ts3_whisper_indicator PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    ASIO_STANDALONE
    _WEBSOCKETPP_CPP11_STL_
)

target_link_libraries(ts3_whisper_indicator PRIVATE
    websocketpp::websocketpp
    asio::asio
)

target_compile_options(ts3_whisper_indicator PRIVATE /W4 /permissive-)
set_target_properties(ts3_whisper_indicator PROPERTIES
    OUTPUT_NAME "ts3_whisper_indicator_win64"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
