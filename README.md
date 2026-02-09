cd ~/manet_radio_project && cat > README.md << 'EOF'
# MANET Radio Waveform Project

## Architecture Overview

### Layer Stack:
1. **Application Layer** - Voice codec (Opus), call management
2. **Network Layer** - OLSR routing protocol
3. **MAC Layer** - TDMA/CSMA-CA medium access
4. **PHY Layer** - OFDM modulation, SDR interface

### Key Components:
- **Radio Interface** - Hardware abstraction (SoapySDR)
- **Signal Processing** - Modulation/demodulation (liquid-dsp)
- **Network Stack** - Routing and packet forwarding
- **Voice Processing** - Codec and audio I/O

## Dependencies:
- SoapySDR - Hardware abstraction
- liquid-dsp - Signal processing
- Opus codec - Voice compression
- PortAudio - Audio I/O
- Boost - Networking and utilities
EOF
cat README.md
Output

# MANET Radio Waveform Project

## Architecture Overview

### Layer Stack:
1. **Application Layer** - Voice codec (Opus), call management
2. **Network Layer** - OLSR routing protocol
3. **MAC Layer** - TDMA/CSMA-CA medium access
4. **PHY Layer** - OFDM modulation, SDR interface

### Key Components:
- **Radio Interface** - Hardware abstraction (SoapySDR)
- **Signal Processing** - Modulation/demodulation (liquid-dsp)
- **Network Stack** - Routing and packet forwarding
- **Voice Processing** - Codec and audio I/O

## Dependencies:
- SoapySDR - Hardware abstraction
- liquid-dsp - Signal processing
- Opus codec - Voice compression
- PortAudio - Audio I/O
- Boost - Networking and utilities
Done
