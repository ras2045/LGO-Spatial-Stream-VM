#ifndef P18_LATTICE_HPP
#define P18_LATTICE_HPP

#include "p18_types.hpp"

namespace P18 {

    // Computes the modular baseline grid by factoring the index by 18.
    // Uses optimized bitwise shifts: (I_k * 16) + (I_k * 2)
    inline uint64_t get_modular_baseline(uint64_t prime_index) {
        return (prime_index << 4) + (prime_index << 1);
    }

    // Calculates the half-distance stepping vector between the next target prime
    // and the current tracking index. Dynamically updates the y-axis potential
    // if the raw distance contains an odd remainder.
    inline uint64_t get_half_distance_step(uint64_t next_prime, uint64_t current_index, int64_t& y_potential) {
        // Calculate the raw spatial distance
        uint64_t delta_raw = next_prime - current_index;
        
        // Track geometric asymmetry: if lowest significant bit (LSB) is 1, 
        // the structural tension on the positive y-axis increases.
        y_potential += static_cast<int64_t>(delta_raw & 1);
        
        // Return the half-distance vector via an integer right shift (divide by 2)
        return delta_raw >> 1;
    }

} // namespace P18

#endif // P18_LATTICE_HPP
