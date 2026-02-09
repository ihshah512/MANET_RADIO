#!/bin/bash

# MANET Radio Project - Dependency Installation Script
# This script installs all required libraries for the MANET radio system

set -e  # Exit on error

echo "=================================="
echo "MANET Radio Dependency Installer"
echo "=================================="
echo ""

# Check if running as root
if [ "$EUID" -ne 0 ]; then 
    echo "Please run as root (use sudo)"
    exit 1
fi

# Update package list
echo "[1/8] Updating package list..."
apt-get update

# Install build essentials
echo "[2/8] Installing build tools..."
apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libboost-all-dev

# Install liquid-dsp (Digital Signal Processing Library)
echo "[3/8] Installing liquid-dsp..."
if [ ! -d "/tmp/liquid-dsp" ]; then
    cd /tmp
    git clone https://github.com/jgaeddert/liquid-dsp.git
    cd liquid-dsp
    ./bootstrap.sh
    ./configure
    make -j$(nproc)
    make install
    ldconfig
else
    echo "liquid-dsp already downloaded, skipping..."
fi

# Install SoapySDR (SDR Hardware Abstraction)
echo "[4/8] Installing SoapySDR..."
apt-get install -y \
    libsoapysdr-dev \
    soapysdr-tools

# Install SDR hardware drivers
echo "[5/8] Installing SDR drivers..."
# RTL-SDR (cheap USB dongles)
apt-get install -y \
    rtl-sdr \
    librtlsdr-dev \
    soapysdr-module-rtlsdr

# HackRF (if you have one)
apt-get install -y \
    hackrf \
    libhackrf-dev \
    soapysdr-module-hackrf

# UHD for USRP devices (if you have one)
apt-get install -y \
    libuhd-dev \
    uhd-host \
    soapysdr-module-uhd || true

# Install Opus codec (Voice Compression)
echo "[6/8] Installing Opus codec..."
apt-get install -y \
    libopus-dev \
    opus-tools

# Install PortAudio (Audio I/O)
echo "[7/8] Installing PortAudio..."
apt-get install -y \
    portaudio19-dev \
    libasound2-dev \
    libjack-dev

# Install additional utilities
echo "[8/8] Installing utilities..."
apt-get install -y \
    gqrx-sdr \
    python3-pip

# Install Python tools for analysis
pip3 install numpy scipy matplotlib

echo ""
echo "=================================="
echo "Installation Complete!"
echo "=================================="
echo ""
echo "Installed components:"
echo "  - Build tools (gcc, cmake)"
echo "  - liquid-dsp (signal processing)"
echo "  - SoapySDR (radio abstraction)"
echo "  - RTL-SDR, HackRF drivers"
echo "  - Opus codec (voice)"
echo "  - PortAudio (audio I/O)"
echo ""
echo "You can now build the project:"
echo "  cd ~/manet_radio_project"
echo "  mkdir build && cd build"
echo "  cmake .."
echo "  make"
echo ""
echo "To list detected SDR devices:"
echo "  SoapySDRUtil --find"
echo ""
