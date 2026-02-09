# MANET Radio Architecture Deep Dive

## System Architecture Overview

```
┌─────────────────────────────────────────────────────────────┐
│                    Application Layer                         │
│  ┌─────────────────────────────────────────────────────┐    │
│  │   Voice Application (Opus Codec, Audio I/O)         │    │
│  │   - Call signaling                                   │    │
│  │   - Audio encoding/decoding                          │    │
│  │   - Jitter buffering                                 │    │
│  └─────────────────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────────┘
                            ▼
┌─────────────────────────────────────────────────────────────┐
│                    Network Layer                             │
│  ┌─────────────────────────────────────────────────────┐    │
│  │   OLSR Routing Protocol                              │    │
│  │   - Neighbor discovery (HELLO messages)              │    │
│  │   - Topology distribution (TC messages)              │    │
│  │   - MPR selection and route calculation              │    │
│  │   - Multi-hop packet forwarding                      │    │
│  └─────────────────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────────┘
                            ▼
┌─────────────────────────────────────────────────────────────┐
│                     MAC Layer                                │
│  ┌─────────────────────────────────────────────────────┐    │
│  │   CSMA-CA / TDMA                                     │    │
│  │   - Carrier sensing                                  │    │
│  │   - Collision avoidance                              │    │
│  │   - Frame addressing and sequencing                  │    │
│  │   - ACK mechanism                                    │    │
│  └─────────────────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────────┘
                            ▼
┌─────────────────────────────────────────────────────────────┐
│                     PHY Layer                                │
│  ┌─────────────────────────────────────────────────────┐    │
│  │   OFDM Modulation / SDR Interface                    │    │
│  │   - Modulation (QPSK/16QAM/64QAM)                   │    │
│  │   - Forward Error Correction                         │    │
│  │   - Synchronization and frame detection              │    │
│  │   - SDR hardware control (SoapySDR)                  │    │
│  └─────────────────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────────┘
                            ▼
                   [Radio Hardware]
                   RTL-SDR / HackRF / USRP
```

## Technology Explanations

### 1. Physical Layer (PHY) Technologies

#### OFDM (Orthogonal Frequency Division Multiplexing)
**What it is:** A modulation technique that divides the channel into many narrow subcarriers.

**Why we use it:**
- **Multipath resistance:** Radio signals bounce off buildings, creating multiple delayed copies. OFDM handles this gracefully.
- **Frequency selective fading:** Some frequencies may be blocked by obstacles. OFDM spreads data across many frequencies.
- **High spectral efficiency:** Packs more data into the same bandwidth.

**How it works:**
1. Serial data is converted to parallel streams
2. Each stream modulates a separate subcarrier
3. Inverse FFT combines all subcarriers
4. Cyclic prefix is added (guard interval)
5. Signal is transmitted

**Real-world example:** WiFi (802.11a/g/n/ac) and 4G LTE use OFDM.

#### Modulation Schemes
**QPSK (Quadrature Phase Shift Keying):**
- 2 bits per symbol
- Robust, good for poor signal conditions
- Lower data rate

**16-QAM (Quadrature Amplitude Modulation):**
- 4 bits per symbol
- Moderate robustness
- 2x data rate of QPSK

**64-QAM:**
- 6 bits per symbol
- Requires good signal quality
- 3x data rate of QPSK

**Trade-off:** Higher data rate requires better signal quality (higher SNR).

#### Forward Error Correction (FEC)
**Purpose:** Add redundancy to detect and correct transmission errors.

**Convolutional Codes:**
- Encode data continuously
- Good for correcting random bit errors
- Used as inner code in our system

**Reed-Solomon Codes:**
- Block-based encoding
- Excellent for correcting burst errors
- Used as outer code (concatenated with convolutional)

**Real-world example:** CDs and DVDs use Reed-Solomon codes to correct scratches.

#### SDR (Software Defined Radio)
**Traditional Radio:** Fixed hardware circuits for specific frequencies/modulations.
**SDR:** General-purpose hardware + software that defines radio behavior.

**Advantages:**
- Flexible: Change frequency, modulation, bandwidth in software
- Upgradable: Fix bugs, add features via software updates
- Cost-effective: One hardware platform, many applications

**SoapySDR:** Hardware abstraction layer
- Provides unified API for different SDR hardware
- Write once, run on RTL-SDR, HackRF, USRP, etc.

### 2. MAC Layer Technologies

#### CSMA-CA (Carrier Sense Multiple Access with Collision Avoidance)

**The Problem:** Multiple radios share one channel. How do we prevent collisions?

**Solution:**
1. **Listen before talk:** Check if channel is busy
2. **Random backoff:** If busy, wait a random time
3. **ACK mechanism:** Confirm reception
4. **Retry:** Retransmit if no ACK received

**CSMA-CA Process:**
```
Node wants to transmit
    ↓
Is channel clear? (carrier sense)
    ↓ No → Random backoff → Check again
    ↓ Yes
Transmit frame
    ↓
Wait for ACK
    ↓
ACK received? → Success
    ↓ No
Retry (up to max_retries)
```

**Real-world example:** WiFi uses CSMA-CA (802.11 DCF).

#### TDMA (Time Division Multiple Access)
**Alternative approach:** Divide time into slots, assign slots to nodes.

**Advantages:**
- Predictable: No collisions
- Fair: Equal time for all nodes
- Low latency: Known transmission time

**Disadvantages:**
- Requires synchronization
- Less flexible with mobile nodes
- Unused slots waste bandwidth

**Real-world example:** GSM cellular networks use TDMA.

#### MAC Frame Structure
```
┌──────────┬──────────┬─────────┬──────────┬─────────┬──────────┐
│ Preamble │  Header  │ Src MAC │ Dst MAC  │ Payload │   CRC    │
│  (sync)  │ (type,   │         │          │         │ (error   │
│          │  seq#)   │         │          │         │  check)  │
└──────────┴──────────┴─────────┴──────────┴─────────┴──────────┘
```

### 3. Network Layer Technologies

#### OLSR (Optimized Link State Routing)
**Category:** Proactive routing protocol (maintains routes continuously)

**Key Concepts:**

**1. Neighbor Discovery (HELLO messages):**
- Each node periodically broadcasts HELLO
- Announces its neighbors
- Establishes bidirectional links

**2. Topology Distribution (TC messages):**
- Selected nodes broadcast network topology
- Only MPRs forward these broadcasts
- Reduces overhead in dense networks

**3. MPR (Multipoint Relay) Selection:**
**Problem:** Broadcasting to all nodes causes "broadcast storm"
**Solution:** Select subset of neighbors (MPRs) to forward broadcasts

**MPR Selection Algorithm:**
1. Find all 2-hop neighbors
2. Select 1-hop neighbors that cover all 2-hop neighbors
3. Minimize the MPR set size

**Example:**
```
Network topology:
    A --- B --- D
      \   |
        \ |
          C

Node A's view:
- 1-hop neighbors: B, C
- 2-hop neighbors: D (via B)
- MPR selection: B (covers D)
- C is not selected as MPR
```

**4. Route Calculation:**
- Each node builds complete network view from TC messages
- Runs Dijkstra's shortest path algorithm
- Maintains routing table: destination → next hop

**Why OLSR for MANET:**
- Proactive: Routes ready immediately
- Efficient: MPR reduces overhead
- Scalable: Works with hundreds of nodes
- Battle-tested: Used in military communications

**Alternatives:**
- **AODV (Ad-hoc On-Demand Distance Vector):** Reactive, finds routes on demand
- **DSR (Dynamic Source Routing):** Source specifies entire route
- **BATMAN:** Simpler, used in community mesh networks

### 4. Application Layer Technologies

#### Opus Codec
**What:** Modern audio codec optimized for internet transmission

**Features:**
- **Low latency:** 5-66.5 ms algorithmic delay
- **Bitrate range:** 6-510 kbps (we use ~24 kbps for voice)
- **Packet loss resilience:** Forward Error Correction built-in
- **Bandwidth adaptation:** Adjusts quality based on available bandwidth

**How it works:**
1. **SILK:** Speech codec (low frequencies)
2. **CELT:** General audio codec (high frequencies)
3. Hybrid: Combines both for optimal quality

**Compared to alternatives:**
- **AMR (GSM):** Older, lower quality
- **Speex:** Predecessor to Opus
- **G.711:** Uncompressed, high bandwidth
- **Opus:** Best quality at all bitrates

#### Audio Processing Pipeline
```
Microphone → Capture Buffer → Opus Encode → Packetize → Network
                                                              ↓
Speaker ← Playback Buffer ← Opus Decode ← Jitter Buffer ← Network
```

**Jitter Buffer:**
**Problem:** Packets arrive at varying times due to network delays
**Solution:** Buffer packets and play them at constant rate

**Simplified algorithm:**
1. Receive packet, add to buffer
2. Sort by sequence number
3. Wait for buffer to fill (e.g., 60ms)
4. Play oldest packet
5. Handle missing packets (interpolate or use FEC)

#### Voice Activity Detection (VAD)
**Purpose:** Detect when user is speaking vs. silent

**Benefits:**
- Save bandwidth (don't transmit silence)
- Reduce battery usage
- Lower network congestion

**Simple VAD algorithm:**
```cpp
bool is_speech(audio_frame) {
    energy = compute_energy(audio_frame);
    return energy > threshold;
}
```

**Advanced VAD:**
- Spectral analysis
- Machine learning classifiers
- Adapt to background noise

### 5. Signal Processing Concepts

#### IQ Samples (Complex Baseband)
**Q:** Why do radios use complex numbers?

**A:** Real radios transmit at high frequencies (e.g., 915 MHz). Software processes at baseband (near 0 Hz).

**IQ representation:**
- **I (In-phase):** cos(ωt) component
- **Q (Quadrature):** sin(ωt) component
- **Complex:** sample = I + jQ

**Advantages:**
- Represents amplitude AND phase
- Negative frequencies distinguishable
- Simpler frequency shifting

#### Sample Rate
**Nyquist Theorem:** Must sample at >2x highest frequency

**Example:**
- Signal bandwidth: 1 MHz
- Minimum sample rate: 2 MSPS (Mega Samples Per Second)
- Practical: Use 2x minimum (4 MSPS) for anti-aliasing filter

**Our choice:** 2 MSPS
- Provides 2 MHz bandwidth
- Manageable computational load
- Sufficient for voice application

#### Frequency Selection

**ISM Bands (Unlicensed):**
- **902-928 MHz (US):** Good range, moderate penetration
- **2.4 GHz:** Worldwide, crowded (WiFi, Bluetooth)
- **5.8 GHz:** High bandwidth, limited range

**Our choice: 915 MHz**
- Legal in US without license
- Good balance of range and antenna size
- Less crowded than 2.4 GHz

**Range equation:**
```
Range ∝ √(TX_power / frequency²)
```
Lower frequency = Better range

## Data Flow Example: Voice Call

### Transmit Path
```
User speaks into microphone
    ↓
[PortAudio captures 20ms of audio (960 samples @ 48kHz)]
    ↓
[Opus encoder compresses to ~600 bytes]
    ↓
[Voice App creates packet with header + payload]
    ↓
[Network Layer adds routing header (source IP, dest IP, TTL)]
    ↓
[Network Layer looks up next hop in routing table]
    ↓
[MAC Layer adds MAC header (source MAC, dest MAC, sequence#)]
    ↓
[MAC Layer performs CSMA: waits for clear channel]
    ↓
[PHY Layer adds FEC and modulates with OFDM]
    ↓
[IQ samples generated (~1000 complex samples)]
    ↓
[SoapySDR writes to radio hardware]
    ↓
[Radio transmits RF signal at 915 MHz]
```

### Receive Path
```
[Radio receives RF signal at 915 MHz]
    ↓
[SoapySDR reads IQ samples from hardware]
    ↓
[PHY Layer synchronizes and demodulates OFDM]
    ↓
[PHY Layer applies FEC to correct errors]
    ↓
[MAC Layer checks CRC and destination address]
    ↓
[MAC Layer sends ACK if frame valid]
    ↓
[Network Layer checks if packet is for this node or forward]
    ↓
[Voice App receives compressed audio packet]
    ↓
[Jitter buffer sorts and delays packet]
    ↓
[Opus decoder decompresses to audio samples]
    ↓
[PortAudio plays through speaker]
    ↓
User hears sound
```

## Performance Considerations

### Latency Budget (Target: <200ms end-to-end)
- Microphone capture: 20 ms
- Opus encoding: 5 ms
- MAC layer queuing: 10 ms
- PHY transmission: 20 ms
- Network propagation: 1 ms per hop
- Jitter buffer: 60 ms
- Opus decoding: 5 ms
- Speaker playback: 20 ms
- **Total:** ~141 ms (single hop)

### Throughput Analysis
**Available RF bandwidth:** 2 MHz
**Modulation:** QPSK (2 bits/symbol)
**Raw data rate:** 2 MHz × 2 = 4 Mbps
**After overhead:**
- OFDM overhead: -25%
- FEC: -50%
- MAC overhead: -20%
- Network overhead: -10%
**Net throughput:** ~300 kbps

**Voice requirements:** 24 kbps
**Margin:** 12.5x (supports 12 simultaneous calls or other traffic)

### Range Estimation
**Friis Transmission Equation:**
```
Received_power = Transmitted_power + Tx_gain + Rx_gain - Path_loss
Path_loss = 20log₁₀(distance) + 20log₁₀(frequency) + 20log₁₀(4π/c)
```

**Example at 915 MHz:**
- TX power: 20 dBm (100 mW)
- Antenna gain: 3 dBi (each)
- Sensitivity: -95 dBm
- **Link budget:** 121 dB
- **Range (line of sight):** ~1-2 km
- **Range (urban):** ~200-500 m

## Security Considerations

### Current Implementation
- **No encryption:** Data transmitted in clear
- **No authentication:** Anyone can join network
- **No integrity:** Packets can be modified

### Recommended Additions
1. **AES encryption:** Encrypt payload at Network Layer
2. **Message Authentication Codes (MAC):** Detect tampering
3. **Key exchange:** Secure key distribution (Diffie-Hellman)
4. **Node authentication:** Verify node identity

## Scalability

### Network Size Limits
**OLSR overhead:**
- HELLO: N × 2s = N/2 packets/second
- TC: M × 5s = M/5 packets/second (M = MPR count)
- **For 100 nodes:** ~60 control packets/second (~5 kbps)

**Practical limits:**
- Tested: 200-300 nodes
- Theoretical: 1000+ nodes
- Bottleneck: Routing table computation (Dijkstra)

### Geographic Coverage
**Single hop:** ~500m
**Multi-hop:** Can extend infinitely, but:
- Each hop adds latency (~50ms)
- Packet loss compounds
- Routing overhead increases

**Practical:** 3-5 hops for voice (~150ms added latency)

---

## Next Steps: Building Your System

1. **Start with loopback testing** (single radio)
2. **Progress to two-radio link** (single hop)
3. **Add third radio** (multi-hop routing)
4. **Test voice calls** (end-to-end application)
5. **Optimize and measure** (performance tuning)

The beauty of this architecture is modularity - you can test and debug each layer independently!
