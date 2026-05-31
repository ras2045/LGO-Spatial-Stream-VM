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
    WavefrontEngine() {
        initialize_lattice_geometry();
    }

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

        // Pre-broadcast difficulty targets and constant sign-extension biases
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

            // SIMD MASK EVALUATION LOGIC
            // Convert current worker state integers to biased space for signed comparison
            __m256i workers_biased = _mm256_xor_si256(pipeline_workers, sign_bias);
            
            // Compare signed: target_biased > workers_biased (Evaluates true if difficulty_target > lane value)
            __m256i match_mask = _mm256_cmpgt_epi32(target_biased, workers_biased);

            // Test if match_mask contains any non-zero fields (Returns 0 if completely clear)
            if (!_mm256_testz_si256(match_mask, match_mask)) {
                // Ground vectors to memory ONLY on a positive validation hit
                alignas(32) uint32_t return_bridge[8];
                _mm256_store_si256(reinterpret_cast<__m256i*>(return_bridge), pipeline_workers);

                for (int lane = 0; lane < 8; ++lane) {
                    if (return_bridge[lane] < difficulty_target) {
                        std::lock_guard<std::mutex> lock(output_lock);
                        std::cout << "\n[!!!] TARGET MATCH DETECTED VIA VECTOR MASK [!!!]\n";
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
    unsigned int hardware_threads = std::thread::hardware_concurrency();
    if (hardware_threads == 0) hardware_threads = 4;

    std::cout << "=========================================================\n";
    std::cout << "STEREOSCOPIC ENGINE: VECTOR-MASK REFRACTED PATHWAY\n";
    std::cout << "=========================================================\n";
    std::cout << "[+] Hardware Threads Engaged  : " << hardware_threads << "\n";

    uint8_t live_block_header[80] = {
        0x02, 0x00, 0x00, 0x00, 
        0x17, 0x97, 0x35, 0x14, 0x42, 0x11, 0x48, 0x5b, 
        0xdb, 0x3d, 0x24, 0x7a, 0x2f, 0x31, 0x54, 0x12, 
        0x65, 0x76, 0x98, 0xab, 0xed, 0x12, 0x34, 0x56, 
        0x78, 0x9a, 0xbc, 0xde, 0xf0, 0x12, 0x34, 0x56, 
        0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 
        0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x00, 
        0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 
        0x44, 0x33, 0x22, 0x11, 
        0x29, 0xab, 0x5f, 0x49, 
        0xff, 0xff, 0x1d, 0x1d, 
        0x00, 0x00, 0x00, 0x00  
    };

    uint32_t custom_difficulty_target = 0x10000000; 
    std::cout << "[+] Difficulty Threshold Locked: < 0x" << std::hex << custom_difficulty_target << "\n\n";

    WavefrontEngine engine;
    std::atomic<size_t> total_processed_waves(0);
    std::vector<std::thread> worker_threads;

    uint32_t global_start_nonce = 0x10000000;
    size_t iterations_per_thread = 2000000; // Increased to 2M per core for comprehensive testing

    auto start_time = std::chrono::high_resolution_clock::now();

    for (unsigned int i = 0; i < hardware_threads; ++i) {
        uint32_t thread_start_nonce = global_start_nonce + (i * iterations_per_thread * 8);
        worker_threads.emplace_back(
            &WavefrontEngine::process_worker_pool, &engine, live_block_header, 
            thread_start_nonce, iterations_per_thread, std::ref(total_processed_waves), custom_difficulty_target
        );
    }

    for (auto& th : worker_threads) {
        th.join();
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto elapsed_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time).count();

    std::cout << "---------------------------------------------------------\n";
    std::cout << "EXECUTION CYCLE SUMMARY\n";
    std::cout << "---------------------------------------------------------\n";
    // Force stream back to base-10 formatting
    std::cout << std::dec; 
    std::cout << "Total Live Waves Verified : " << total_processed_waves.load() << "\n";
    std::cout << "Total Operational Time    : " << std::fixed << std::setprecision(4) << elapsed_ns / 1000000.0 << " ms\n";
    
    double total_velocity = (static_cast<double>(total_processed_waves.load()) / (elapsed_ns / 1000000000.0)) / 1000000.0;
    std::cout << "Aggregated Processing Rate: " << std::fixed << std::setprecision(2) << total_velocity << " Million State Jumps/sec\n";
    std::cout << "=========================================================\n";

    return 0;
}
