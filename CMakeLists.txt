cmake_minimum_required(VERSION 3.21)
project(NppMobileSync LANGUAGES CXX RC)

if(NOT WIN32)
    message(FATAL_ERROR "Notepad++ plugins are Windows-only")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# static CRT so the dll has no redist dependency
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(NppMobileSync SHARED
    src/NppMobileSync.cpp
    src/PluginDefinition.cpp
    src/SyncPanel.cpp
    src/resources.rc
    src/version.rc
    src/sync/LocalFileStore.cpp
    src/sync/Settings.cpp
    src/sync/SyncEngine.cpp
    src/sync/SyncWorker.cpp
    src/sync/WebDavStore.cpp
)

target_include_directories(NppMobileSync PRIVATE src)

# WinHTTP for the WebDAV store; crypt32 for DPAPI secret storage.
target_link_libraries(NppMobileSync PRIVATE winhttp crypt32)

target_compile_definitions(NppMobileSync PRIVATE
    UNICODE _UNICODE WIN32 _WINDOWS _USRDLL NOMINMAX
    _CRT_NONSTDC_NO_DEPRECATE _CRT_SECURE_NO_WARNINGS
    _CRT_NON_CONFORMING_SWPRINTFS=1
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG>
)

set_target_properties(NppMobileSync PROPERTIES
    PREFIX ""
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin64"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin64/Debug"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin64/Release"
)

# Console smoke tool: exercises WebDavStore against a live endpoint so
# the transport can be verified without Notepad++. Usage:
#   webdav_smoke.exe <base-url> <user> <pass> <local-dir>
add_executable(webdav_smoke
    tools/webdav_smoke.cpp
    src/sync/WebDavStore.cpp
    src/sync/LocalFileStore.cpp
    src/sync/SyncEngine.cpp
)
target_include_directories(webdav_smoke PRIVATE src)
target_compile_definitions(webdav_smoke PRIVATE
    UNICODE _UNICODE WIN32 _CONSOLE NOMINMAX
    _CRT_NONSTDC_NO_DEPRECATE _CRT_SECURE_NO_WARNINGS
)
target_link_libraries(webdav_smoke PRIVATE winhttp)
