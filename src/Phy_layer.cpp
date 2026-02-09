// Simplified PHY Layer Implementation Example
// This demonstrates the core concepts without full complexity

#include "phy_layer.hpp"
#include <iostream>
#include <cstring>
#include <SoapySDR/Device.hpp>
#include <SoapySDR/Formats.hpp>

namespace manet_radio {

PHYLayer::PHYLayer(const OFDMConfig& config) 
    : config_(config),
      frame_generator_(nullptr),
      frame_synchronizer_(nullptr),
      sdr_device_(nullptr),
      is_synchronized_(false) {
    
    // Initialize OFDM frame generator properties
    ofdmflexframegenprops_init_default(&tx_props_);
    tx_props_.check = LIQUID_CRC_32;          // CRC-32 for error detection
    tx_props_.fec0 = config.fec_inner;        // Inner FEC
    tx_props_.fec1 = config.fec_outer;        // Outer FEC
    tx_props_.mod_scheme = config.mod_scheme; // Modulation
    
    // Create OFDM frame generator
    // Parameters: num_subcarriers, cyclic_prefix, taper_length, subcarrier_map, properties
    frame_generator_ = ofdmflexframegen_create(
        config.num_subcarriers,
        config.cyclic_prefix_len,
        config.taper_len,
        nullptr,  // Use default subcarrier allocation
        &tx_props_
    );
    
    // Create OFDM frame synchronizer
    // This will be called when a frame is detected and decoded
    frame_synchronizer_ = ofdmflexframesync_create(
        config.num_subcarriers,
        config.cyclic_prefix_len,
        config.taper_len,
        nullptr,  // Use default subcarrier allocation
        [](unsigned char* header,
           int header_valid,
           unsigned char* payload,
           unsigned int payload_len,
           int payload_valid,
           framesyncstats_s stats,
           void* userdata) -> int {
            
            PHYLayer* phy = static_cast<PHYLayer*>(userdata);
            
            if (payload_valid) {
                std::cout << "Frame received! Length: " << payload_len << " bytes" << std::endl;
                std::cout << "  RSSI: " << stats.rssi << " dB" << std::endl;
                std::cout << "  EVM: " << stats.evm << " dB" << std::endl;
                
                // Store received data
                // In real implementation, pass to upper layers
            }
            
            return 0;
        },
        this  // User data passed to callback
    );
}

PHYLayer::~PHYLayer() {
    if (frame_generator_) {
        ofdmflexframegen_destroy(frame_generator_);
    }
    if (frame_synchronizer_) {
        ofdmflexframesync_destroy(frame_synchronizer_);
    }
    if (sdr_device_) {
        SoapySDR::Device* device = static_cast<SoapySDR::Device*>(sdr_device_);
        SoapySDR::Device::unmake(device);
    }
}

bool PHYLayer::initialize_radio(const std::string& device_args) {
    try {
        // Create SDR device
        // Examples: "driver=hackrf", "driver=rtlsdr", "driver=uhd"
        SoapySDR::Device* device = SoapySDR::Device::make(device_args);
        
        if (!device) {
            std::cerr << "Failed to create SDR device" << std::endl;
            return false;
        }
        
        sdr_device_ = device;
        
        // Configure sample rate
        device->setSampleRate(SOAPY_SDR_TX, 0, config_.sample_rate);
        device->setSampleRate(SOAPY_SDR_RX, 0, config_.sample_rate);
        
        // Configure center frequency
        device->setFrequency(SOAPY_SDR_TX, 0, config_.center_frequency);
        device->setFrequency(SOAPY_SDR_RX, 0, config_.center_frequency);
        
        // Configure gains
        device->setGain(SOAPY_SDR_TX, 0, config_.tx_gain);
        device->setGain(SOAPY_SDR_RX, 0, config_.rx_gain);
        
        std::cout << "Radio initialized:" << std::endl;
        std::cout << "  Frequency: " << config_.center_frequency / 1e6 << " MHz" << std::endl;
        std::cout << "  Sample Rate: " << config_.sample_rate / 1e6 << " MSPS" << std::endl;
        std::cout << "  TX Gain: " << config_.tx_gain << " dB" << std::endl;
        std::cout << "  RX Gain: " << config_.rx_gain << " dB" << std::endl;
        
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "Radio initialization error: " << e.what() << std::endl;
        return false;
    }
}

bool PHYLayer::transmit_frame(const std::vector<uint8_t>& data) {
    if (!sdr_device_) {
        std::cerr << "Radio not initialized" << std::endl;
        return false;
    }
    
    // Prepare header (can include metadata)
    unsigned char header[8] = {0};
    header[0] = 0x01;  // Protocol version
    
    // Assemble OFDM frame
    ofdmflexframegen_assemble(
        frame_generator_,
        header,
        const_cast<unsigned char*>(data.data()),
        data.size()
    );
    
    // Generate samples
    tx_buffer_.clear();
    int last_symbol = 0;
    
    while (!last_symbol) {
        std::complex<float> sample;
        last_symbol = ofdmflexframegen_write(
            frame_generator_,
            reinterpret_cast<liquid_float_complex*>(&sample),
            1
        );
        tx_buffer_.push_back(sample);
    }
    
    std::cout << "Generated " << tx_buffer_.size() << " samples" << std::endl;
    
    // Transmit via SDR
    try {
        SoapySDR::Device* device = static_cast<SoapySDR::Device*>(sdr_device_);
        
        // Setup TX stream
        SoapySDR::Stream* tx_stream = device->setupStream(
            SOAPY_SDR_TX,
            SOAPY_SDR_CF32,
            std::vector<size_t>{0}
        );
        
        device->activateStream(tx_stream);
        
        // Write samples
        void* buffs[] = {tx_buffer_.data()};
        int flags = 0;
        long long time_ns = 0;
        
        int ret = device->writeStream(
            tx_stream,
            buffs,
            tx_buffer_.size(),
            flags,
            time_ns,
            100000  // 100ms timeout
        );
        
        if (ret < 0) {
            std::cerr << "Write stream error: " << ret << std::endl;
        }
        
        device->deactivateStream(tx_stream);
        device->closeStream(tx_stream);
        
        std::cout << "Transmitted " << ret << " samples" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "Transmission error: " << e.what() << std::endl;
        return false;
    }
}

std::vector<uint8_t> PHYLayer::receive_frame(int timeout_ms) {
    std::vector<uint8_t> received_data;
    
    if (!sdr_device_) {
        std::cerr << "Radio not initialized" << std::endl;
        return received_data;
    }
    
    try {
        SoapySDR::Device* device = static_cast<SoapySDR::Device*>(sdr_device_);
        
        // Setup RX stream
        SoapySDR::Stream* rx_stream = device->setupStream(
            SOAPY_SDR_RX,
            SOAPY_SDR_CF32,
            std::vector<size_t>{0}
        );
        
        device->activateStream(rx_stream);
        
        // Allocate buffer
        std::vector<std::complex<float>> buffer(1024);
        void* buffs[] = {buffer.data()};
        
        int flags = 0;
        long long time_ns = 0;
        
        // Read samples and process
        auto start_time = std::chrono::steady_clock::now();
        
        while (true) {
            int ret = device->readStream(
                rx_stream,
                buffs,
                buffer.size(),
                flags,
                time_ns,
                100000  // 100ms timeout
            );
            
            if (ret > 0) {
                // Feed samples to frame synchronizer
                for (int i = 0; i < ret; i++) {
                    ofdmflexframesync_execute(
                        frame_synchronizer_,
                        reinterpret_cast<liquid_float_complex*>(&buffer[i]),
                        1
                    );
                }
            }
            
            // Check timeout
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                now - start_time
            ).count();
            
            if (elapsed > timeout_ms) {
                break;
            }
        }
        
        device->deactivateStream(rx_stream);
        device->closeStream(rx_stream);
        
    } catch (const std::exception& e) {
        std::cerr << "Reception error: " << e.what() << std::endl;
    }
    
    return received_data;
}

PHYLayer::SignalMetrics PHYLayer::get_signal_metrics() const {
    return current_metrics_;
}

} // namespace manet_radio
