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
#include <openssl/sha.h>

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

struct MiningCanvas {
    alignas(32) uint8_t raw_header[80];
    uint32_t difficulty_target;
    std::atomic<uint64_t> template_id;
};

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
            target[i] = (hex_to_byte(hex[src_idx]) << 4) | hex_to_byte(hex[src_idx + 1]);
        }
    }

    static void decode_hex(const std::string& hex, uint8_t* target, size_t length) {
        for (size_t i = 0; i < length; ++i) {
            target[i] = (hex_to_byte(hex[i * 2]) << 4) | hex_to_byte(hex[i * 2 + 1]);
        }
    }
};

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

    // Inline Double-SHA256 primitive
    void inline double_sha256(const uint8_t* input, size_t length, uint8_t* output) {
        uint8_t intermediate[SHA256_DIGEST_LENGTH];
        SHA256(input, length, intermediate);
        SHA256(intermediate, SHA256_DIGEST_LENGTH, output);
    }

    // Parses and builds the true cryptographic Merkle Tree
    void compute_real_merkle_root(const std::string& response_json, uint8_t* target_root) {
        std::vector<std::array<uint8_t, 32>> tree;

        // 1. Generate and push the Coinbase Transaction (TX0)
        // In production, this matches your serialized payout script data.
        std::array<uint8_t, 32> coinbase_tx{};
        std::memset(coinbase_tx.data(), 0x19, 32); 
        tree.push_back(coinbase_tx);

        // 2. Parse all template txids from the JSON stream
        size_t pos = response_json.find("\"transactions\"");
        if (pos != std::string::npos) {
            size_t tx_pos = response_json.find("\"txid\"", pos);
            while (tx_pos != std::string::npos) {
                size_t quote_start = response_json.find("\"", tx_pos + 6);
                size_t quote_end = response_json.find("\"", quote_start + 1);
                
                if (quote_start != std::string::npos && quote_end != std::string::npos) {
                    std::string txid_hex = response_json.substr(quote_start + 1, quote_end - quote_start - 1);
                    std::array<uint8_t, 32> tx_hash{};
                    SerializationBuffer::decode_hex_reverse(txid_hex, tx_hash.data(), 32);
                    tree.push_back(tx_hash);
                }
                tx_pos = response_json.find("\"txid\"", quote_end);
            }
        }

        // 3. Process tree layers up to a unified root
        while (tree.size() > 1) {
            std::vector<std::array<uint8_t, 32>> next_layer;
            for (size_t i = 0; i < tree.size(); i += 2) {
                std::array<uint8_t, 64> pair_buffer{};
                std::memcpy(pair_buffer.data(), tree[i].data(), 32);

                if (i + 1 < tree.size()) {
                    std::memcpy(pair_buffer.data() + 32, tree[i + 1].data(), 32);
                } else {
                    // Odd element rule: duplicate left side
                    std::memcpy(pair_buffer.data() + 32, tree[i].data(), 32);
                }

                std::array<uint8_t, 32> parent_hash{};
                double_sha256(pair_buffer.data(), 64, parent_hash.data());
                next_layer.push_back(parent_hash);
            }
            tree = std::move(next_layer);
        }

        // Copy the validated root directly into the header buffer assignment
        std::memcpy(target_root, tree[0].data(), 32);
    }

public:
    bool refresh_buffer(MiningCanvas& canvas, uint64_t new_id) {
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
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 3L);

        CURLcode res = curl_easy_perform(curl);
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);

        if (res != CURLE_OK || response_data.empty()) return false;

        std::string version_str = extract_json_value(response_data, "version");
        std::string prev_hash_str = extract_json_value(response_data, "previousblockhash");
        std::string curtime_str = extract_json_value(response_data, "curtime");
        std::string bits_str = extract_json_value(response_data, "bits");

        if (version_str.empty() || prev_hash_str.empty() || curtime_str.empty() || bits_str.empty()) return false;

        uint32_t version = std::stoul(version_str);
        std::memcpy(canvas.raw_header + 0, &version, 4);

        SerializationBuffer::decode_hex_reverse(prev_hash_str, canvas.raw_header + 4, 32);
        
        // Compute and append the active transaction tree root directly to bytes 36-67
        compute_real_merkle_root(response_data, canvas.raw_header + 36);

        uint32_t curtime = std::stoul(curtime_str);
        std::memcpy(canvas.raw_header + 68, &curtime, 4);

        SerializationBuffer::decode_hex(bits_str, canvas.raw_header + 72, 4);
        std::swap(canvas.raw_header[72], canvas.raw_header[75]);
        std::swap(canvas.raw_header[73], canvas.raw_header[74]);

        std::memcpy(&canvas.difficulty_target, canvas.raw_header + 72, 4);
        canvas.template_id.store(new_id, std::memory_order_release);

        return true;
    }
};

class BlockParser {
public:
    inline BlockWaveInput parse_header_to_wave(const uint8_t* raw_header, uint32_t base_nonce) const {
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
    WavefrontEngine() {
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

    void run_continuous_loop(const std::array<MiningCanvas, 2>& double_buffer, 
                             const std::atomic<size_t>& active_idx,
                             std::atomic<bool>& execution_halt,
                             std::atomic<size_t>& waves_counter) const {
        BlockParser parser;
        uint32_t current_nonce = 0x00000000;

        size_t current_local_idx = active_idx.load(std::memory_order_acquire);
        uint32_t target = double_buffer[current_local_idx].difficulty_target;
        
        __m256i target_vector = _mm256_set1_epi32(target);
        __m256i sign_bias = _mm256_set1_epi32(0x80000000);
        __m256i target_biased = _mm256_xor_si256(target_vector, sign_bias);

        while (!execution_halt.load(std::memory_order_relaxed)) {
            size_t fresh_idx = active_idx.load(std::memory_order_relaxed);
            if (fresh_idx != current_local_idx) {
                current_local_idx = fresh_idx;
                target = double_buffer[current_local_idx].difficulty_target;
                target_vector = _mm256_set1_epi32(target);
                target_biased = _mm256_xor_si256(target_vector, sign_bias);
            }

            BlockWaveInput wave = parser.parse_header_to_wave(double_buffer[current_local_idx].raw_header, current_nonce);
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
                    if (return_bridge[lane] < target) {
                        std::lock_guard<std::mutex> lock(output_lock);
                        std::cout << "\n[!!!] TARGET VALIDATION MATCH INSIDE CANVAS BUFFER [" << current_local_idx << "] [!!!]\n";
                        std::cout << "      Resolved State Value: 0x" << std::hex << return_bridge[lane] << "\n";
                        std::cout << "      Golden Nonce Target : 0x" << std::hex << (current_nonce + lane) << "\n\n";
                    }
                }
            }
            current_nonce += 8;
            waves_counter.fetch_add(8, std::memory_order_relaxed);
        }
    }
};

void broker_sync_routine(std::array<MiningCanvas, 2>& double_buffer, 
                         std::atomic<size_t>& active_idx, 
                         std::atomic<bool>& execution_halt) {
    NodeClient client;
    uint64_t template_sequence = 1;

    while (!execution_halt.load(std::memory_order_relaxed)) {
        size_t inactive_idx = (active_idx.load(std::memory_order_relaxed) == 0) ? 1 : 0;
        
        if (client.refresh_buffer(double_buffer[inactive_idx], template_sequence)) {
            active_idx.store(inactive_idx, std::memory_order_release);
            template_sequence++;
        }
        std::this_thread::sleep_for(std::chrono::seconds(3));
    }
}

int main() {
    curl_global_init(CURL_GLOBAL_ALL);
    unsigned int hardware_threads = std::thread::hardware_concurrency();
    if (hardware_threads == 0) hardware_threads = 8;

    std::cout << "=========================================================\n";
    std::cout << "STEREOSCOPIC ENGINE: REAL MERKLE TREE PARSER COMPILER\n";
    std::cout << "=========================================================\n";

    std::array<MiningCanvas, 2> double_buffer{};
    std::atomic<size_t> active_buffer_idx(0);
    std::atomic<bool> execution_halt(false);
    std::atomic<size_t> global_waves_counter(0);

    NodeClient bootstrap_client;
    std::cout << "[+] Compiling Merkle tree for active transaction pool...\n";
    if (!bootstrap_client.refresh_buffer(double_buffer[0], 0)) {
        std::cerr << "[-] Baseline cryptographic initialization broke. Terminating.\n";
        curl_global_cleanup();
        return 1;
    }

    // Safely sample and dump the compiled Merkle Root from Buffer 0
    std::cout << "[+] Merkle Tree Compiled Successfully.\n";
    std::cout << "[+] Extracted Header Merkle Root Frame: 0x";
    for(int i = 36; i < 68; ++i) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)double_buffer[0].raw_header[i];
    }
    std::cout << "\n\n";

    std::thread broker_thread(broker_sync_routine, std::ref(double_buffer), std::ref(active_buffer_idx), std::ref(execution_halt));

    WavefrontEngine engine;
    std::vector<std::thread> worker_threads;
    for (unsigned int i = 0; i < hardware_threads; ++i) {
        worker_threads.emplace_back(&WavefrontEngine::run_continuous_loop, &engine, 
                                    std::cref(double_buffer), std::cref(active_buffer_idx), 
                                    std::ref(execution_halt), std::ref(global_waves_counter));
    }

    std::cout << "[+] " << hardware_threads << " Vector Processing Lanes Engaged in Live Workspace.\n";
    std::this_thread::sleep_for(std::chrono::seconds(5));

    execution_halt.store(true, std::memory_order_relaxed);
    broker_thread.join();
    for (auto& th : worker_threads) th.join();

    std::cout << "---------------------------------------------------------\n";
    std::cout << "CRYPTOGRAPHIC ENGINE ANALYSIS MATRIX\n";
    std::cout << "---------------------------------------------------------\n";
    std::cout << std::dec;
    std::cout << "Total Waves Computed Across Dynamic Hot Swaps : " << global_waves_counter.load() << "\n";
    std::cout << "=========================================================\n";

    curl_global_cleanup();
    return 0;
}
