#ifndef P18_SHA256_HPP
#define P18_SHA256_HPP

#include <cstdint>

namespace P18 {

    // Native right-rotation helper (compiles down to a single 'ror' CPU instruction)
    inline uint32_t p18_rotr(uint32_t value, unsigned int shift) {
        return (value >> shift) | (value << (32 - shift));
    }

    // Pure bitwise mechanical components of the SHA-256 pipeline
    struct SHA256Mechanics {
        inline uint32_t choose(uint32_t x, uint32_t y, uint32_t z) const { 
            return (x & y) ^ (~x & z); 
        }
        inline uint32_t majority(uint32_t x, uint32_t y, uint32_t z) const { 
            return (x & y) ^ (x & z) ^ (y & z); 
        }

        inline uint32_t sigma0(uint32_t x) const { 
            return p18_rotr(x, 2) ^ p18_rotr(x, 13) ^ p18_rotr(x, 22); 
        }
        inline uint32_t sigma1(uint32_t x) const { 
            return p18_rotr(x, 6) ^ p18_rotr(x, 11) ^ p18_rotr(x, 25); 
        }
        inline uint32_t gamma0(uint32_t x) const { 
            return p18_rotr(x, 7) ^ p18_rotr(x, 18) ^ (x >> 3); 
        }
        inline uint32_t gamma1(uint32_t x) const { 
            return p18_rotr(x, 17) ^ p18_rotr(x, 19) ^ (x >> 10); 
        }
    };

    // 64-round fractional-part constants derived from the cube roots of the first 64 prime numbers.
    static const uint32_t SHA256_K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };

    // The Optimized Structural Execution Engine
    inline void p18_sha256_compress(uint32_t state[8], const uint32_t chunk[16]) {
        SHA256Mechanics mech;
        
        // 1. Localize and Expand Message Schedule
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = chunk[i];
        }
        for (int i = 16; i < 64; ++i) {
            w[i] = mech.gamma1(w[i - 2]) + w[i - 7] + mech.gamma0(w[i - 15]) + w[i - 16];
        }

        // 2. Map Working Registers to Local Variables
        uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
        uint32_t e = state[4], f = state[5], g = state[6], h = state[7];

        uint32_t t1, t2;

        // 3. Define the Cyclic Geometric Transition Macro
        // By shifting the parameter positions on each expansion step, the compiler
        // renames registers instead of generating physical data movement commands.
        #define P18_ROUND(a, b, c, d, e, f, g, h, i) \
            t1 = h + mech.sigma1(e) + mech.choose(e, f, g) + SHA256_K[i] + w[i]; \
            t2 = mech.sigma0(a) + mech.majority(a, b, c); \
            d += t1; \
            h = t1 + t2;

        // 4. Balanced 8x8 Structural Grid Mapping
        // Block 1
        P18_ROUND(a, b, c, d, e, f, g, h, 0);
        P18_ROUND(h, a, b, c, d, e, f, g, 1);
        P18_ROUND(g, h, a, b, c, d, e, f, 2);
        P18_ROUND(f, g, h, a, b, c, d, e, 3);
        P18_ROUND(e, f, g, h, a, b, c, d, 4);
        P18_ROUND(d, e, f, g, h, a, b, c, 5);
        P18_ROUND(c, d, e, f, g, h, a, b, 6);
        P18_ROUND(b, c, d, e, f, g, h, a, 7);

        // Block 2
        P18_ROUND(a, b, c, d, e, f, g, h, 8);
        P18_ROUND(h, a, b, c, d, e, f, g, 9);
        P18_ROUND(g, h, a, b, c, d, e, f, 10);
        P18_ROUND(f, g, h, a, b, c, d, e, 11);
        P18_ROUND(e, f, g, h, a, b, c, d, 12);
        P18_ROUND(d, e, f, g, h, a, b, c, 13);
        P18_ROUND(c, d, e, f, g, h, a, b, 14);
        P18_ROUND(b, c, d, e, f, g, h, a, 15);

        // Block 3
        P18_ROUND(a, b, c, d, e, f, g, h, 16);
        P18_ROUND(h, a, b, c, d, e, f, g, 17);
        P18_ROUND(g, h, a, b, c, d, e, f, 18);
        P18_ROUND(f, g, h, a, b, c, d, e, 19);
        P18_ROUND(e, f, g, h, a, b, c, d, 20);
        P18_ROUND(d, e, f, g, h, a, b, c, 21);
        P18_ROUND(c, d, e, f, g, h, a, b, 22);
        P18_ROUND(b, c, d, e, f, g, h, a, 23);

        // Block 4
        P18_ROUND(a, b, c, d, e, f, g, h, 24);
        P18_ROUND(h, a, b, c, d, e, f, g, 25);
        P18_ROUND(g, h, a, b, c, d, e, f, 26);
        P18_ROUND(f, g, h, a, b, c, d, e, 27);
        P18_ROUND(e, f, g, h, a, b, c, d, 28);
        P18_ROUND(d, e, f, g, h, a, b, c, 29);
        P18_ROUND(c, d, e, f, g, h, a, b, 30);
        P18_ROUND(b, c, d, e, f, g, h, a, 31);

        // Block 5
        P18_ROUND(a, b, c, d, e, f, g, h, 32);
        P18_ROUND(h, a, b, c, d, e, f, g, 33);
        P18_ROUND(g, h, a, b, c, d, e, f, 34);
        P18_ROUND(f, g, h, a, b, c, d, e, 35);
        P18_ROUND(e, f, g, h, a, b, c, d, 36);
        P18_ROUND(d, e, f, g, h, a, b, c, 37);
        P18_ROUND(c, d, e, f, g, h, a, b, 38);
        P18_ROUND(b, c, d, e, f, g, h, a, 39);

        // Block 6
        P18_ROUND(a, b, c, d, e, f, g, h, 40);
        P18_ROUND(h, a, b, c, d, e, f, g, 41);
        P18_ROUND(g, h, a, b, c, d, e, f, 42);
        P18_ROUND(f, g, h, a, b, c, d, e, 43);
        P18_ROUND(e, f, g, h, a, b, c, d, 44);
        P18_ROUND(d, e, f, g, h, a, b, c, 45);
        P18_ROUND(c, d, e, f, g, h, a, b, 46);
        P18_ROUND(b, c, d, e, f, g, h, a, 47);

        // Block 7
        P18_ROUND(a, b, c, d, e, f, g, h, 48);
        P18_ROUND(h, a, b, c, d, e, f, g, 49);
        P18_ROUND(g, h, a, b, c, d, e, f, 50);
        P18_ROUND(f, g, h, a, b, c, d, e, 51);
        P18_ROUND(e, f, g, h, a, b, c, d, 52);
        P18_ROUND(d, e, f, g, h, a, b, c, 53);
        P18_ROUND(c, d, e, f, g, h, a, b, 54);
        P18_ROUND(b, c, d, e, f, g, h, a, 55);

        // Block 8
        P18_ROUND(a, b, c, d, e, f, g, h, 56);
        P18_ROUND(h, a, b, c, d, e, f, g, 57);
        P18_ROUND(g, h, a, b, c, d, e, f, 58);
        P18_ROUND(f, g, h, a, b, c, d, e, 59);
        P18_ROUND(e, f, g, h, a, b, c, d, 60);
        P18_ROUND(d, e, f, g, h, a, b, c, 61);
        P18_ROUND(c, d, e, f, g, h, a, b, 62);
        P18_ROUND(b, c, d, e, f, g, h, a, 63);

        #undef P18_ROUND

        // 5. Feedback Handshake
        state[0] += a; state[1] += b; state[2] += c; state[3] += d;
        state[4] += e; state[5] += f; state[6] += g; state[7] += h;
    }

} // namespace P18

#endif // P18_SHA256_HPP
