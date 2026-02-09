#ifndef VOICE_APP_HPP
#define VOICE_APP_HPP

#include <cstdint>
#include <vector>
#include <queue>
#include <functional>
#include <atomic>
#include <opus/opus.h>
#include <portaudio.h>

/**
 * Voice Application Layer
 * 
 * Responsibilities:
 * - Capture audio from microphone
 * - Compress audio using Opus codec
 * - Packetize and transmit voice data
 * - Receive, decode, and playback audio
 * - Manage call state and signaling
 * 
 * Technology Explanation:
 * - Opus Codec: Modern, low-latency audio codec (6-510 kbps)
 * - PortAudio: Cross-platform audio I/O library
 * - Jitter Buffer: Compensates for variable packet arrival times
 * - RTP-like Packetization: Voice over IP packet structure
 * - VAD (Voice Activity Detection): Reduces bandwidth when silent
 */

namespace manet_radio {

// Voice packet header
struct VoiceHeader {
    uint8_t version;
    uint8_t packet_type;       // Voice data, call request, call accept, etc.
    uint16_t sequence_number;
    uint32_t timestamp;        // Sample timestamp
    uint32_t ssrc;             // Synchronization source identifier
    uint16_t payload_length;
} __attribute__((packed));

// Voice packet types
enum VoicePacketType : uint8_t {
    VOICE_DATA = 0x01,
    CALL_REQUEST = 0x02,
    CALL_ACCEPT = 0x03,
    CALL_REJECT = 0x04,
    CALL_END = 0x05,
    CALL_BUSY = 0x06
};

// Voice packet
struct VoicePacket {
    VoiceHeader header;
    std::vector<uint8_t> payload;  // Opus-encoded audio
    
    std::vector<uint8_t> serialize() const;
    static VoicePacket deserialize(const std::vector<uint8_t>& data);
};

// Audio configuration
struct AudioConfig {
    int sample_rate = 48000;           // Hz (Opus native: 48kHz)
    int channels = 1;                  // Mono
    int frame_size = 960;              // Samples (20ms at 48kHz)
    int bitrate = 24000;               // 24 kbps
    
    // Opus application type
    // VOIP: optimized for speech
    // AUDIO: optimized for music
    // RESTRICTED_LOWDELAY: lowest latency
    int application = OPUS_APPLICATION_VOIP;
    
    // Audio device selection
    int input_device_id = -1;          // -1 for default
    int output_device_id = -1;
    
    // Jitter buffer
    int jitter_buffer_ms = 60;         // Milliseconds
    
    // Voice Activity Detection
    bool enable_vad = true;
    float vad_threshold = 0.01;        // Energy threshold
};

// Call state
enum CallState {
    CALL_IDLE,
    CALL_REQUESTING,
    CALL_RINGING,
    CALL_ACTIVE,
    CALL_ENDING
};

class VoiceApplication {
public:
    VoiceApplication(const AudioConfig& config);
    ~VoiceApplication();
    
    // Initialize audio system
    bool initialize();
    void shutdown();
    
    // Call management
    bool initiate_call(uint32_t dest_ip);
    bool accept_call();
    bool reject_call();
    bool end_call();
    
    // Get current call state
    CallState get_call_state() const;
    uint32_t get_active_peer() const;
    
    // Register callbacks
    using IncomingCallCallback = std::function<void(uint32_t caller_ip)>;
    using CallEndedCallback = std::function<void()>;
    using ErrorCallback = std::function<void(const std::string& error)>;
    
    void set_incoming_call_callback(IncomingCallCallback callback);
    void set_call_ended_callback(CallEndedCallback callback);
    void set_error_callback(ErrorCallback callback);
    
    // Audio statistics
    struct AudioStats {
        uint64_t packets_sent;
        uint64_t packets_received;
        uint64_t packets_lost;
        float average_jitter_ms;
        float average_latency_ms;
        float current_bitrate;
        bool vad_active;
    };
    AudioStats get_statistics() const;
    
    // List available audio devices
    static std::vector<std::string> list_input_devices();
    static std::vector<std::string> list_output_devices();
    
private:
    AudioConfig config_;
    std::atomic<CallState> call_state_;
    uint32_t active_peer_ip_;
    
    // Opus encoder/decoder
    OpusEncoder* encoder_;
    OpusDecoder* decoder_;
    
    // PortAudio streams
    PaStream* input_stream_;
    PaStream* output_stream_;
    
    // Audio buffers
    std::queue<std::vector<int16_t>> capture_queue_;
    std::queue<VoicePacket> playback_queue_;  // Jitter buffer
    std::mutex capture_mutex_;
    std::mutex playback_mutex_;
    
    // Packet sequencing
    uint16_t send_sequence_;
    uint16_t expected_sequence_;
    uint32_t send_timestamp_;
    
    // Statistics
    AudioStats stats_;
    
    // Callbacks
    IncomingCallCallback incoming_call_callback_;
    CallEndedCallback call_ended_callback_;
    ErrorCallback error_callback_;
    
    // Audio processing
    static int audio_capture_callback(const void* input_buffer,
                                     void* output_buffer,
                                     unsigned long frames_per_buffer,
                                     const PaStreamCallbackTimeInfo* time_info,
                                     PaStreamCallbackFlags status_flags,
                                     void* user_data);
    
    static int audio_playback_callback(const void* input_buffer,
                                      void* output_buffer,
                                      unsigned long frames_per_buffer,
                                      const PaStreamCallbackTimeInfo* time_info,
                                      PaStreamCallbackFlags status_flags,
                                      void* user_data);
    
    // Voice processing
    void encode_and_send_audio(const std::vector<int16_t>& audio_samples);
    void receive_and_decode_audio(const VoicePacket& packet);
    
    // VAD (Voice Activity Detection)
    bool detect_voice_activity(const std::vector<int16_t>& audio_samples);
    
    // Jitter buffer management
    void add_to_jitter_buffer(const VoicePacket& packet);
    VoicePacket get_from_jitter_buffer();
    
    // Call signaling
    void send_call_request(uint32_t dest_ip);
    void send_call_accept(uint32_t dest_ip);
    void send_call_reject(uint32_t dest_ip);
    void send_call_end(uint32_t dest_ip);
    
    void handle_call_request(uint32_t source_ip);
    void handle_call_accept(uint32_t source_ip);
    void handle_call_reject(uint32_t source_ip);
    void handle_call_end(uint32_t source_ip);
    
    // Background threads
    void transmit_thread();
    void receive_thread();
};

} // namespace manet_radio

#endif // VOICE_APP_HPP
