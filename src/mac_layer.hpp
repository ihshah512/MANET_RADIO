#ifndef MAC_LAYER_HPP
#define MAC_LAYER_HPP

#include <cstdint>
#include <vector>
#include <queue>
#include <chrono>
#include <functional>
#include <mutex>

/**
 * MAC Layer - Medium Access Control
 * 
 * Responsibilities:
 * - Coordinate channel access between multiple nodes
 * - Avoid collisions using CSMA-CA (Carrier Sense Multiple Access with Collision Avoidance)
 * - Optional TDMA (Time Division Multiple Access) for scheduled transmission
 * - Frame formatting and addressing
 * 
 * Technology Explanation:
 * - CSMA-CA: Listen before transmit, use random backoff if channel busy
 * - TDMA: Divide time into slots, each node gets assigned slot(s)
 * - MAC Address: Unique identifier for each radio node
 * - ACK: Acknowledgment packets to confirm reception
 */

namespace manet_radio {

// MAC frame header structure
struct MACHeader {
    uint8_t frame_type;        // Data, ACK, RTS, CTS, Beacon
    uint8_t protocol_version;
    uint16_t sequence_number;
    uint32_t source_addr;      // Source MAC address
    uint32_t dest_addr;        // Destination MAC address
    uint16_t payload_length;
    uint16_t checksum;
} __attribute__((packed));

// Frame types
enum FrameType : uint8_t {
    FRAME_DATA = 0x01,
    FRAME_ACK = 0x02,
    FRAME_RTS = 0x03,        // Request To Send
    FRAME_CTS = 0x04,        // Clear To Send
    FRAME_BEACON = 0x05      // Network announcement
};

// Complete MAC frame
struct MACFrame {
    MACHeader header;
    std::vector<uint8_t> payload;
    
    // Serialize to bytes for transmission
    std::vector<uint8_t> serialize() const;
    
    // Deserialize from received bytes
    static MACFrame deserialize(const std::vector<uint8_t>& data);
};

// MAC layer configuration
struct MACConfig {
    uint32_t node_address;              // This node's MAC address
    bool use_csma = true;               // Enable CSMA-CA
    bool use_tdma = false;              // Enable TDMA (mutually exclusive)
    
    // CSMA-CA parameters
    int max_backoff_slots = 16;
    int slot_time_us = 20;              // Microseconds per slot
    int sifs_time_us = 10;              // Short Inter-Frame Space
    int difs_time_us = 50;              // DCF Inter-Frame Space
    float carrier_sense_threshold = -80.0;  // dBm
    
    // TDMA parameters (if enabled)
    int slot_duration_ms = 10;          // Milliseconds per TDMA slot
    int slots_per_frame = 10;           // Total slots in one TDMA frame
    std::vector<int> assigned_slots;    // Slots assigned to this node
    
    // Retry parameters
    int max_retries = 3;
    int ack_timeout_ms = 100;
};

class MACLayer {
public:
    MACLayer(const MACConfig& config);
    ~MACLayer();
    
    // Send data to specific destination
    bool send_data(uint32_t dest_addr, const std::vector<uint8_t>& data);
    
    // Broadcast data to all nodes
    bool broadcast_data(const std::vector<uint8_t>& data);
    
    // Register callback for received data
    using ReceiveCallback = std::function<void(uint32_t source_addr, 
                                              const std::vector<uint8_t>& data)>;
    void set_receive_callback(ReceiveCallback callback);
    
    // Start MAC layer processing
    void start();
    void stop();
    
    // Get MAC statistics
    struct MACStats {
        uint64_t frames_sent;
        uint64_t frames_received;
        uint64_t collisions_detected;
        uint64_t retransmissions;
        uint64_t acks_received;
        uint64_t acks_timeout;
    };
    MACStats get_statistics() const;
    
private:
    MACConfig config_;
    bool is_running_;
    uint16_t sequence_counter_;
    
    // Transmit queue
    std::queue<MACFrame> tx_queue_;
    std::mutex tx_queue_mutex_;
    
    // Pending ACKs
    struct PendingACK {
        uint16_t sequence_num;
        std::chrono::steady_clock::time_point send_time;
        int retry_count;
        MACFrame frame;
    };
    std::vector<PendingACK> pending_acks_;
    std::mutex pending_acks_mutex_;
    
    // Statistics
    MACStats stats_;
    
    // Callback for upper layer
    ReceiveCallback receive_callback_;
    
    // CSMA-CA implementation
    bool csma_channel_clear();
    int csma_random_backoff();
    void csma_transmit(const MACFrame& frame);
    
    // TDMA implementation
    void tdma_transmit(const MACFrame& frame);
    bool tdma_is_my_slot();
    void tdma_wait_for_slot();
    
    // Frame handling
    void handle_received_frame(const MACFrame& frame);
    void send_ack(uint32_t dest_addr, uint16_t sequence_num);
    void process_ack(uint16_t sequence_num);
    
    // Background threads
    void transmit_thread();
    void receive_thread();
    void ack_timeout_thread();
};

} // namespace manet_radio

#endif // MAC_LAYER_HPP
