#ifndef PHY_LAYER_HPP
#define PHY_LAYER_HPP

#include <complex>
#include <vector>
#include <memory>
#include <liquid/liquid.h>

/**
 * PHY Layer - Physical Layer Implementation
 * 
 * Responsibilities:
 * - Modulation/Demodulation using OFDM
 * - Forward Error Correction (FEC)
 * - Synchronization and frame detection
 * - SDR hardware interface
 * 
 * Technology Explanation:
 * - OFDM (Orthogonal Frequency Division Multiplexing): Divides channel into 
 *   multiple sub-carriers to combat multipath fading
 * - FEC: Adds redundancy to detect/correct transmission errors
 * - Preamble: Known sequence for synchronization and channel estimation
 */

namespace manet_radio {

// Configuration for OFDM modulation
struct OFDMConfig {
    unsigned int num_subcarriers = 64;      // Number of OFDM subcarriers
    unsigned int cyclic_prefix_len = 16;    // Guard interval length
    unsigned int taper_len = 4;             // Window tapering length
    
    // Modulation scheme: QPSK, 16QAM, 64QAM
    // QPSK = 2 bits/symbol, 16QAM = 4 bits/symbol, 64QAM = 6 bits/symbol
    modulation_scheme mod_scheme = LIQUID_MODEM_QPSK;
    
    // FEC schemes for error correction
    fec_scheme fec_inner = LIQUID_FEC_CONV_V27;     // Convolutional code
    fec_scheme fec_outer = LIQUID_FEC_RS_M8;        // Reed-Solomon code
    
    float center_frequency = 915e6;   // 915 MHz (ISM band)
    float sample_rate = 2e6;          // 2 MSPS
    float tx_gain = 40.0;             // Transmission gain (dB)
    float rx_gain = 40.0;             // Reception gain (dB)
};

class PHYLayer {
public:
    PHYLayer(const OFDMConfig& config);
    ~PHYLayer();
    
    // Initialize SDR hardware
    bool initialize_radio(const std::string& device_args = "");
    
    // Transmit a data frame
    // Input: raw bytes to transmit
    // Output: modulated IQ samples sent to radio
    bool transmit_frame(const std::vector<uint8_t>& data);
    
    // Receive and demodulate
    // Output: demodulated data bytes
    std::vector<uint8_t> receive_frame(int timeout_ms = 1000);
    
    // Get signal quality metrics
    struct SignalMetrics {
        float rssi;           // Received Signal Strength Indicator (dBm)
        float snr;            // Signal-to-Noise Ratio (dB)
        float evm;            // Error Vector Magnitude
        float frequency_offset;
    };
    SignalMetrics get_signal_metrics() const;
    
private:
    OFDMConfig config_;
    
    // liquid-dsp OFDM objects
    ofdmflexframegenprops_s tx_props_;
    ofdmflexframegen frame_generator_;
    ofdmflexframesync frame_synchronizer_;
    
    // SDR interface (will use SoapySDR)
    void* sdr_device_;  // Opaque pointer to avoid header dependency
    
    // Internal buffers
    std::vector<std::complex<float>> tx_buffer_;
    std::vector<std::complex<float>> rx_buffer_;
    
    // Frame assembly
    void assemble_frame(const std::vector<uint8_t>& payload,
                       std::vector<std::complex<float>>& samples);
    
    // Synchronization state
    bool is_synchronized_;
    SignalMetrics current_metrics_;
};

} // namespace manet_radio

#endif // PHY_LAYER_HPP
