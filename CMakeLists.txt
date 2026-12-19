cmake_minimum_required(VERSION 3.20)
project(royal_dlp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(royal-dlp WIN32
    src/main.cpp
    src/channel_organizer.cpp
    src/download_history.cpp
    src/media_library.cpp
    src/process_runner.cpp
    src/tool_manager.cpp
    src/webview_host.cpp
    assets/royal-dlp.rc
)

target_compile_definitions(royal-dlp PRIVATE
    UNICODE
    _UNICODE
    _WIN32_WINNT=0x0A00
    NTDDI_VERSION=0x0A000000
)

target_include_directories(royal-dlp PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(royal-dlp PRIVATE
    ole32
    oleaut32
    uuid
    comdlg32
    shell32
    dwmapi
    shlwapi
    gdi32
    user32
    winhttp
    gdiplus
)

if(MINGW)
    target_link_options(royal-dlp PRIVATE -static)
endif()

add_custom_command(TARGET royal-dlp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/webview2/WebView2Loader.dll"
        "$<TARGET_FILE_DIR:royal-dlp>/WebView2Loader.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/web"
        "$<TARGET_FILE_DIR:royal-dlp>/web"
)
