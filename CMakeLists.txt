cmake_minimum_required(VERSION 3.20)

project(WebcamQRKeyboard VERSION 1.1.1 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "WebcamQRKeyboard is a Windows desktop project.")
endif()

option(WEBCAMQR_SHOW_CONSOLE "Build WebcamQRKeyboard with a visible console window" OFF)

find_package(OpenCV REQUIRED COMPONENTS core highgui imgproc objdetect videoio)

add_executable(WebcamQRKeyboard
    src/App.cpp
    src/AppIcon.cpp
    src/CameraScanner.cpp
    src/FloatingButton.cpp
    src/HotkeyManager.cpp
    src/KeyboardSender.cpp
    src/Localization.cpp
    src/main.cpp
    src/Settings.cpp
    src/SingleInstanceGuard.cpp
    src/StartupManager.cpp
    src/TrayIcon.cpp
    src/WebcamQRKeyboard.rc
)

target_compile_features(WebcamQRKeyboard PRIVATE cxx_std_17)

target_include_directories(WebcamQRKeyboard
    PRIVATE
        src
)

if(NOT WEBCAMQR_SHOW_CONSOLE)
    set_target_properties(WebcamQRKeyboard PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

target_link_libraries(WebcamQRKeyboard
    PRIVATE
        ${OpenCV_LIBS}
        advapi32
        gdiplus
        shell32
        user32
)
