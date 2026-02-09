# MANET Radio Testing Guide

## Overview
This guide explains how to test your MANET radio system at each layer,
from physical hardware to voice calls.

## Hardware Setup

### Option 1: RTL-SDR Only (Receive-Only Testing)
**Cost:** ~$30 per radio
**Limitations:** Can only receive, not transmit
**Good for:** Learning signal processing, protocol development

### Option 2: HackRF One (Full Duplex)
**Cost:** ~$350 per radio
**Capabilities:** Transmit and receive on 1MHz-6GHz
**Good for:** Complete system testing

### Option 3: USRP B200mini (Professional)
**Cost:** ~$700+ per radio
**Capabilities:** High performance, stable clocks
**Good for:** Production deployment

### Minimum Testing Setup
- 2x SDR devices (same type)
- 2x Antennas (matched to your frequency)
- 2x Linux computers (or VMs)
- USB cables

## Step-by-Step Testing

### Phase 1: Hardware Verification

#### Step 1.1: Install Dependencies
```bash
cd ~/manet_radio_project
sudo ./install_deps.sh
```

#### Step 1.2: Detect SDR Hardware
```bash
# List all SDR devices
SoapySDRUtil --find

# Probe specific device
SoapySDRUtil --probe="driver=hackrf"
SoapySDRUtil --probe="driver=rtlsdr"

# Test RTL-SDR
rtl_test
```

**Expected Output:**
```
Found 1 device(s):
  0:  Realtek, RTL2838UHIDIR, SN: 00000001
```

#### Step 1.3: Verify Frequency Reception
```bash
# Capture some samples (won't transmit, just receives)
rtl_sdr -f 915000000 -s 2000000 -n 1000000 test_capture.bin

# View with inspectrum (if installed)
inspectrum test_capture.bin
```

### Phase 2: PHY Layer Testing

#### Step 2.1: Loopback Test (Single Radio)
Create test file `tests/test_phy_loopback.cpp`:

```cpp
#include "phy_layer.hpp"
#include <iostream>

int main() {
    manet_radio::OFDMConfig config;
    config.center_frequency = 915e6;  // 915 MHz ISM band
    config.sample_rate = 2e6;         // 2 MSPS
    
    manet_radio::PHYLayer phy(config);
    
    if (!phy.initialize_radio("driver=hackrf")) {
        std::cerr << "Failed to initialize radio" << std::endl;
        return 1;
    }
    
    // Generate test data
    std::vector<uint8_t> test_data = {
        0x48, 0x65, 0x6C, 0x6C, 0x6F  // "Hello"
    };
    
    std::cout << "Transmitting test frame..." << std::endl;
    phy.transmit_frame(test_data);
    
    std::cout << "Test complete!" << std::endl;
    return 0;
}
```

**Build and run:**
```bash
cd ~/manet_radio_project
mkdir build && cd build
cmake ..
make test_phy
./test_phy
```

#### Step 2.2: Two-Radio Link Test

**On Computer 1 (Transmitter):**
```bash
./test_phy --mode tx --frequency 915e6 --message "Hello from Node 1"
```

**On Computer 2 (Receiver):**
```bash
./test_phy --mode rx --frequency 915e6
```

**What to verify:**
- Signal strength (RSSI > -90 dBm is good)
- SNR (>10 dB is excellent)
- Successful demodulation
- Error rate

### Phase 3: MAC Layer Testing

#### Step 3.1: Single-Hop Communication Test
```bash
# Node 1
./test_mac --node-id 1 --frequency 915e6

# Node 2
./test_mac --node-id 2 --frequency 915e6
```

**Expected behavior:**
- Nodes discover each other
- CSMA collision avoidance works
- ACKs are received
- Retry mechanism activates on failures

#### Step 3.2: Multi-Node CSMA Test (3+ nodes)
```bash
# Start 3 nodes simultaneously
# Terminal 1:
./test_mac --node-id 1 --frequency 915e6 --send-interval 100

# Terminal 2:
./test_mac --node-id 2 --frequency 915e6 --send-interval 100

# Terminal 3:
./test_mac --node-id 3 --frequency 915e6 --send-interval 100
```

**Monitor:**
- Collision rate (should be low)
- Channel utilization
- Backoff behavior

### Phase 4: Network Layer Testing

#### Step 4.1: Topology Discovery
```bash
# Start 3 nodes in a line: Node1 <-> Node2 <-> Node3
# Node2 is in the middle, can hear both

# Node 1
./test_network --ip 192.168.1.1 --node-id 1

# Node 2 (place physically between Node 1 and 3)
./test_network --ip 192.168.1.2 --node-id 2

# Node 3
./test_network --ip 192.168.1.3 --node-id 3
```

**Verify:**
- All nodes discover each other
- Routing tables are built
- MPR selection occurs (Node 2 should be MPR)
- Multi-hop routing works (Node 1 can reach Node 3)

#### Step 4.2: Route Testing
```bash
# From Node 1, send to Node 3
./test_network --ip 192.168.1.1 --send-to 192.168.1.3 --message "Multi-hop test"
```

**Monitor on Node 2:**
- Packet forwarding occurs
- TTL decrements
- No routing loops

### Phase 5: Voice Application Testing

#### Step 5.1: Audio Device Check
```bash
# List audio devices
./test_voice --list-devices

# Test microphone
arecord -d 5 -f cd test.wav
aplay test.wav
```

#### Step 5.2: Codec Test (No Radio)
```bash
# Test Opus encoding/decoding locally
./test_voice --codec-test
```

#### Step 5.3: Two-Node Voice Call

**On Node 1:**
```bash
./manet_radio_node --ip 192.168.1.1 --node-id 1 --frequency 915e6
```

**On Node 2:**
```bash
./manet_radio_node --ip 192.168.1.2 --node-id 2 --frequency 915e6
```

**Initiate call from Node 1:**
```bash
# In Node 1's interface
> call 192.168.1.2
```

**What to verify:**
- Call signaling works (request/accept)
- Audio is transmitted
- Latency is acceptable (<200ms ideal)
- Audio quality is clear
- No dropouts or glitches

### Phase 6: Full System Test

#### Multi-Node Voice Network
Set up 4 nodes in a square pattern:
```
Node1 ---- Node2
  |          |
Node3 ---- Node4
```

**Test scenarios:**
1. Node1 calls Node2 (single hop)
2. Node1 calls Node4 (two hops through Node2 or Node3)
3. Move Node2 out of range (test route recalculation)
4. Simultaneous calls (Node1-Node2 and Node3-Node4)

## Troubleshooting

### Common Issues

#### 1. "Device not found"
```bash
# Check USB connection
lsusb | grep -i rtl
lsusb | grep -i hackrf

# Check permissions
sudo usermod -a -G plugdev $USER
# Log out and back in

# Blacklist conflicting drivers (for RTL-SDR)
echo 'blacklist dvb_usb_rtl28xxu' | sudo tee /etc/modprobe.d/blacklist-rtl.conf
```

#### 2. "No signal detected"
- Check antenna connection
- Verify frequency match on both radios
- Check TX gain (increase if too low)
- Reduce distance between radios
- Use spectrum analyzer (gqrx) to verify transmission

#### 3. High packet loss
- Reduce distance
- Increase TX power
- Improve antenna positioning (line of sight)
- Check for interference (use gqrx to scan)
- Reduce data rate

#### 4. Audio quality issues
- Check CPU usage (real-time audio needs <50%)
- Increase jitter buffer size
- Verify microphone levels
- Test codec independently
- Check for network congestion

## Performance Benchmarks

### Expected Performance (HackRF One at 915 MHz)

| Metric | Good | Acceptable | Poor |
|--------|------|------------|------|
| Range (line of sight) | >500m | 200-500m | <200m |
| Throughput | >100kbps | 50-100kbps | <50kbps |
| Voice latency | <200ms | 200-500ms | >500ms |
| Packet loss | <1% | 1-5% | >5% |
| RSSI | >-80dBm | -80 to -95dBm | <-95dBm |
| SNR | >15dB | 10-15dB | <10dB |

## Measurement Tools

### 1. Spectrum Analyzer (gqrx)
```bash
gqrx
```
- Set frequency to 915 MHz
- Watch for your transmission
- Identify interference sources

### 2. Signal Generator
```bash
# Generate test tone
hackrf_transfer -t test_tone.bin -f 915000000 -s 2000000 -a 1 -x 20
```

### 3. Network Analysis
```bash
# Monitor packet flow
./manet_radio_node --debug --log-packets
```

## Safety and Legal Notes

### Frequency Selection
- **USA ISM Bands:** 902-928 MHz, 2.4-2.5 GHz (unlocked, max 1W)
- **EU ISM Bands:** 868 MHz, 2.4 GHz
- **Ham Radio:** Requires license, but higher power allowed

### Power Limits
- Don't exceed legal limits for your frequency
- Indoor testing is safer (less interference)
- Use attenuators for bench testing

### Interference
- Don't interfere with critical services
- Monitor your spectrum before transmitting
- Use directional antennas to reduce interference

## Next Steps

### Improvements to Implement
1. **Adaptive Modulation:** Change modulation based on link quality
2. **Error Recovery:** Better FEC and ARQ mechanisms
3. **Power Control:** Adjust TX power based on distance
4. **Multi-Channel:** Use multiple frequencies simultaneously
5. **Encryption:** Add AES for secure communications
6. **GPS Integration:** Location-aware routing
7. **Web Interface:** Monitor and control via browser

### Advanced Features
- Directional antennas and beamforming
- MIMO (Multiple Input Multiple Output)
- Cognitive radio (dynamic spectrum access)
- Integration with existing networks (gateway)
- Emergency broadcast mode
- Store-and-forward messaging

## Resources

### Documentation
- liquid-dsp: https://liquidsdr.org
- SoapySDR: https://github.com/pothosware/SoapySDR/wiki
- Opus: https://opus-codec.org
- OLSR Protocol: RFC 3626

### Hardware Suppliers
- RTL-SDR: rtl-sdr.com
- HackRF: greatscottgadgets.com
- USRP: ettus.com

### Communities
- Reddit: r/RTLSDR, r/amateurradio
- IRC: #gnuradio on Libera.Chat
- Forums: forums.radioreference.com
