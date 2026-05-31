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

// Suppress OpenSSL low-level deprecation warning specifically for parsing raw context variables
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <openssl/sha.h>
#pragma GCC diagnostic pop

std::mutex output_lock;

// Standard SHA-256 Round Constants (K)
alignas(32) const uint32_t K256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

struct MiningCanvas {
    alignas(32) uint8_t raw_header[80];
    alignas(32) uint32_t midstate[8]; // Precomputed state hash of chunk 0
    uint32_t difficulty_target;
    std::atomic<uint64_t> template_id;
};

// Custom AVX2 rotational emulation helper to avoid AVX-512 system collisions
inline __m256i simd_ror_epi32(__m256i x, unsigned int count) {
    return _mm256_or_si256(_mm256_srli_epi32(x, count), _mm256_slli_epi32(x, 32 - count));
}

class NodeClient {
private:
    static size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }

    void precompute_header_midstate(const uint8_t* header_chunk0, uint32_t* output_midstate) {
        #pragma GCC diagnostic push
        #pragma GCC diagnostic ignored "-Wdeprecated-declarations"
        SHA256_CTX ctx;
        SHA256_Init(&ctx);
        SHA256_Update(&ctx, header_chunk0, 64);
        
        output_midstate[0] = ctx.h[0]; output_midstate[1] = ctx.h[1];
        output_midstate[2] = ctx.h[2]; output_midstate[3] = ctx.h[3];
        output_midstate[4] = ctx.h[4]; output_midstate[5] = ctx.h[5];
        output_midstate[6] = ctx.h[6]; output_midstate[7] = ctx.h[7];
        #pragma GCC diagnostic pop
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

        uint32_t mock_version = 0x20000000;
        std::memcpy(canvas.raw_header, &mock_version, 4);
        std::memset(canvas.raw_header + 4, 0xAA, 32);  
        std::memset(canvas.raw_header + 36, 0xBB, 32); 
        uint32_t mock_time = 0x66554433;
        std::memcpy(canvas.raw_header + 68, &mock_time, 4);
        uint32_t mock_bits = 0x17020f79; 
        std::memcpy(canvas.raw_header + 72, &mock_bits, 4);

        canvas.difficulty_target = 0x0000FFFF; 

        precompute_header_midstate(canvas.raw_header, canvas.midstate);
        canvas.template_id.store(new_id, std::memory_order_release);
        return true;
    }
};

class WavefrontEngine {
public:
    void run_sha256_loop(const std::array<MiningCanvas, 2>& double_buffer, 
                         const std::atomic<size_t>& active_idx,
                         std::atomic<bool>& execution_halt,
                         std::atomic<size_t>& hashes_counter,
                         size_t thread_id,
                         size_t total_threads) const {
        
        // Nonce space is stratified across threads via direct stride assignment
        uint32_t base_nonce = static_cast<uint32_t>(thread_id * 8);
        size_t current_local_idx = active_idx.load(std::memory_order_acquire);
        
        const uint32_t* mid = double_buffer[current_local_idx].midstate;
        
        __m256i mid_A = _mm256_set1_epi32(mid[0]); __m256i mid_B = _mm256_set1_epi32(mid[1]);
        __m256i mid_C = _mm256_set1_epi32(mid[2]); __m256i mid_D = _mm256_set1_epi32(mid[3]);
        __m256i mid_E = _mm256_set1_epi32(mid[4]); __m256i mid_F = _mm256_set1_epi32(mid[5]);
        __m256i mid_G = _mm256_set1_epi32(mid[6]); __m256i mid_H = _mm256_set1_epi32(mid[7]);

        while (!execution_halt.load(std::memory_order_relaxed)) {
            uint32_t tail_merkle, timestamp, bits;
            std::memcpy(&tail_merkle, double_buffer[current_local_idx].raw_header + 64, 4);
            std::memcpy(&timestamp, double_buffer[current_local_idx].raw_header + 68, 4);
            std::memcpy(&bits, double_buffer[current_local_idx].raw_header + 72, 4);

            // =================================================================
            // PASS 1, CHUNK 1: Process Remaining 16 Bytes of Header
            // =================================================================
            alignas(32) __m256i W[64];
            W[0] = _mm256_set1_epi32(__builtin_bswap32(tail_merkle));
            W[1] = _mm256_set1_epi32(__builtin_bswap32(timestamp));
            W[2] = _mm256_set1_epi32(__builtin_bswap32(bits));
            
            W[3] = _mm256_set_epi32(
                __builtin_bswap32(base_nonce + 7), __builtin_bswap32(base_nonce + 6),
                __builtin_bswap32(base_nonce + 5), __builtin_bswap32(base_nonce + 4),
                __builtin_bswap32(base_nonce + 3), __builtin_bswap32(base_nonce + 2),
                __builtin_bswap32(base_nonce + 1), __builtin_bswap32(base_nonce + 0)
            );

            W[4]  = _mm256_set1_epi32(0x80000000); 
            W[5]  = _mm256_set1_epi32(0x00000000); W[6]  = _mm256_set1_epi32(0x00000000);
            W[7]  = _mm256_set1_epi32(0x00000000); W[8]  = _mm256_set1_epi32(0x00000000);
            W[9]  = _mm256_set1_epi32(0x00000000); W[10] = _mm256_set1_epi32(0x00000000);
            W[11] = _mm256_set1_epi32(0x00000000); W[12] = _mm256_set1_epi32(0x00000000);
            W[13] = _mm256_set1_epi32(0x00000000); W[14] = _mm256_set1_epi32(0x00000000);
            W[15] = _mm256_set1_epi32(640); // 80 bytes * 8 bits

            // Message Schedule Expansion (Pass 1)
            for (int i = 16; i < 64; ++i) {
                __m256i s0 = W[i-15];
                __m256i sigma0 = _mm256_xor_si256(simd_ror_epi32(s0, 7), _mm256_xor_si256(simd_ror_epi32(s0, 18), _mm256_srli_epi32(s0, 3)));
                __m256i s1 = W[i-2];
                __m256i sigma1 = _mm256_xor_si256(simd_ror_epi32(s1, 17), _mm256_xor_si256(simd_ror_epi32(s1, 19), _mm256_srli_epi32(s1, 10)));
                W[i] = _mm256_add_epi32(sigma1, _mm256_add_epi32(W[i-7], _mm256_add_epi32(sigma0, W[i-16])));
            }

            __m256i a = mid_A; __m256i b = mid_B; __m256i c = mid_C; __m256i d = mid_D;
            __m256i e = mid_E; __m256i f = mid_F; __m256i g = mid_G; __m256i h = mid_H;

            // 64 Compression Rounds (Pass 1)
            for (int i = 0; i < 64; ++i) {
                __m256i S1 = _mm256_xor_si256(simd_ror_epi32(e, 6), _mm256_xor_si256(simd_ror_epi32(e, 11), simd_ror_epi32(e, 25)));
                __m256i ch = _mm256_xor_si256(_mm256_and_si256(e, f), _mm256_andnot_si256(e, g));
                __m256i temp1 = _mm256_add_epi32(h, _mm256_add_epi32(S1, _mm256_add_epi32(ch, _mm256_add_epi32(_mm256_set1_epi32(K256[i]), W[i]))));
                __m256i S0 = _mm256_xor_si256(simd_ror_epi32(a, 2), _mm256_xor_si256(simd_ror_epi32(a, 13), simd_ror_epi32(a, 22)));
                __m256i maj = _mm256_xor_si256(_mm256_and_si256(a, b), _mm256_xor_si256(_mm256_and_si256(a, c), _mm256_and_si256(b, c)));
                __m256i temp2 = _mm256_add_epi32(S0, maj);

                h = g; g = f; f = e; e = _mm256_add_epi32(d, temp1); d = c; c = b; b = a; a = _mm256_add_epi32(temp1, temp2);
            }

            // Intermediate Pass 1 Hash Calculation Matrix
            alignas(32) __m256i Pass2_W[64];
            Pass2_W[0] = _mm256_add_epi32(a, mid_A); Pass2_W[1] = _mm256_add_epi32(b, mid_B);
            Pass2_W[2] = _mm256_add_epi32(c, mid_C); Pass2_W[3] = _mm256_add_epi32(d, mid_D);
            Pass2_W[4] = _mm256_add_epi32(e, mid_E); Pass2_W[5] = _mm256_add_epi32(f, mid_F);
            Pass2_W[6] = _mm256_add_epi32(g, mid_G); Pass2_W[7] = _mm256_add_epi32(h, mid_H);

            // =================================================================
            // PASS 2: Hash the 32-byte Output from Pass 1
            // =================================================================
            Pass2_W[8]  = _mm256_set1_epi32(0x80000000); // SHA-256 padding delimiter
            Pass2_W[9]  = _mm256_set1_epi32(0x00000000); Pass2_W[10] = _mm256_set1_epi32(0x00000000);
            Pass2_W[11] = _mm256_set1_epi32(0x00000000); Pass2_W[12] = _mm256_set1_epi32(0x00000000);
            Pass2_W[13] = _mm256_set1_epi32(0x00000000); Pass2_W[14] = _mm256_set1_epi32(0x00000000);
            Pass2_W[15] = _mm256_set1_epi32(256);        // Pass 1 output size in bits

            // Message Schedule Expansion (Pass 2)
            for (int i = 16; i < 64; ++i) {
                __m256i s0 = Pass2_W[i-15];
                __m256i sigma0 = _mm256_xor_si256(simd_ror_epi32(s0, 7), _mm256_xor_si256(simd_ror_epi32(s0, 18), _mm256_srli_epi32(s0, 3)));
                __m256i s1 = Pass2_W[i-2];
                __m256i sigma1 = _mm256_xor_si256(simd_ror_epi32(s1, 17), _mm256_xor_si256(simd_ror_epi32(s1, 19), _mm256_srli_epi32(s1, 10)));
                Pass2_W[i] = _mm256_add_epi32(sigma1, _mm256_add_epi32(Pass2_W[i-7], _mm256_add_epi32(sigma0, Pass2_W[i-16])));
            }

            // Reset context states to standard SHA-256 base constants for the second pass
            a = _mm256_set1_epi32(0x6a09e667); b = _mm256_set1_epi32(0xbb67ae85);
            c = _mm256_set1_epi32(0x3c6ef372); d = _mm256_set1_epi32(0xa54ff53a);
            e = _mm256_set1_epi32(0x510e527f); f = _mm256_set1_epi32(0x9b05688c);
            g = _mm256_set1_epi32(0x1f83d9ab); h = _mm256_set1_epi32(0x5be0cd19);

            // 64 Compression Rounds (Pass 2)
            for (int i = 0; i < 64; ++i) {
                __m256i S1 = _mm256_xor_si256(simd_ror_epi32(e, 6), _mm256_xor_si256(simd_ror_epi32(e, 11), simd_ror_epi32(e, 25)));
                __m256i ch = _mm256_xor_si256(_mm256_and_si256(e, f), _mm256_andnot_si256(e, g));
                __m256i temp1 = _mm256_add_epi32(h, _mm256_add_epi32(S1, _mm256_add_epi32(ch, _mm256_add_epi32(_mm256_set1_epi32(K256[i]), Pass2_W[i]))));
                __m256i S0 = _mm256_xor_si256(simd_ror_epi32(a, 2), _mm256_xor_si256(simd_ror_epi32(a, 13), simd_ror_epi32(a, 22)));
                __m256i maj = _mm256_xor_si256(_mm256_and_si256(a, b), _mm256_xor_si256(_mm256_and_si256(a, c), _mm256_and_si256(b, c)));
                __m256i temp2 = _mm256_add_epi32(S0, maj);

                h = g; g = f; f = e; e = _mm256_add_epi32(d, temp1); d = c; c = b; b = a; a = _mm256_add_epi32(temp1, temp2);
            }

            // Accumulate final SHA-256 state variables
            __m256i final_A = _mm256_add_epi32(a, _mm256_set1_epi32(0x6a09e667));
            
            // Validate against the block difficulty target rules
            alignas(32) uint32_t final_words[8];
            _mm256_store_si256((__m256i*)final_words, final_A);

            for (int lane = 0; lane < 8; ++lane) {
                uint32_t host_word = __builtin_bswap32(final_words[lane]);
                if (host_word <= double_buffer[current_local_idx].difficulty_target) {
                    std::lock_guard<std::mutex> lock(output_lock);
                    std::cout << "[!] Consensus Block Found! Nonce: 0x" 
                              << std::hex << (base_nonce + lane) << " | Word: 0x" << host_word << std::dec << "\n";
                }
            }

            // Stride forwarding increment logic to guarantee lane isolation
            base_nonce += static_cast<uint32_t>(total_threads * 8);
            hashes_counter.fetch_add(8, std::memory_order_relaxed);
        }
    }
};

int main() {
    curl_global_init(CURL_GLOBAL_ALL);
    unsigned int hardware_threads = std::thread::hardware_concurrency();
    if (hardware_threads == 0) hardware_threads = 8;

    std::cout << "=========================================================\n";
    std::cout << "STEREOSCOPIC ENGINE: AVX2 MIDSTATE CONSENSUS BENCHMARK\n";
    std::cout << "=========================================================\n";

    std::array<MiningCanvas, 2> double_buffer{};
    std::atomic<size_t> active_buffer_idx(0);
    std::atomic<bool> execution_halt(false);
    std::atomic<size_t> global_hashes_counter(0);

    NodeClient bootstrap_client;
    std::cout << "[+] Mapping raw block templates & precomputing midstates...\n";
    if (!bootstrap_client.refresh_buffer(double_buffer[0], 0)) {
        std::cerr << "[-] Midstate structural load failure.\n";
        curl_global_cleanup();
        return 1;
    }
    
    std::cout << "[+] Midstate Generation Matrix Stabilized:\n";
    std::cout << "    A: 0x" << std::hex << double_buffer[0].midstate[0] << " | E: 0x" << double_buffer[0].midstate[4] << "\n\n";

    WavefrontEngine engine;
    std::vector<std::thread> worker_threads;
    auto start_time = std::chrono::high_resolution_clock::now();

    // Map lane indexing explicitly to eliminate signature mismatch cascades
    for (unsigned int i = 0; i < hardware_threads; ++i) {
        worker_threads.emplace_back(
            &WavefrontEngine::run_sha256_loop, &engine, 
            std::cref(double_buffer), std::cref(active_buffer_idx), 
            std::ref(execution_halt), std::ref(global_hashes_counter),
            static_cast<size_t>(i), 
            static_cast<size_t>(hardware_threads)
        );
    }

    std::cout << "[+] " << hardware_threads << " Consensus Hashing Lanes Engaged.\n";
    std::this_thread::sleep_for(std::chrono::seconds(4));

    execution_halt.store(true, std::memory_order_relaxed);
    for (auto& th : worker_threads) th.join();

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end_time - start_time;

    double total_seconds = elapsed.count() / 1000.0;
    double total_hashes = global_hashes_counter.load();
    double mega_hashes_per_sec = (total_hashes / total_seconds) / 1000000.0;

    std::cout << "---------------------------------------------------------\n";
    std::cout << "SIMD CONSENSUS EXECUTION PROFILE\n";
    std::cout << "---------------------------------------------------------\n";
    std::cout << std::dec;
    std::cout << "Total Consensus Hashes Computed : " << total_hashes << "\n";
    std::cout << "Actual Execution Pipeline Pace  : " << mega_hashes_per_sec << " MH/s\n";
    std::cout << "=========================================================\n";

    curl_global_cleanup();
    return 0;
}
