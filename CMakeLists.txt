cmake_minimum_required(VERSION 3.12)
project(MANET_Radio_Waveform VERSION 1.0 LANGUAGES CXX)

# C++17 required for modern features
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native")

# Find required libraries
find_package(Threads REQUIRED)
find_package(Boost REQUIRED COMPONENTS system thread)

# Find liquid-dsp
find_library(LIQUID_DSP_LIBRARY liquid)
find_path(LIQUID_DSP_INCLUDE_DIR liquid/liquid.h)

# Find SoapySDR
find_library(SOAPYSDR_LIBRARY SoapySDR)
find_path(SOAPYSDR_INCLUDE_DIR SoapySDR/Device.hpp)

# Find Opus
find_library(OPUS_LIBRARY opus)
find_path(OPUS_INCLUDE_DIR opus/opus.h)

# Find PortAudio
find_library(PORTAUDIO_LIBRARY portaudio)
find_path(PORTAUDIO_INCLUDE_DIR portaudio.h)

# Include directories
include_directories(
    ${PROJECT_SOURCE_DIR}/include
    ${LIQUID_DSP_INCLUDE_DIR}
    ${SOAPYSDR_INCLUDE_DIR}
    ${OPUS_INCLUDE_DIR}
    ${PORTAUDIO_INCLUDE_DIR}
    ${Boost_INCLUDE_DIRS}
)

# Source files
set(SOURCES
    src/phy_layer.cpp
    src/mac_layer.cpp
    src/network_layer.cpp
    src/voice_app.cpp
)

# Create library
add_library(manet_radio SHARED ${SOURCES})
target_link_libraries(manet_radio
    ${LIQUID_DSP_LIBRARY}
    ${SOAPYSDR_LIBRARY}
    ${OPUS_LIBRARY}
    ${PORTAUDIO_LIBRARY}
    ${Boost_LIBRARIES}
    Threads::Threads
)

# Main application executable
add_executable(manet_radio_node src/main.cpp)
target_link_libraries(manet_radio_node manet_radio)

# Test utilities
add_executable(test_phy tests/test_phy.cpp)
target_link_libraries(test_phy manet_radio)

add_executable(test_mac tests/test_mac.cpp)
target_link_libraries(test_mac manet_radio)

add_executable(test_network tests/test_network.cpp)
target_link_libraries(test_network manet_radio)

add_executable(test_voice tests/test_voice.cpp)
target_link_libraries(test_voice manet_radio)

# Installation
install(TARGETS manet_radio manet_radio_node
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/ DESTINATION include/manet_radio)
