#include <iostream>
#include <array>
#include <chrono>
#include <immintrin.h>
#include <iomanip>
#include <thread>
#include <vector>
#include <numeric>

// Vectorized Right Rotate for 8 parallel 32-bit lanes inside an AVX2 register
inline __m256i avx2_rotr(__m256i x, unsigned int count) {
    return _mm256_or_si256(
        _mm256_srli_epi32(x, count), 
        _mm256_slli_epi32(x, 32 - count)
    );
}

// Align to 64 bytes to guarantee absolute cache-line locking per core node
struct alignas(64) VectorLatticeNode {
    __m256i prime_anchor;
    VectorLatticeNode* next_round;

    inline __m256i sigma0_lens(__m256i x) const {
        return _mm256_xor_si256(avx2_rotr(x, 2),
               _mm256_xor_si256(avx2_rotr(x, 13), avx2_rotr(x, 22)));
    }

    inline __m256i sigma1_lens(__m256i x) const {
        return _mm256_xor_si256(avx2_rotr(x, 6),
               _mm256_xor_si256(avx2_rotr(x, 11), avx2_rotr(x, 25)));
    }

    inline __m256i choice_lens(__m256i e, __m256i f, __m256i g) const {
        return _mm256_xor_si256(_mm256_and_si256(e, f), _mm256_andnot_si256(e, g));
    }

    inline __m256i majority_lens(__m256i a, __m256i b, __m256i c) const {
        __m256i ab = _mm256_and_si256(a, b);
        __m256i ac = _mm256_and_si256(a, c);
        __m256i bc = _mm256_and_si256(b, c);
        return _mm256_xor_si256(ab, _mm256_xor_si256(ac, bc));
    }

    char padding[32];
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
            0x19a4c116, 0x1e376c08, 0x274
