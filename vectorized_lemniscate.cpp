#include <iostream>
#include <array>
#include <chrono>
#include <immintrin.h>
#include <iomanip>

// Vectorized Right Rotate for 8 parallel 32-bit lanes inside an AVX2 register
inline __m256i avx2_rotr(__m256i x, unsigned int count) {
    return _mm256_or_si256(
        _mm256_srli_epi32(x, count), 
        _mm256_slli_epi32(x, 32 - count)
    );
}

// Align to 64 bytes to guarantee whole-node residency in a single CPU cache line
struct alignas(64) VectorLatticeNode {
    __m256i prime_anchor;          // Broadcasted round constant (Kt) for all 8 workers
    VectorLatticeNode* next_round; // Seamless address target link

    // SIMD Parallel Lenses
    inline __m256i sigma0_lens(__m256i x) const {
        return _mm256_xor_si256(avx2_rotr(x, 2),
               _mm256_xor_si256(avx2_rotr(x, 13), avx2_rotr(x, 22)));
    }

    inline __m256i sigma1_lens(__m256i x) const {
        return _mm256_xor_si256(avx2_rotr(x, 6),
               _mm256_xor_si256(avx2_rotr(x, 11), avx2_rotr(x, 25)));
    }

    inline __m256i choice_lens(__m256i e, __m256i f, __m256i g) const {
        // (e & f) ^ (~e & g)
        return _mm256_xor_si256(_mm256_and_si256(e, f), _mm256_andnot_si256(e, g));
    }

    inline __m256i majority_lens(__m256i a, __m256i b, __m256i c) const {
        // (a & b) ^ (a & c) ^ (b & c)
        __m256i ab = _mm256_and_si256(a, b);
        __m256i ac = _mm256_and_si256(a, c);
        __m256i bc = _mm256_and_si256(b, c);
        return _mm256_xor_si256(ab, _mm256_xor_si256(ac, bc));
    }

    char padding[32]; // Maintain structural alignment stability
};

class VectorShaEngine {
private:
    std::array<VectorLatticeNode, 64> loop_track;

public:
    VectorShaEngine() {
        uint32_t sha256_constants[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
            0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
            0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
            0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
            0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
            0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
            0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
            0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
        };

        for (size_t i = 0; i < 64; ++i) {
            // Broadcast the scalar constant across all 8 internal lanes of the vector node
            loop_track[i].prime_anchor = _mm256_set1_epi32(sha256_constants[i]);
            loop_track[i].next_round = &loop_track[(i + 1) % 64];
        }
    }

    // Process 8 streams concurrently using topological ring-buffer shifts
    void process_vector_block(std::array<__m256i, 8>& state_ring, const __m256i* vector_schedule) {
        VectorLatticeNode* current_node = &loop_track[0];
        size_t ring_offset = 0;

        #pragma unroll
        for (size_t step = 0; step < 64; ++step) {
            // Stage upcoming node pointers cleanly into L1 data cache ahead of arrival
            _mm_prefetch(reinterpret_cast<const char*>(current_node->next_round), _MM_HINT_T0);

            __m256i a = state_ring[(ring_offset + 0) % 8];
            __m256i b = state_ring[(ring_offset + 1) % 8];
            __m256i c = state_ring[(ring_offset + 2) % 8];
            __m256i d = state_ring[(ring_offset + 3) % 8];
            __m256i e = state_ring[(ring_offset + 4) % 8];
            __m256i f = state_ring[(ring_offset + 5) % 8];
            __m256i g = state_ring[(ring_offset + 6) % 8];
            __m256i h = state_ring[(ring_offset + 7) % 8];

            // Core vector accumulation mixing logic
            __m256i dynamic_t1 = _mm256_add_epi32(
                _mm256_add_epi32(h, current_node->sigma1_lens(e)),
                _mm256_add_epi32(
                    _mm256_add_epi32(current_node->choice_lens(e, f, g), current_node->prime_anchor),
                    vector_schedule[step]
                )
            );

            __m256i dynamic_t2 = _mm256_add_epi32(current_node->sigma0_lens(a), current_node->majority_lens(a, b, c));

            // In-place topological state updates
            state_ring[(ring_offset + 3) % 8] = _mm256_add_epi32(d, dynamic_t1);
            state_ring[(ring_offset + 7) % 8] = _mm256_add_epi32(dynamic_t1, dynamic_t2);

            // Shift ring focus mapping index backwards to perform global register cascade instantly
            ring_offset = (ring_offset + 7) % 8;
            current_node = current_node->next_round;
        }
    }
};

int main() {
    const size_t batch_execution_cycles = 1000000; // 1 Million passes
    VectorShaEngine engine;

    // Initialize state ring buffer for 8 independent lanes concurrently
    std::array<__m256i, 8> vector_state_ring;
    uint32_t base_init[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    for(int i = 0; i < 8; ++i) {
        vector_state_ring[i] = _mm256_set1_epi32(base_init[i]);
    }

    // Set up 8 parallel processing arrays inside our vector schedule mapping space
    __m256i vector_message_schedule[64];
    for (int i = 0; i < 64; ++i) {
        vector_message_schedule[i] = _mm256_set1_epi32(0x1535A170 ^ (i * 0x1B));
    }

    std::cout << "=========================================================\n";
    std::cout << "HORIZONTALLY VECTORIZED LEMNISCATE RUNTIME MATRIX\n";
    std::cout << "=========================================================\n";
    std::cout << "Streaming " << batch_execution_cycles << " Batches (8 Workers per Node via AVX2)...\n\n";

    auto start_time = std::chrono::high_resolution_clock::now();

    for (size_t cycle = 0; cycle < batch_execution_cycles; ++cycle) {
        engine.process_vector_block(vector_state_ring, vector_message_schedule);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto elapsed_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time).count();

    // Prevent dead-store loop optimizations
    asm volatile("" : "+x"(vector_state_ring[0]));

    double elapsed_ms = elapsed_ns / 1000000.0;
    double total_individual_node_steps = static_cast<double>(batch_execution_cycles * 64);
    // Multiply operations density by 8 because each register update calculates 8 lanes simultaneously
    double processing_density = ((total_individual_node_steps * 8) / (elapsed_ns / 1000000000.0)) / 1000000.0;

    std::cout << "---------------------------------------------------------\n";
    std::cout << "VECTOR OVERWATCH SUMMARY\n";
    std::cout << "---------------------------------------------------------\n";
    std::cout << "Total Execution Duration: " << std::fixed << std::setprecision(4) << elapsed_ms << " ms\n";
    std::cout << "Total Track Steps Passed: " << total_individual_node_steps << " Vector Nodes\n";
    std::cout << "Effective Throughput   : " << std::fixed << std::setprecision(2) << processing_density << " Million Operations/sec\n\n";

    // Extract Lane 0 to verify the state transitions match the mathematical canvas
    alignas(32) uint32_t diagnostic_output[8];
    std::cout << "Resolved Lane [0] State Fingerprints:\n";
    for(int i = 0; i < 8; ++i) {
        _mm256_store_si256(reinterpret_cast<__m256i*>(diagnostic_output), vector_state_ring[i]);
        std::cout << "  State [" << i << "]: 0x" << std::hex << std::setw(8) << std::setfill('0') << diagnostic_output[0] << "\n";
    }
    std::cout << "=========================================================\n";

    return 0;
}
