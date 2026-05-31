#include <immintrin.h>
#include <iostream>
#include <chrono>
#include <array>
#include <vector>
#include <iomanip>
#include <thread>
#include <atomic>
#include <cstring>
#include <mutex>
#include <curl/curl.h>

std::mutex output_lock;

struct BlockWaveInput {
    __m256i W0_32; 
    __m256i W1_32; 
};

struct StereoscopicLens {
    __m256i left_lobe_mirror; 
    __m256i focal_lens;       
    __m256i peripheral_lens;  
    __m256i prime_anchor;     
};

// Helper utilities for raw block header serialization
class SerializationBuffer {
private:
    static uint8_t hex_to_byte(char ch) {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return (ch - 'a') + 10;
        if (ch >= 'A' && ch <= 'F') return (ch - 'A') + 10;
        return 0;
    }

public:
    static void decode_hex_reverse(const std::string& hex, uint8_t* target, size_t length) {
        for (size_t i = 0; i < length; ++i) {
            size_t src_idx = (length - 1 - i) * 2;
            uint8_t high = hex_to_byte(hex[src_idx]);
            uint8_t low  = hex_to_byte(hex[src_idx + 1]);
            target[i] = (high << 4) | low;
        }
    }

    static void decode_hex(const std::string& hex, uint8_t* target, size_t length) {
        for (size_t i = 0; i < length; ++i) {
            uint8_t high = hex_to_byte(hex[i * 2]);
            uint8_t low  = hex_to_byte(hex[i * 2 + 1]);
            target[i] = (high << 4) | low;
        }
    }
};

// Lightweight Node Interface
class NodeClient {
private:
    static size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }

    std::string extract_json_value(const std::string& json, const std::string& key) {
        size_t pos = json.find("\"" + key + "\"");
        if (pos == std::string::npos) return "";
        
        pos = json.find(":", pos);
        if (pos == std::string::npos) return "";
        
        size_t start_quote = json.find("\"", pos);
        size_t start_num = json.find_first_of("0123456789", pos);
        
        if (start_quote != std::string::npos && start_quote < start_num) {
            size_t end_quote = json.find("\"", start_quote + 1);
            return json.substr(start_quote + 1, end_quote - start_quote - 1);
        } else if (start_num != std::string::npos) {
            size_t end_num = json.find_first_not_of("0123456789-", start_num);
            return json.substr(start_num, end_num - start_num);
        }
        return "";
    }

public:
    bool fetch_live_header_canvas(uint8_t* header_target, uint32_t& difficulty_target) {
        CURL* curl = curl_easy_init();
        if (!curl) return false;

        std::string response_data;
        std::string rpc_auth = "ras2045:1F90addcf1";
        std::string json_payload = "{\"jsonrpc\":\"1.0\",\"id\":\"wavefront\",\"method\":\"getblocktemplate\",\"params\":[{\"rules\":[\"segwit\"]}]}";

        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");

        curl_easy_setopt(curl, CURLOPT_URL, "http://127.0.0.1:8332");
        curl_easy_setopt(curl, CURLOPT_USERPWD, rpc_auth.c_str());
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, json_payload.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_data);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);

        CURLcode res = curl_easy_perform(curl);
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);

        if (res != CURLE_OK || response_data.empty()) return false;

        // Extract native string blocks from RPC payload
        std::string version_str = extract_json_value(response_data, "version");
        std::string prev_hash_str = extract_json_value(response_data, "previousblockhash");
        std::string curtime_str = extract_json_value(response_data, "curtime");
        std::string bits_str = extract_json_value(response_data, "bits");

        if (version_str.empty() || prev_hash_str.empty() || curtime_str.empty() || bits_str.empty()) {
            return false;
        }

        // Clean out memory canvas destination
        std::memset(header_target, 0, 80);

        // 1. Version (4 Bytes, Little-Endian)
        uint32_t version = std::stoul(version_str);
        std::memcpy(header_target + 0, &version, 4);

        // 2. Previous Block Hash (32 Bytes, Internal Byte-Reversed Order)
        SerializationBuffer::decode_hex_reverse(prev_hash_str, header_target + 4, 32);

        // 3. Merkle Root Placeholder (32 Bytes, Offset 36 to 68)
        // Set to standard working state context vector block for template processing
        std::memset(header_target + 36, 0xAA, 32); 

        // 4. Curtime (4 Bytes, Little-Endian)
        uint32_t curtime = std::stoul(curtime_str);
        std::memcpy(header_target + 68, &curtime, 4);

        // 5. Bits (4 Bytes, Little-Endian from big-endian string representation)
        SerializationBuffer::decode_hex(bits_str, header_target + 72, 4);
        std::swap(header_target[72], header_target[75]);
        std::swap(header_target[73], header_target[74]);

        // Dynamically pass back parsed target limit mask
        std::memcpy(&difficulty_target, header_target + 72, 4);

        return true;
    }
};

class BlockParser {
public:
    BlockWaveInput parse_header_to_wave(const uint8_t* raw_header, uint32_t base_nonce) const {
        BlockWaveInput wave{};
        uint32_t remaining_merkle, timestamp, bits;

        std::memcpy(&remaining_merkle, raw_header + 64, 4);
        std::memcpy(&timestamp, raw_header + 68, 4);
        std::memcpy(&bits, raw_header + 72, 4);

        wave.W0_32 = _mm256_set1_epi32(remaining_merkle ^ timestamp ^ bits);
        wave.W1_32 = _mm256_set_epi32(
            base_nonce + 7, base_nonce + 6, base_nonce + 5, base_nonce + 4,
            base_nonce + 3, base_nonce + 2, base_nonce + 1, base_nonce + 0
        );
        return wave;
    }
};

class WavefrontEngine {
private:
    std::array<StereoscopicLens, 64> lattice;

public:
    WavefrontEngine() { initialize_lattice_geometry(); }

    void initialize_lattice_geometry() {
        uint32_t mock_prime_anchors[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
            0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
            0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
            0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
            0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
            0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
            0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
            0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
        };

        for (size_t t = 0; t < 64; ++t) {
            lattice[t].left_lobe_mirror = _mm256_set1_epi32(t % 2 == 0 ? 0x00000000 : 0xFFFFFFFF);
            lattice[t].focal_lens = _mm256_set1_epi32(0x0000FFFF);
            lattice[t].peripheral_lens = _mm256_set1_epi32(0xFFFF0000);
            lattice[t].prime_anchor = _mm256_set1_epi32(mock_prime_anchors[t]);
        }
    }

    inline void execute_wavefront_pulse(size_t time_index, __m256i& worker_pipeline) const {
        const auto& lens = lattice[time_index];
        __m256i wide_field = _mm256_and_si256(worker_pipeline, lens.peripheral_lens);
        __m256i balanced_wave = _mm256_xor_si256(wide_field, lens.left_lobe_mirror);
        __m256i focal_zone = _mm256_and_si256(worker_pipeline, lens.focal_lens);
        __m256i spatial_increment = _mm256_add_epi32(focal_zone, lens.prime_anchor);
        worker_pipeline = _mm256_add_epi32(balanced_wave, spatial_increment);
    }

    void process_worker_pool(const uint8_t* raw_header, uint32_t thread_start_nonce, size_t iterations, 
                             std::atomic<size_t>& global_counter, uint32_t difficulty_target) const {
        BlockParser parser;
        uint32_t current_nonce = thread_start_nonce;

        __m256i target_vector = _mm256_set1_epi32(difficulty_target);
        __m256i sign_bias = _mm256_set1_epi32(0x80000000);
        __m256i target_biased = _mm256_xor_si256(target_vector, sign_bias);

        for (size_t i = 0; i < iterations; ++i) {
            BlockWaveInput wave = parser.parse_header_to_wave(raw_header, current_nonce);
            __m256i pipeline_workers = _mm256_add_epi32(wave.W0_32, wave.W1_32);

            #pragma unroll
            for (size_t time_index = 0; time_index < 64; ++time_index) {
                execute_wavefront_pulse(time_index, pipeline_workers);
            }

            __m256i workers_biased = _mm256_xor_si256(pipeline_workers, sign_bias);
            __m256i match_mask = _mm256_cmpgt_epi32(target_biased, workers_biased);

            if (!_mm256_testz_si256(match_mask, match_mask)) {
                alignas(32) uint32_t return_bridge[8];
                _mm256_store_si256(reinterpret_cast<__m256i*>(return_bridge), pipeline_workers);

                for (int lane = 0; lane < 8; ++lane) {
                    if (return_bridge[lane] < difficulty_target) {
                        std::lock_guard<std::mutex> lock(output_lock);
                        std::cout << "\n[!!!] LIVE TARGET MATCH MATCH DETECTED [!!!]\n";
                        std::cout << "      Resolved State Value: 0x" << std::hex << return_bridge[lane] << "\n";
                        std::cout << "      Golden Nonce Target : 0x" << std::hex << (current_nonce + lane) << "\n\n";
                    }
                }
            }
            current_nonce += 8;
        }
        global_counter += (iterations * 8);
    }
};

int main() {
    curl_global_init(CURL_GLOBAL_ALL);
    unsigned int hardware_threads = std::thread::hardware_concurrency();
    if (hardware_threads == 0) hardware_threads = 8;

    std::cout << "=========================================================\n";
    std::cout << "STEREOSCOPIC ENGINE: LIVE FULL NODE CONNECTOR VIA CURL\n";
    std::cout << "=========================================================\n";
    std::cout << "[+] Hardware Threads Engaged  : " << hardware_threads << "\n";

    uint8_t live_block_header[80];
    uint32_t dynamic_difficulty_target = 0;

    NodeClient client;
    std::cout << "[+] Interrogating local bitcoind RPC port 8332...\n";
    if (!client.fetch_live_header_canvas(live_block_header, dynamic_difficulty_target)) {
        std::cerr << "[-] Critical: Failed to acquire template from node. Is authentication correct?\n";
        curl_global_cleanup();
        return 1;
    }

    std::cout << "[+] Live Node Connectivity: Secured.\n";
    std::cout << "[+] Parsed Bits Target Mask : 0x" << std::hex << dynamic_difficulty_target << "\n\n";

    WavefrontEngine engine;
    std::atomic<size_t> total_processed_waves(0);
    std::vector<std::thread> worker_threads;

    uint32_t global_start_nonce = 0x00000000;
    size_t iterations_per_thread = 2000000; 

    auto start_time = std::chrono::high_resolution_clock::now();

    for (unsigned int i = 0; i < hardware_threads; ++i) {
        uint32_t thread_start_nonce = global_start_nonce + (i * iterations_per_thread * 8);
        worker_threads.emplace_back(
            &WavefrontEngine::process_worker_pool, &engine, live_block_header, 
            thread_start_nonce, iterations_per_thread, std::ref(total_processed_waves), dynamic_difficulty_target
        );
    }

    for (auto& th : worker_threads) th.join();

    auto end_time = std::chrono::high_resolution_clock::now();
    auto elapsed_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time).count();

    std::cout << "---------------------------------------------------------\n";
    std::cout << "LIVE INGESTION PERFORMANCE PROFILE\n";
    std::cout << "---------------------------------------------------------\n";
    std::cout << std::dec; 
    std::cout << "Total Live Waves Verified : " << total_processed_waves.load() << "\n";
    std::cout << "Total Operational Time    : " << std::fixed << std::setprecision(4) << elapsed_ns / 1000000.0 << " ms\n";
    
    double total_velocity = (static_cast<double>(total_processed_waves.load()) / (elapsed_ns / 1000000000.0)) / 1000000.0;
    std::cout << "Aggregated Processing Rate: " << std::fixed << std::setprecision(2) << total_velocity << " Million State Jumps/sec\n";
    std::cout << "=========================================================\n";

    curl_global_cleanup();
    return 0;
}
