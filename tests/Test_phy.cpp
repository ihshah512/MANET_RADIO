// Simple PHY Layer Test Program
// This allows you to test your SDR hardware and basic transmission/reception

#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>
#include <SoapySDR/Device.hpp>
#include <SoapySDR/Formats.hpp>

void print_usage(const char* prog_name) {
    std::cout << "Usage: " << prog_name << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --list-devices         List available SDR devices" << std::endl;
    std::cout << "  --mode <tx|rx>         Transmit or receive mode" << std::endl;
    std::cout << "  --device <driver>      Device driver (rtlsdr, hackrf, uhd)" << std::endl;
    std::cout << "  --frequency <Hz>       Center frequency (default: 915e6)" << std::endl;
    std::cout << "  --sample-rate <Hz>     Sample rate (default: 2e6)" << std::endl;
    std::cout << "  --gain <dB>            Gain value (default: 40)" << std::endl;
    std::cout << "  --message <text>       Message to transmit" << std::endl;
    std::cout << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  " << prog_name << " --list-devices" << std::endl;
    std::cout << "  " << prog_name << " --mode tx --device hackrf --message \"Hello\"" << std::endl;
    std::cout << "  " << prog_name << " --mode rx --device hackrf" << std::endl;
}

void list_devices() {
    std::cout << "Searching for SDR devices..." << std::endl;
    
    SoapySDR::KwargsList results = SoapySDR::Device::enumerate();
    
    if (results.empty()) {
        std::cout << "No devices found!" << std::endl;
        std::cout << "\nTroubleshooting:" << std::endl;
        std::cout << "1. Check USB connection" << std::endl;
        std::cout << "2. Check device permissions (udev rules)" << std::endl;
        std::cout << "3. Try: sudo SoapySDRUtil --find" << std::endl;
        return;
    }
    
    std::cout << "Found " << results.size() << " device(s):" << std::endl;
    
    for (size_t i = 0; i < results.size(); i++) {
        std::cout << "\n[" << i << "] " << std::endl;
        for (const auto& kv : results[i]) {
            std::cout << "  " << kv.first << " = " << kv.second << std::endl;
        }
    }
}

void generate_test_signal(std::vector<std::complex<float>>& samples, 
                          const std::string& message) {
    // Generate simple FSK-modulated test signal
    // This is a simplified version - real implementation uses OFDM
    
    float sample_rate = 2e6;
    float symbol_rate = 1000;  // 1000 symbols/second
    int samples_per_symbol = sample_rate / symbol_rate;
    
    // Convert message to bits
    std::vector<uint8_t> bits;
    for (char c : message) {
        for (int i = 7; i >= 0; i--) {
            bits.push_back((c >> i) & 1);
        }
    }
    
    // Add preamble for synchronization
    std::vector<uint8_t> preamble = {1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0};
    bits.insert(bits.begin(), preamble.begin(), preamble.end());
    
    // Generate FSK signal
    // '0' = 10 kHz offset, '1' = -10 kHz offset
    samples.clear();
    
    for (size_t i = 0; i < bits.size(); i++) {
        float freq_offset = bits[i] ? -10e3 : 10e3;
        
        for (int j = 0; j < samples_per_symbol; j++) {
            float t = (float)j / sample_rate;
            float phase = 2.0 * M_PI * freq_offset * t;
            
            // Add some amplitude shaping to reduce bandwidth
            float window = 0.5 * (1.0 - cos(2.0 * M_PI * j / samples_per_symbol));
            
            samples.push_back(std::complex<float>(
                window * cos(phase),
                window * sin(phase)
            ));
        }
    }
    
    std::cout << "Generated " << samples.size() << " samples for message: \"" 
              << message << "\"" << std::endl;
}

void transmit_mode(const std::string& device_driver,
                   double frequency,
                   double sample_rate,
                   double gain,
                   const std::string& message) {
    
    try {
        std::cout << "Initializing transmitter..." << std::endl;
        
        // Open device
        std::string args = "driver=" + device_driver;
        SoapySDR::Device* device = SoapySDR::Device::make(args);
        
        if (!device) {
            std::cerr << "Failed to open device" << std::endl;
            return;
        }
        
        // Configure device
        device->setSampleRate(SOAPY_SDR_TX, 0, sample_rate);
        device->setFrequency(SOAPY_SDR_TX, 0, frequency);
        device->setGain(SOAPY_SDR_TX, 0, gain);
        
        std::cout << "Device configured:" << std::endl;
        std::cout << "  Frequency: " << frequency / 1e6 << " MHz" << std::endl;
        std::cout << "  Sample Rate: " << sample_rate / 1e6 << " MSPS" << std::endl;
        std::cout << "  TX Gain: " << gain << " dB" << std::endl;
        
        // Generate signal
        std::vector<std::complex<float>> samples;
        generate_test_signal(samples, message);
        
        // Setup stream
        SoapySDR::Stream* tx_stream = device->setupStream(
            SOAPY_SDR_TX,
            SOAPY_SDR_CF32,
            std::vector<size_t>{0}
        );
        
        device->activateStream(tx_stream);
        
        // Transmit
        std::cout << "Transmitting..." << std::endl;
        
        void* buffs[] = {samples.data()};
        int flags = 0;
        long long time_ns = 0;
        
        int ret = device->writeStream(
            tx_stream,
            buffs,
            samples.size(),
            flags,
            time_ns,
            1000000  // 1 second timeout
        );
        
        if (ret < 0) {
            std::cerr << "Write stream error: " << ret << std::endl;
        } else {
            std::cout << "Transmitted " << ret << " samples successfully!" << std::endl;
        }
        
        // Cleanup
        device->deactivateStream(tx_stream);
        device->closeStream(tx_stream);
        SoapySDR::Device::unmake(device);
        
    } catch (const std::exception& e) {
        std::cerr << "Transmit error: " << e.what() << std::endl;
    }
}

void receive_mode(const std::string& device_driver,
                  double frequency,
                  double sample_rate,
                  double gain) {
    
    try {
        std::cout << "Initializing receiver..." << std::endl;
        
        // Open device
        std::string args = "driver=" + device_driver;
        SoapySDR::Device* device = SoapySDR::Device::make(args);
        
        if (!device) {
            std::cerr << "Failed to open device" << std::endl;
            return;
        }
        
        // Configure device
        device->setSampleRate(SOAPY_SDR_RX, 0, sample_rate);
        device->setFrequency(SOAPY_SDR_RX, 0, frequency);
        device->setGain(SOAPY_SDR_RX, 0, gain);
        
        std::cout << "Device configured:" << std::endl;
        std::cout << "  Frequency: " << frequency / 1e6 << " MHz" << std::endl;
        std::cout << "  Sample Rate: " << sample_rate / 1e6 << " MSPS" << std::endl;
        std::cout << "  RX Gain: " << gain << " dB" << std::endl;
        
        // Setup stream
        SoapySDR::Stream* rx_stream = device->setupStream(
            SOAPY_SDR_RX,
            SOAPY_SDR_CF32,
            std::vector<size_t>{0}
        );
        
        device->activateStream(rx_stream);
        
        // Receive
        std::cout << "Receiving... (Press Ctrl+C to stop)" << std::endl;
        
        std::vector<std::complex<float>> buffer(1024);
        void* buffs[] = {buffer.data()};
        
        int flags = 0;
        long long time_ns = 0;
        
        float max_power = 0;
        
        for (int i = 0; i < 1000; i++) {  // Receive for ~1 second
            int ret = device->readStream(
                rx_stream,
                buffs,
                buffer.size(),
                flags,
                time_ns,
                100000  // 100ms timeout
            );
            
            if (ret > 0) {
                // Calculate power
                float power = 0;
                for (int j = 0; j < ret; j++) {
                    power += std::norm(buffer[j]);
                }
                power /= ret;
                
                if (power > max_power) {
                    max_power = power;
                }
                
                // Simple signal detection
                if (power > 0.01) {  // Threshold
                    std::cout << "Signal detected! Power: " << 10*log10(power) 
                              << " dB" << std::endl;
                }
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        
        std::cout << "\nMax power observed: " << 10*log10(max_power) << " dB" << std::endl;
        
        // Cleanup
        device->deactivateStream(rx_stream);
        device->closeStream(rx_stream);
        SoapySDR::Device::unmake(device);
        
    } catch (const std::exception& e) {
        std::cerr << "Receive error: " << e.what() << std::endl;
    }
}

int main(int argc, char* argv[]) {
    // Default parameters
    std::string mode = "";
    std::string device = "hackrf";
    double frequency = 915e6;
    double sample_rate = 2e6;
    double gain = 40.0;
    std::string message = "Hello World";
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "--list-devices") {
            list_devices();
            return 0;
        }
        else if (arg == "--mode" && i+1 < argc) {
            mode = argv[++i];
        }
        else if (arg == "--device" && i+1 < argc) {
            device = argv[++i];
        }
        else if (arg == "--frequency" && i+1 < argc) {
            frequency = std::stod(argv[++i]);
        }
        else if (arg == "--sample-rate" && i+1 < argc) {
            sample_rate = std::stod(argv[++i]);
        }
        else if (arg == "--gain" && i+1 < argc) {
            gain = std::stod(argv[++i]);
        }
        else if (arg == "--message" && i+1 < argc) {
            message = argv[++i];
        }
        else if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        }
    }
    
    std::cout << "========================================" << std::endl;
    std::cout << "   MANET Radio PHY Layer Test" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;
    
    if (mode == "tx") {
        transmit_mode(device, frequency, sample_rate, gain, message);
    }
    else if (mode == "rx") {
        receive_mode(device, frequency, sample_rate, gain);
    }
    else {
        std::cerr << "Error: Must specify --mode tx or --mode rx" << std::endl;
        std::cout << "Use --help for usage information" << std::endl;
        return 1;
    }
    
    return 0;
}
