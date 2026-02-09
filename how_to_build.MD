# Quick Start Guide

## Prerequisites

- Linux system (Ubuntu 20.04+ recommended)
- At least 2 SDR devices (HackRF, RTL-SDR, or USRP)
- Antennas appropriate for your frequency
- Basic knowledge of terminal/command line

## Step 1: Install Dependencies

```bash
cd ~/manet_radio_project
sudo ./install_deps.sh
```

This will install:
- Build tools (gcc, cmake, git)
- liquid-dsp (signal processing library)
- SoapySDR (radio hardware abstraction)
- SDR drivers (RTL-SDR, HackRF, UHD)
- Opus codec (audio compression)
- PortAudio (audio I/O)

## Step 2: Verify Hardware

### Check if your SDR is detected:
```bash
SoapySDRUtil --find
```

Expected output:
```
Found device 0
  driver = hackrf
  hardware = HackRF One
  serial = 0000000000000000a06063c8234c5c5f
```

### Test your specific device:

**For HackRF:**
```bash
hackrf_info
```

**For RTL-SDR:**
```bash
rtl_test
```

**For USRP:**
```bash
uhd_find_devices
```

## Step 3: Build the Project

```bash
cd ~/manet_radio_project
mkdir build
cd build
cmake ..
make -j$(nproc)
```

This creates:
- `libmanet_radio.so` - Main library
- `test_phy` - PHY layer test program
- `test_mac` - MAC layer test program
- `test_network` - Network layer test program
- `test_voice` - Voice application test program

## Step 4: Basic Hardware Test

### On Computer 1 (Transmitter):
```bash
cd ~/manet_radio_project/build
./test_phy --mode tx --device hackrf --frequency 915e6 --message "Hello"
```

### On Computer 2 (Receiver):
```bash
cd ~/manet_radio_project/build
./test_phy --mode rx --device hackrf --frequency 915e6
```

**What should happen:**
- Transmitter sends signal
- Receiver detects signal and shows power level
- If you see "Signal detected! Power: -XX dB", it works!

## Step 5: Two-Node Communication Test

This requires building the full system (not just test programs).

### Configuration

Create config file on both nodes: `config/node_config.yaml`

**Node 1:**
```yaml
node_id: 1
ip_address: 192.168.1.1
mac_address: 0x00000001
frequency: 915e6
sample_rate: 2e6
tx_gain: 40
rx_gain: 40
```

**Node 2:**
```yaml
node_id: 2
ip_address: 192.168.1.2
mac_address: 0x00000002
frequency: 915e6
sample_rate: 2e6
tx_gain: 40
rx_gain: 40
```

### Start the nodes:

**Terminal 1 (Node 1):**
```bash
./manet_radio_node --config ../config/node_config.yaml
```

**Terminal 2 (Node 2):**
```bash
./manet_radio_node --config ../config/node_config.yaml
```

## Step 6: Test Voice Call

Once both nodes are running and have discovered each other:

**From Node 1:**
```
> neighbors
Neighbors:
  192.168.1.2 (Node 2) - RSSI: -75 dBm

> call 192.168.1.2
Calling 192.168.1.2...
```

**Node 2 should show:**
```
Incoming call from 192.168.1.1
> accept
Call connected!
```

**To end call:**
```
> hangup
```

## Troubleshooting

### Problem: "Device not found"

**Solution:**
```bash
# Check USB connection
lsusb

# Check permissions
sudo usermod -a -G plugdev $USER
# Log out and back in

# For RTL-SDR, blacklist conflicting drivers
echo 'blacklist dvb_usb_rtl28xxu' | sudo tee /etc/modprobe.d/blacklist-rtl.conf
sudo modprobe -r dvb_usb_rtl28xxu
```

### Problem: "No signal detected"

**Solution:**
1. Verify both radios are on same frequency
2. Check antenna connections
3. Reduce distance (start with <5m)
4. Increase TX gain
5. Use spectrum analyzer to verify transmission:
```bash
gqrx
# Set center frequency to 915 MHz
# You should see your signal appear when transmitting
```

### Problem: Build fails with "liquid.h not found"

**Solution:**
```bash
# Install liquid-dsp manually
cd /tmp
git clone https://github.com/jgaeddert/liquid-dsp.git
cd liquid-dsp
./bootstrap.sh
./configure
make
sudo make install
sudo ldconfig
```

### Problem: Audio issues

**Solution:**
```bash
# List audio devices
arecord -l    # Input devices
aplay -l      # Output devices

# Test microphone
arecord -d 5 test.wav
aplay test.wav

# Check PulseAudio
pavucontrol
```

### Problem: High packet loss

**Solutions:**
1. Reduce distance between nodes
2. Improve line of sight
3. Increase TX power (within legal limits)
4. Use better antennas
5. Reduce data rate
6. Check for interference:
```bash
gqrx  # Scan for other signals on your frequency
```

## Understanding the Output

### PHY Layer Test Output:
```
Device configured:
  Frequency: 915.0 MHz
  Sample Rate: 2.0 MSPS
  TX Gain: 40 dB
Generated 48000 samples for message: "Hello"
Transmitting...
Transmitted 48000 samples successfully!
```

### Receiver Output:
```
Device configured:
  Frequency: 915.0 MHz
  Sample Rate: 2.0 MSPS
  RX Gain: 40 dB
Receiving...
Signal detected! Power: -65.3 dB
Signal detected! Power: -64.8 dB
Max power observed: -64.5 dB
```

### Network Discovery Output:
```
[HELLO] Neighbor discovered: 192.168.1.2 (MAC: 0x00000002)
[OLSR] MPR selected: 192.168.1.2
[ROUTE] Route added: 192.168.1.2 via 192.168.1.2 (1 hop)
```

## Performance Monitoring

### Check signal quality:
```
> status
Node Status:
  IP: 192.168.1.1
  Neighbors: 1
  Routes: 1
  
Signal Quality:
  RSSI: -75.2 dBm
  SNR: 18.5 dB
  Packet Loss: 0.5%
  
Network Stats:
  Packets sent: 1245
  Packets received: 1238
  Packets forwarded: 0
```

## Next Steps

1. **Add third node** - Test multi-hop routing
2. **Test mobility** - Move nodes while communicating
3. **Measure latency** - Use ping-like tool
4. **Test interference** - Run near WiFi/Bluetooth
5. **Optimize parameters** - Tune for your environment

## Safety Reminders

⚠️ **Legal considerations:**
- Use ISM bands (902-928 MHz in US, 868 MHz in EU)
- Stay within power limits (1W EIRP for unlicensed)
- Don't interfere with licensed services

⚠️ **Best practices:**
- Start with low power
- Test indoors first
- Use attenuators for bench testing
- Monitor spectrum before transmitting

## Getting Help

If you encounter issues:

1. Check logs: `tail -f /var/log/manet_radio.log`
2. Enable debug mode: `--debug --verbose`
3. Test each layer independently
4. Verify hardware with external tools (gqrx, inspectrum)
5. Check the TESTING_GUIDE.md for detailed troubleshooting

## Useful Commands

```bash
# List all SDR devices
SoapySDRUtil --find

# Probe specific device
SoapySDRUtil --probe="driver=hackrf"

# Spectrum analyzer
gqrx

# Monitor RF spectrum
rtl_power -f 900M:930M:1k -i 1 -g 40 spectrum.csv

# Generate waterfall plot
rtl_power -f 915M:916M:1k -i 1 -g 40 | python plot_spectrum.py

# Test audio
arecord -f cd -d 5 test.wav && aplay test.wav

# Monitor CPU usage
top -p $(pgrep manet_radio_node)

# Check network packets
./manet_radio_node --debug --log-packets
```

## Learning Resources

### Understanding SDR:
- RTL-SDR Blog: https://www.rtl-sdr.com
- Great Scott Gadgets tutorials: https://greatscottgadgets.com/sdr/

### Signal Processing:
- liquid-dsp documentation: https://liquidsdr.org/doc/
- GNU Radio tutorials: https://wiki.gnuradio.org/

### Networking:
- OLSR RFC 3626: https://tools.ietf.org/html/rfc3626
- MANET working group: https://datatracker.ietf.org/wg/manet/

### Radio Theory:
- "Software Defined Radio for Engineers" by Travis F. Collins
- "Wireless Communications" by Andrea Goldsmith

---

**Congratulations!** You now have a working MANET radio system. Experiment, learn, and build on this foundation!
