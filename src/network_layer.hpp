#ifndef NETWORK_LAYER_HPP
#define NETWORK_LAYER_HPP

#include <cstdint>
#include <vector>
#include <map>
#include <set>
#include <chrono>
#include <functional>

/**
 * Network Layer - Ad-hoc Routing
 * 
 * Responsibilities:
 * - Discover network topology dynamically
 * - Maintain routing tables
 * - Forward packets to multi-hop destinations
 * - Handle node mobility and link changes
 * 
 * Technology Explanation:
 * - OLSR (Optimized Link State Routing): Proactive routing protocol
 * - MPR (Multipoint Relay): Selected nodes that forward broadcast messages
 * - Topology Control: Each node maintains network topology view
 * - Link State: Quality and availability of connections
 * - Route Calculation: Dijkstra's algorithm for shortest path
 */

namespace manet_radio {

// Network packet header
struct NetworkHeader {
    uint8_t version;
    uint8_t packet_type;       // Data, HELLO, TC (Topology Control)
    uint8_t ttl;               // Time To Live (hop count)
    uint8_t hop_count;
    uint32_t source_ip;        // Source node IP address
    uint32_t dest_ip;          // Destination node IP address
    uint16_t sequence_number;
    uint16_t payload_length;
} __attribute__((packed));

// Packet types
enum PacketType : uint8_t {
    PKT_DATA = 0x01,
    PKT_HELLO = 0x02,          // Neighbor discovery
    PKT_TC = 0x03,             // Topology Control
    PKT_HNA = 0x04             // Host and Network Association
};

// Network packet
struct NetworkPacket {
    NetworkHeader header;
    std::vector<uint8_t> payload;
    
    std::vector<uint8_t> serialize() const;
    static NetworkPacket deserialize(const std::vector<uint8_t>& data);
};

// Neighbor information
struct NeighborInfo {
    uint32_t address;
    uint32_t mac_address;      // MAC layer address
    float link_quality;        // 0.0 to 1.0
    std::chrono::steady_clock::time_point last_seen;
    bool is_symmetric;         // Bidirectional link confirmed
    bool is_mpr;               // Selected as Multipoint Relay
};

// Routing table entry
struct RouteEntry {
    uint32_t destination;
    uint32_t next_hop;         // Next hop MAC address
    uint8_t hop_count;
    float metric;              // Route quality metric
    std::chrono::steady_clock::time_point last_updated;
};

// OLSR configuration
struct OLSRConfig {
    uint32_t node_ip;          // This node's IP address
    
    // HELLO message parameters
    int hello_interval_ms = 2000;        // 2 seconds
    int hello_validity_ms = 6000;        // 6 seconds (3x interval)
    
    // TC (Topology Control) message parameters
    int tc_interval_ms = 5000;           // 5 seconds
    int tc_validity_ms = 15000;          // 15 seconds
    
    // Routing parameters
    uint8_t default_ttl = 16;            // Max hops
    int route_timeout_ms = 10000;        // Route expiration
    
    // MPR selection parameters
    float mpr_coverage = 1.0;            // MPR set coverage threshold
};

class NetworkLayer {
public:
    NetworkLayer(const OLSRConfig& config);
    ~NetworkLayer();
    
    // Send data to destination IP
    bool send_packet(uint32_t dest_ip, const std::vector<uint8_t>& data);
    
    // Register callback for received packets
    using PacketCallback = std::function<void(uint32_t source_ip,
                                             const std::vector<uint8_t>& data)>;
    void set_packet_callback(PacketCallback callback);
    
    // Start routing protocol
    void start();
    void stop();
    
    // Network information queries
    std::vector<NeighborInfo> get_neighbors() const;
    std::vector<RouteEntry> get_routing_table() const;
    std::map<uint32_t, std::vector<uint32_t>> get_topology() const;
    
    // Statistics
    struct NetworkStats {
        uint64_t packets_sent;
        uint64_t packets_received;
        uint64_t packets_forwarded;
        uint64_t packets_dropped;
        uint64_t hello_sent;
        uint64_t tc_sent;
        size_t neighbor_count;
        size_t route_count;
    };
    NetworkStats get_statistics() const;
    
private:
    OLSRConfig config_;
    bool is_running_;
    
    // Neighbor table
    std::map<uint32_t, NeighborInfo> neighbors_;
    mutable std::mutex neighbors_mutex_;
    
    // Routing table
    std::map<uint32_t, RouteEntry> routing_table_;
    mutable std::mutex routing_table_mutex_;
    
    // Topology information (from TC messages)
    // Maps node -> set of its neighbors
    std::map<uint32_t, std::set<uint32_t>> topology_;
    mutable std::mutex topology_mutex_;
    
    // MPR (Multipoint Relay) set
    std::set<uint32_t> mpr_set_;
    std::set<uint32_t> mpr_selectors_;  // Nodes that selected us as MPR
    
    // Duplicate detection
    struct SeenPacket {
        uint32_t source;
        uint16_t sequence;
        std::chrono::steady_clock::time_point timestamp;
    };
    std::vector<SeenPacket> seen_packets_;
    
    // Statistics
    NetworkStats stats_;
    
    // Upper layer callback
    PacketCallback packet_callback_;
    
    // OLSR protocol functions
    void send_hello_message();
    void send_tc_message();
    void process_hello_message(const NetworkPacket& packet);
    void process_tc_message(const NetworkPacket& packet);
    
    // MPR calculation
    void calculate_mpr_set();
    bool is_mpr_node(uint32_t node_addr) const;
    
    // Routing table calculation
    void calculate_routing_table();
    void dijkstra_shortest_path();
    
    // Packet forwarding
    void forward_packet(const NetworkPacket& packet);
    bool should_forward(const NetworkPacket& packet);
    bool is_duplicate(uint32_t source, uint16_t sequence);
    
    // Neighbor management
    void update_neighbor(uint32_t addr, uint32_t mac_addr, float link_quality);
    void remove_expired_neighbors();
    
    // Background threads
    void hello_thread();
    void tc_thread();
    void receive_thread();
    void maintenance_thread();
};

} // namespace manet_radio

#endif // NETWORK_LAYER_HPP
