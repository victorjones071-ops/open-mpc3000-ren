cmake_minimum_required(VERSION 3.15)
project(OpenMPC3000 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB SRC_FILES "src/*.cpp")
add_executable(OpenMPC3000 ${SRC_FILES})

if(WIN32)
    find_path(LIBUSB_INCLUDE_DIR libusb.h PATH_SUFFIXES libusb-1.0)
    find_library(LIBUSB_LIBRARY NAMES usb-1.0 libusb-1.0)
    target_include_directories(OpenMPC3000 PRIVATE ${LIBUSB_INCLUDE_DIR})
    target_link_libraries(OpenMPC3000 PRIVATE ${LIBUSB_LIBRARY} winmm gdi32 user32 comdlg32)
else()
    target_include_directories(OpenMPC3000 PRIVATE /usr/include/libusb-1.0 /usr/include/SDL2)
    target_link_libraries(OpenMPC3000 PRIVATE usb-1.0 asound SDL2 SDL2_ttf pthread)
endif()
