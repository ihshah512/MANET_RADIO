cd /home/claude/manet_radio_project && cat > NETWORK_DIAGRAM.txt << 'EOF'
╔══════════════════════════════════════════════════════════════════════════════╗
║                    MANET RADIO NETWORK ARCHITECTURE                          ║
╚══════════════════════════════════════════════════════════════════════════════╝


SCENARIO: Four-Node Mesh Network with Voice Call
─────────────────────────────────────────────────────────────────────────────────

Physical Layout:
                                                
        Node A (192.168.1.1)                Node B (192.168.1.2)
        MAC: 0x00000001                     MAC: 0x00000002
        ┌──────────────┐                    ┌──────────────┐
        │   ┌────┐     │ ◄──── 500m ───────►│   ┌────┐     │
        │   │ 🎤 │     │                     │   │ 🔊 │     │
        │   └────┘     │                     │   └────┘     │
        │  [HackRF]    │                     │  [HackRF]    │
        └───────┬──────┘                     └───────┬──────┘
                │                                    │
            300m│                                    │300m
                │                                    │
                ▼                                    ▼
                        ◄──── 600m ────►
        ┌──────────────┐                    ┌──────────────┐
        │  [HackRF]    │                     │  [HackRF]    │
        │              │                     │              │
        └──────────────┘                     └──────────────┘
        Node C (192.168.1.3)                Node D (192.168.1.4)
        MAC: 0x00000003                     MAC: 0x00000004


Protocol Stack per Node:
─────────────────────────────────────────────────────────────────────────────────

┌───────────────────────────────────────────────────────────────────────────┐
│                           APPLICATION LAYER                               │
│  ┌─────────────────────────────────────────────────────────────────┐     │
│  │ Voice Application (voice_app.cpp)                               │     │
│  │ • Opus Codec: 24 kbps, 20ms frames                              │     │
│  │ • Call Signaling: Request/Accept/End                            │     │
│  │ • Jitter Buffer: 60ms                                           │     │
│  │ • Audio I/O: PortAudio                                          │     │
│  └─────────────────────────────────────────────────────────────────┘     │
└───────────────────────────────────────────────────────────────────────────┘
                                   ▲ │
                    Voice packets  │ │ Voice packets
                                   │ ▼
┌───────────────────────────────────────────────────────────────────────────┐
│                           NETWORK LAYER (L3)                              │
│  ┌─────────────────────────────────────────────────────────────────┐     │
│  │ OLSR Routing Protocol (network_layer.cpp)                       │     │
│  │                                                                  │     │
│  │ Neighbor Table:          Routing Table:                         │     │
│  │ ┌──────────┬────────┐   ┌──────┬──────────┬─────┐             │     │
│  │ │ Node     │ RSSI   │   │ Dest │ Next Hop │ Hops│             │     │
│  │ ├──────────┼────────┤   ├──────┼──────────┼─────┤             │     │
│  │ │ .1.2     │ -70dBm │   │ .1.2 │ .1.2     │  1  │             │     │
│  │ │ .1.3     │ -75dBm │   │ .1.3 │ .1.3     │  1  │             │     │
│  │ │ .1.4     │ -90dBm │   │ .1.4 │ .1.2     │  2  │◄── Multi-hop│     │
│  │ └──────────┴────────┘   └──────┴──────────┴─────┘             │     │
│  │                                                                  │     │
│  │ Control Messages:                                                │     │
│  │ • HELLO (every 2s): Neighbor discovery                          │     │
│  │ • TC (every 5s): Topology distribution                          │     │
│  │ • MPR Selection: Optimized forwarding                           │     │
│  └─────────────────────────────────────────────────────────────────┘     │
└───────────────────────────────────────────────────────────────────────────┘
                                   ▲ │
                    Data packets   │ │ Data packets
                    + MAC address  │ ▼ + MAC address
┌───────────────────────────────────────────────────────────────────────────┐
│                           MAC LAYER (L2)                                  │
│  ┌─────────────────────────────────────────────────────────────────┐     │
│  │ CSMA-CA Protocol (mac_layer.cpp)                                │     │
│  │                                                                  │     │
│  │ Channel Access:                                                  │     │
│  │                                                                  │     │
│  │  Want to transmit?                                               │     │
│  │         │                                                        │     │
│  │         ▼                                                        │     │
│  │  Is channel clear? ──No──► Random backoff ──► Check again       │     │
│  │         │ Yes                                                    │     │
│  │         ▼                                                        │     │
│  │  Transmit frame                                                  │     │
│  │         │                                                        │     │
│  │         ▼                                                        │     │
│  │  Wait for ACK ──Timeout──► Retry (up to 3x)                     │     │
│  │         │ ACK received                                           │     │
│  │         ▼                                                        │     │
│  │  Success!                                                        │     │
│  │                                                                  │     │
│  │ Frame Format:                                                    │     │
│  │ ┌────────┬─────┬─────┬─────┬─────────┬─────┐                   │     │
│  │ │Preamble│Type │Seq# │Src  │Dst      │Data │                   │     │
│  │ └────────┴─────┴─────┴─────┴─────────┴─────┘                   │     │
│  └─────────────────────────────────────────────────────────────────┘     │
└───────────────────────────────────────────────────────────────────────────┘
                                   ▲ │
                    Bit stream     │ │ Bit stream
                                   │ ▼
┌───────────────────────────────────────────────────────────────────────────┐
│                           PHY LAYER (L1)                                  │
│  ┌─────────────────────────────────────────────────────────────────┐     │
│  │ OFDM Modulation (phy_layer.cpp)                                 │     │
│  │                                                                  │     │
│  │ Transmit Path:                                                   │     │
│  │ Data bits → FEC encode → Symbol map → IFFT → Add CP → Filter    │     │
│  │                                                                  │     │
│  │ Parameters:                                                      │     │
│  │ • Subcarriers: 64                                                │     │
│  │ • Modulation: QPSK (2 bits/symbol)                              │     │
│  │ • FEC: Convolutional + Reed-Solomon                             │     │
│  │ • Sample Rate: 2 MSPS                                            │     │
│  │                                                                  │     │
│  │ Receive Path:                                                    │     │
│  │ Signal → Sync → Remove CP → FFT → Equalize → Demap → FEC decode │     │
│  │                                                                  │     │
│  │ Signal Quality:                                                  │     │
│  │ • RSSI: -75 dBm                                                  │     │
│  │ • SNR: 18 dB                                                     │     │
│  │ • EVM: -25 dB                                                    │     │
│  └─────────────────────────────────────────────────────────────────┘     │
└───────────────────────────────────────────────────────────────────────────┘
                                   ▲ │
                    IQ samples     │ │ IQ samples
                                   │ ▼
┌───────────────────────────────────────────────────────────────────────────┐
│                        HARDWARE INTERFACE                                 │
│  ┌─────────────────────────────────────────────────────────────────┐     │
│  │ SoapySDR API                                                     │     │
│  │ • Frequency: 915 MHz                                             │     │
│  │ • TX Gain: 40 dB                                                 │     │
│  │ • RX Gain: 40 dB                                                 │     │
│  └─────────────────────────────────────────────────────────────────┘     │
└───────────────────────────────────────────────────────────────────────────┘
                                   ▲ │
                    USB connection │ │ USB connection
                                   │ ▼
                            ┌──────────────┐
                            │   HackRF One │
                            │   ┌────┐     │
                            │   │ 📡 │     │
                            │   └────┘     │
                            └──────────────┘
                                   │
                            RF at 915 MHz
                                   │
                            ╔══════╧══════╗
                            ║  AIR INTERFACE  ║
                            ╚═════════════╝


Voice Call Flow: Node A → Node B
─────────────────────────────────────────────────────────────────────────────────

Step 1: Call Initiation (Node A)
─────────────────────────────────
User: "call 192.168.1.2"
  │
  ▼
Voice App creates CALL_REQUEST packet
  │
  ▼
Network Layer: Route lookup → Next hop = 192.168.1.2 (direct)
  │
  ▼
MAC Layer: Wait for clear channel → Transmit
  │
  ▼
PHY Layer: Modulate → Transmit at 915 MHz


Step 2: Call Reception (Node B)
─────────────────────────────────
PHY Layer: Receive signal → Demodulate
  │
  ▼
MAC Layer: Check destination (matches) → Send ACK
  │
  ▼
Network Layer: Packet for us → Deliver to Voice App
  │
  ▼
Voice App: CALL_REQUEST received → Alert user
  │
  ▼
User: "accept"
  │
  ▼
Voice App sends CALL_ACCEPT → Back to Node A


Step 3: Voice Transmission (Continuous)
─────────────────────────────────────────
Node A (every 20ms):
  Microphone → 960 samples @ 48kHz
       │
       ▼
  Opus Encode → ~600 bytes
       │
       ▼
  Add sequence# & timestamp
       │
       ▼
  Network packetize
       │
       ▼
  MAC transmit
       │
       ▼
  PHY modulate
       │
       ▼
  ~~~~ RF signal ~~~~
       │
       ▼
  PHY demodulate (Node B)
       │
       ▼
  MAC receive & ACK
       │
       ▼
  Network deliver
       │
       ▼
  Jitter buffer (60ms)
       │
       ▼
  Opus Decode → 960 samples
       │
       ▼
  Speaker → User hears


Timing Diagram:
─────────────────────────────────────────────────────────────────────────────────

Node A Timeline:
─────────────────
0ms    │ Capture audio (20ms frame)
20ms   │ Encode with Opus (5ms)
25ms   │ Wait for channel clear (0-10ms)
35ms   │ Transmit frame (20ms)
55ms   │ Wait for ACK (5ms)
60ms   │ ─── Next frame starts ───

Node B Timeline:
─────────────────
35ms   │ Receive signal (20ms)
55ms   │ Demodulate & decode (10ms)
65ms   │ Add to jitter buffer
125ms  │ Play audio (20ms) ◄── 60ms jitter buffer delay
145ms  │ ─── Next frame ───

Total latency: 125ms (capture to playback)


Multi-Hop Example: Node A → Node D
─────────────────────────────────────────────────────────────────────────────────

Node D is out of range of Node A, but can be reached via Node B

Routing Table at Node A:
┌──────────┬──────────┬──────┐
│ Dest     │ Next Hop │ Hops │
├──────────┼──────────┼──────┤
│ .1.2     │ .1.2     │  1   │ ◄── Direct
│ .1.3     │ .1.3     │  1   │ ◄── Direct
│ .1.4     │ .1.2     │  2   │ ◄── Via Node B
└──────────┴──────────┴──────┘

Packet Flow:
            
Node A               Node B               Node D
  │                    │                    │
  │ Packet to .1.4     │                    │
  │ Next hop: .1.2     │                    │
  │───────────────────►│                    │
  │                    │ Check: Forward?    │
  │                    │ Dest ≠ me          │
  │                    │ TTL > 0            │
  │                    │ Next hop: .1.4     │
  │                    │───────────────────►│
  │                    │                    │ Check: For me?
  │                    │                    │ Dest = .1.4 ✓
  │                    │                    │ Deliver to app
  │                    │                    │
  │◄──────────────────ACK──────────────────│
  │                    │◄─────────ACK──────│
  │                    │                    │

Each hop adds ~50ms latency
Total for 2-hop: ~200ms


OLSR Protocol Messages:
─────────────────────────────────────────────────────────────────────────────────

HELLO Message (Broadcast every 2 seconds):
┌────────────────────────────────────────┐
│ Type: HELLO                            │
│ Origin: 192.168.1.1                    │
│ Neighbors:                             │
│   - 192.168.1.2 (Bidirectional)        │
│   - 192.168.1.3 (Bidirectional)        │
│ MPR Set:                               │
│   - 192.168.1.2                        │
└────────────────────────────────────────┘

TC Message (Broadcast by MPRs every 5 seconds):
┌────────────────────────────────────────┐
│ Type: TC                               │
│ Origin: 192.168.1.2                    │
│ MPR Selectors:                         │
│   - 192.168.1.1                        │
│   - 192.168.1.4                        │
│ Topology:                              │
│   192.168.1.2 → 192.168.1.1            │
│   192.168.1.2 → 192.168.1.4            │
└────────────────────────────────────────┘


Signal Spectrum View:
─────────────────────────────────────────────────────────────────────────────────

Frequency Domain (at 915 MHz):

      Power
      (dBm)
        ▲
    -40 │     ┌───────────────────┐
        │     │  OFDM Signal      │
    -50 │    ┌┘  (2 MHz wide)     └┐
        │   ╱│                     │╲
    -60 │  ╱ │   64 subcarriers   │ ╲
        │ ╱  │                     │  ╲
    -70 │╱   │                     │   ╲
        │    │                     │    ╲
    -80 ├────┴─────────────────────┴─────╲─────►
        │                                  ╲    Frequency
      914MHz        915MHz         916MHz  ╲   (MHz)
                     ▲                      ╲
              Center Frequency           Noise floor


Time Domain (IQ Samples):

    I/Q
     ▲
  1.0│    ╱╲    ╱╲    ╱╲
     │   ╱  ╲  ╱  ╲  ╱  ╲
  0.0├──────────────────────────►
     │ ╲    ╱╲    ╱╲    ╱
 -1.0│  ╲  ╱  ╲  ╱  ╲  ╱
     │   ╲╱    ╲╱    ╲╱
     └──────────────────────── Time (μs)
        
        OFDM Symbol with Cyclic Prefix


Project Files Overview:
─────────────────────────────────────────────────────────────────────────────────

include/
  ├── phy_layer.hpp ───► OFDM, SDR interface, signal processing
  ├── mac_layer.hpp ───► CSMA-CA, channel access, frame handling
  ├── network_layer.hpp ► OLSR, routing, topology management
  └── voice_app.hpp ───► Opus codec, audio I/O, call signaling

src/
  ├── phy_layer.cpp ───► PHY implementation
  ├── mac_layer.cpp ───► MAC implementation  
  ├── network_layer.cpp ► Network implementation
  ├── voice_app.cpp ───► Voice implementation
  └── main.cpp ────────► Main application

tests/
  ├── test_phy.cpp ────► Hardware & signal tests
  ├── test_mac.cpp ────► Channel access tests
  ├── test_network.cpp ► Routing tests
  └── test_voice.cpp ──► Audio tests

docs/
  ├── QUICKSTART.md ───► Get started in 30 min
  ├── TESTING_GUIDE.md ► Comprehensive testing
  ├── ARCHITECTURE.md ─► Technical deep dive
  └── PROJECT_SUMMARY.md ► Complete overview


═══════════════════════════════════════════════════════════════════════════════
                    MANET Radio - A Complete Implementation
═══════════════════════════════════════════════════════════════════════════════
EOF
cat NETWORK_DIAGRAM.txt
Output

╔══════════════════════════════════════════════════════════════════════════════╗
║                    MANET RADIO NETWORK ARCHITECTURE                          ║
╚══════════════════════════════════════════════════════════════════════════════╝


SCENARIO: Four-Node Mesh Network with Voice Call
─────────────────────────────────────────────────────────────────────────────────

Physical Layout:
                                                
        Node A (192.168.1.1)                Node B (192.168.1.2)
        MAC: 0x00000001                     MAC: 0x00000002
        ┌──────────────┐                    ┌──────────────┐
        │   ┌────┐     │ ◄──── 500m ───────►│   ┌────┐     │
        │   │ 🎤 │     │                     │   │ 🔊 │     │
        │   └────┘     │                     │   └────┘     │
        │  [HackRF]    │                     │  [HackRF]    │
        └───────┬──────┘                     └───────┬──────┘
                │                                    │
            300m│                                    │300m
                │                                    │
                ▼                                    ▼
                        ◄──── 600m ────►
        ┌──────────────┐                    ┌──────────────┐
        │  [HackRF]    │                     │  [HackRF]    │
        │              │                     │              │
        └──────────────┘                     └──────────────┘
        Node C (192.168.1.3)                Node D (192.168.1.4)
        MAC: 0x00000003                     MAC: 0x00000004


Protocol Stack per Node:
─────────────────────────────────────────────────────────────────────────────────

┌───────────────────────────────────────────────────────────────────────────┐
│                           APPLICATION LAYER                               │
│  ┌─────────────────────────────────────────────────────────────────┐     │
│  │ Voice Application (voice_app.cpp)                               │     │
│  │ • Opus Codec: 24 kbps, 20ms frames                              │     │
│  │ • Call Signaling: Request/Accept/End                            │     │
│  │ • Jitter Buffer: 60ms                                           │     │
│  │ • Audio I/O: PortAudio                                          │     │
│  └─────────────────────────────────────────────────────────────────┘     │
└───────────────────────────────────────────────────────────────────────────┘
                                   ▲ │
                    Voice packets  │ │ Voice packets
                                   │ ▼
┌───────────────────────────────────────────────────────────────────────────┐
│                           NETWORK LAYER (L3)                              │
│  ┌─────────────────────────────────────────────────────────────────┐     │
│  │ OLSR Routing Protocol (network_layer.cpp)                       │     │
│  │                                                                  │     │
│  │ Neighbor Table:          Routing Table:                         │     │
│  │ ┌──────────┬────────┐   ┌──────┬──────────┬─────┐             │     │
│  │ │ Node     │ RSSI   │   │ Dest │ Next Hop │ Hops│             │     │
│  │ ├──────────┼────────┤   ├──────┼──────────┼─────┤             │     │
│  │ │ .1.2     │ -70dBm │   │ .1.2 │ .1.2     │  1  │             │     │
│  │ │ .1.3     │ -75dBm │   │ .1.3 │ .1.3     │  1  │             │     │
│  │ │ .1.4     │ -90dBm │   │ .1.4 │ .1.2     │  2  │◄── Multi-hop│     │
│  │ └──────────┴────────┘   └──────┴──────────┴─────┘             │     │
│  │                                                                  │     │
│  │ Control Messages:                                                │     │
│  │ • HELLO (every 2s): Neighbor discovery                          │     │
│  │ • TC (every 5s): Topology distribution                          │     │
│  │ • MPR Selection: Optimized forwarding                           │     │
│  └─────────────────────────────────────────────────────────────────┘     │
└───────────────────────────────────────────────────────────────────────────┘
                                   ▲ │
                    Data packets   │ │ Data packets
                    + MAC address  │ ▼ + MAC address
┌───────────────────────────────────────────────────────────────────────────┐
│                           MAC LAYER (L2)                                  │
│  ┌─────────────────────────────────────────────────────────────────┐     │
│  │ CSMA-CA Protocol (mac_layer.cpp)                                │     │
│  │                                                                  │     │
│  │ Channel Access:                                                  │     │
│  │                                                                  │     │
│  │  Want to transmit?                                               │     │
│  │         │                                                        │     │
│  │         ▼                                                        │     │
│  │  Is channel clear? ──No──► Random backoff ──► Check again       │     │
│  │         │ Yes                                                    │     │
│  │         ▼                                                        │     │
│  │  Transmit frame                                                  │     │
│  │         │                                                        │     │
│  │         ▼                                                        │     │
│  │  Wait for ACK ──Timeout──► Retry (up to 3x)                     │     │
│  │         │ ACK received                                           │     │
│  │         ▼                                                        │     │
│  │  Success!                                                        │     │
│  │                                                                  │     │
│  │ Frame Format:                                                    │     │
│  │ ┌────────┬─────┬─────┬─────┬─────────┬─────┐                   │     │
│  │ │Preamble│Type │Seq# │Src  │Dst      │Data │                   │     │
│  │ └────────┴─────┴─────┴─────┴─────────┴─────┘                   │     │
│  └─────────────────────────────────────────────────────────────────┘     │
└───────────────────────────────────────────────────────────────────────────┘
                                   ▲ │
                    Bit stream     │ │ Bit stream
                                   │ ▼
┌───────────────────────────────────────────────────────────────────────────┐
│                           PHY LAYER (L1)                                  │
│  ┌─────────────────────────────────────────────────────────────────┐     │
│  │ OFDM Modulation (phy_layer.cpp)                                 │     │
│  │                                                                  │     │
│  │ Transmit Path:                                                   │     │
│  │ Data bits → FEC encode → Symbol map → IFFT → Add CP → Filter    │     │
│  │                                                                  │     │
│  │ Parameters:                                                      │     │
│  │ • Subcarriers: 64                                                │     │
│  │ • Modulation: QPSK (2 bits/symbol)                              │     │
│  │ • FEC: Convolutional + Reed-Solomon                             │     │
│  │ • Sample Rate: 2 MSPS                                            │     │
│  │                                                                  │     │
│  │ Receive Path:                                                    │     │
│  │ Signal → Sync → Remove CP → FFT → Equalize → Demap → FEC decode │     │
│  │                                                                  │     │
│  │ Signal Quality:                                                  │     │
│  │ • RSSI: -75 dBm                                                  │     │
│  │ • SNR: 18 dB                                                     │     │
│  │ • EVM: -25 dB                                                    │     │
│  └─────────────────────────────────────────────────────────────────┘     │
└───────────────────────────────────────────────────────────────────────────┘
                                   ▲ │
                    IQ samples     │ │ IQ samples
                                   │ ▼
┌───────────────────────────────────────────────────────────────────────────┐
│                        HARDWARE INTERFACE                                 │
│  ┌─────────────────────────────────────────────────────────────────┐     │
│  │ SoapySDR API                                                     │     │
│  │ • Frequency: 915 MHz                                             │     │
│  │ • TX Gain: 40 dB                                                 │     │
│  │ • RX Gain: 40 dB                                                 │     │
│  └─────────────────────────────────────────────────────────────────┘     │
└───────────────────────────────────────────────────────────────────────────┘
                                   ▲ │
                    USB connection │ │ USB connection
                                   │ ▼
                            ┌──────────────┐
                            │   HackRF One │
                            │   ┌────┐     │
                            │   │ 📡 │     │
                            │   └────┘     │
                            └──────────────┘
                                   │
                            RF at 915 MHz
                                   │
                            ╔══════╧══════╗
                            ║  AIR INTERFACE  ║
                            ╚═════════════╝


Voice Call Flow: Node A → Node B
─────────────────────────────────────────────────────────────────────────────────

Step 1: Call Initiation (Node A)
─────────────────────────────────
User: "call 192.168.1.2"
  │
  ▼
Voice App creates CALL_REQUEST packet
  │
  ▼
Network Layer: Route lookup → Next hop = 192.168.1.2 (direct)
  │
  ▼
MAC Layer: Wait for clear channel → Transmit
  │
  ▼
PHY Layer: Modulate → Transmit at 915 MHz


Step 2: Call Reception (Node B)
─────────────────────────────────
PHY Layer: Receive signal → Demodulate
  │
  ▼
MAC Layer: Check destination (matches) → Send ACK
  │
  ▼
Network Layer: Packet for us → Deliver to Voice App
  │
  ▼
Voice App: CALL_REQUEST received → Alert user
  │
  ▼
User: "accept"
  │
  ▼
Voice App sends CALL_ACCEPT → Back to Node A


Step 3: Voice Transmission (Continuous)
─────────────────────────────────────────
Node A (every 20ms):
  Microphone → 960 samples @ 48kHz
       │
       ▼
  Opus Encode → ~600 bytes
       │
       ▼
  Add sequence# & timestamp
       │
       ▼
  Network packetize
       │
       ▼
  MAC transmit
       │
       ▼
  PHY modulate
       │
       ▼
  ~~~~ RF signal ~~~~
       │
       ▼
  PHY demodulate (Node B)
       │
       ▼
  MAC receive & ACK
       │
       ▼
  Network deliver
       │
       ▼
  Jitter buffer (60ms)
       │
       ▼
  Opus Decode → 960 samples
       │
       ▼
  Speaker → User hears


Timing Diagram:
─────────────────────────────────────────────────────────────────────────────────

Node A Timeline:
─────────────────
0ms    │ Capture audio (20ms frame)
20ms   │ Encode with Opus (5ms)
25ms   │ Wait for channel clear (0-10ms)
35ms   │ Transmit frame (20ms)
55ms   │ Wait for ACK (5ms)
60ms   │ ─── Next frame starts ───

Node B Timeline:
─────────────────
35ms   │ Receive signal (20ms)
55ms   │ Demodulate & decode (10ms)
65ms   │ Add to jitter buffer
125ms  │ Play audio (20ms) ◄── 60ms jitter buffer delay
145ms  │ ─── Next frame ───

Total latency: 125ms (capture to playback)


Multi-Hop Example: Node A → Node D
─────────────────────────────────────────────────────────────────────────────────

Node D is out of range of Node A, but can be reached via Node B

Routing Table at Node A:
┌──────────┬──────────┬──────┐
│ Dest     │ Next Hop │ Hops │
├──────────┼──────────┼──────┤
│ .1.2     │ .1.2     │  1   │ ◄── Direct
│ .1.3     │ .1.3     │  1   │ ◄── Direct
│ .1.4     │ .1.2     │  2   │ ◄── Via Node B
└──────────┴──────────┴──────┘

Packet Flow:
            
Node A               Node B               Node D
  │                    │                    │
  │ Packet to .1.4     │                    │
  │ Next hop: .1.2     │                    │
  │───────────────────►│                    │
  │                    │ Check: Forward?    │
  │                    │ Dest ≠ me          │
  │                    │ TTL > 0            │
  │                    │ Next hop: .1.4     │
  │                    │───────────────────►│
  │                    │                    │ Check: For me?
  │                    │                    │ Dest = .1.4 ✓
  │                    │                    │ Deliver to app
  │                    │                    │
  │◄──────────────────ACK──────────────────│
  │                    │◄─────────ACK──────│
  │                    │                    │

Each hop adds ~50ms latency
Total for 2-hop: ~200ms


OLSR Protocol Messages:
─────────────────────────────────────────────────────────────────────────────────

HELLO Message (Broadcast every 2 seconds):
┌────────────────────────────────────────┐
│ Type: HELLO                            │
│ Origin: 192.168.1.1                    │
│ Neighbors:                             │
│   - 192.168.1.2 (Bidirectional)        │
│   - 192.168.1.3 (Bidirectional)        │
│ MPR Set:                               │
│   - 192.168.1.2                        │
└────────────────────────────────────────┘

TC Message (Broadcast by MPRs every 5 seconds):
┌────────────────────────────────────────┐
│ Type: TC                               │
│ Origin: 192.168.1.2                    │
│ MPR Selectors:                         │
│   - 192.168.1.1                        │
│   - 192.168.1.4                        │
│ Topology:                              │
│   192.168.1.2 → 192.168.1.1            │
│   192.168.1.2 → 192.168.1.4            │
└────────────────────────────────────────┘


Signal Spectrum View:
─────────────────────────────────────────────────────────────────────────────────

Frequency Domain (at 915 MHz):

      Power
      (dBm)
        ▲
    -40 │     ┌───────────────────┐
        │     │  OFDM Signal      │
    -50 │    ┌┘  (2 MHz wide)     └┐
        │   ╱│                     │╲
    -60 │  ╱ │   64 subcarriers   │ ╲
        │ ╱  │                     │  ╲
    -70 │╱   │                     │   ╲
        │    │                     │    ╲
    -80 ├────┴─────────────────────┴─────╲─────►
        │                                  ╲    Frequency
      914MHz        915MHz         916MHz  ╲   (MHz)
                     ▲                      ╲
              Center Frequency           Noise floor


Time Domain (IQ Samples):

    I/Q
     ▲
  1.0│    ╱╲    ╱╲    ╱╲
     │   ╱  ╲  ╱  ╲  ╱  ╲
  0.0├──────────────────────────►
     │ ╲    ╱╲    ╱╲    ╱
 -1.0│  ╲  ╱  ╲  ╱  ╲  ╱
     │   ╲╱    ╲╱    ╲╱
     └──────────────────────── Time (μs)
        
        OFDM Symbol with Cyclic Prefix


Project Files Overview:
─────────────────────────────────────────────────────────────────────────────────

include/
  ├── phy_layer.hpp ───► OFDM, SDR interface, signal processing
  ├── mac_layer.hpp ───► CSMA-CA, channel access, frame handling
  ├── network_layer.hpp ► OLSR, routing, topology management
  └── voice_app.hpp ───► Opus codec, audio I/O, call signaling

src/
  ├── phy_layer.cpp ───► PHY implementation
  ├── mac_layer.cpp ───► MAC implementation  
  ├── network_layer.cpp ► Network implementation
  ├── voice_app.cpp ───► Voice implementation
  └── main.cpp ────────► Main application

tests/
  ├── test_phy.cpp ────► Hardware & signal tests
  ├── test_mac.cpp ────► Channel access tests
  ├── test_network.cpp ► Routing tests
  └── test_voice.cpp ──► Audio tests

docs/
  ├── QUICKSTART.md ───► Get started in 30 min
  ├── TESTING_GUIDE.md ► Comprehensive testing
  ├── ARCHITECTURE.md ─► Technical deep dive
  └── PROJECT_SUMMARY.md ► Complete overview


═══════════════════════════════════════════════════════════════════════════════
                    MANET Radio - A Complete Implementation
═══════════════════════════════════════════════════════════════════════════════
