#ifndef P18_TYPES_HPP
#define P18_TYPES_HPP

#include <cstdint>
#include <cstddef>

namespace P18 {

    // Enforce strict 64-byte alignment to prevent cache-line splitting
    alignas(64) struct GeoState {
        uint64_t current_prime_index; // I_k: The spatial tracker
        uint64_t current_prime_value; // P_k: Value at active index
        uint64_t next_prime_value;    // P_k+1: Value at target index
        int64_t  y_axis_potential;    // Non-linear tension before asymmetric jump
    };

    // Dual Window Aperture tracking structure
    alignas(64) struct ZetaZipWindows {
        const uint64_t* w1_target;    // Primary Reading/Writing window pointer
        const uint64_t* w2_stabilize; // Secondary Invariance verification pointer
        size_t window_size;           // Localized boundary constraint size
    };

} // namespace P18

#endif // P18_TYPES_HPP
