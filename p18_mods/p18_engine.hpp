#ifndef P18_ENGINE_HPP
#define P18_ENGINE_HPP

#include "p18_types.hpp"
#include "p18_lattice.hpp"

namespace P18 {

    // Reads a discrete data state directly out of the compressed domain.
    // The dual windows isolate the target node, evaluate the local field matrix,
    // and extract the value without parsing the preceding or succeeding string.
    inline uint64_t read_compressed_node(GeoState& state, ZetaZipWindows& windows, const uint64_t* geo_string) {
        // 1. Establish the baseline lattice matrix via the Index-18 scale
        uint64_t modular_baseline = get_modular_baseline(state.current_prime_index);

        // 2. Compute the stepping vector momentum and track positive y tension
        uint64_t delta_step = get_half_distance_step(state.next_prime_value, state.current_prime_index, state.y_axis_potential);

        // 3. Align the dual window apertures to the active coordinates
        windows.w1_target = &geo_string[state.current_prime_index];
        windows.w2_stabilize = &geo_string[state.current_prime_index + 1]; // Phase tracking cell

        // 4. Resolve the real data state using an integer bitwise XOR handshake
        uint64_t resolved_data = *(windows.w1_target) ^ modular_baseline;

        // 5. Advance the state engine pointer via the asymmetric jump vector
        state.current_prime_index += delta_step;

        // 6. Nodal Grounding: The leap discharges the accumulated y potential
        if (state.y_axis_potential > 0) {
            state.y_axis_potential = 0;
        }

        return resolved_data;
    }

    // Writes an updated state directly into the compressed geo-string.
    // This applies a targeted algebraic delta to the trajectory vector, ensuring
    // that the change is entirely absorbed within the dual window boundaries.
    inline void write_compressed_node(GeoState& state, ZetaZipWindows& windows, uint64_t* geo_string, uint64_t input_data) {
        // 1. Calculate the modular grid alignment factors
        uint64_t modular_baseline = get_modular_baseline(state.current_prime_index);
        uint64_t delta_step = get_half_distance_step(state.next_prime_value, state.current_prime_index, state.y_axis_potential);

        // 2. Set the window targeting boundaries
        windows.w1_target = &geo_string[state.current_prime_index];
        windows.w2_stabilize = &geo_string[state.current_prime_index + 1];

        // 3. Localized Manifold Perturbation: Inject the state into the compressed domain
        // Modifies the exact vector segment without triggering downstream data shifts
        uint64_t* mutable_w1 = const_cast<uint64_t*>(windows.w1_target);
        *mutable_w1 = input_data ^ modular_baseline;

        // 4. Fire the asymmetric index leap to transition the state machine forward
        state.current_prime_index += delta_step;

        // 5. Ground the field pressure back to equilibrium
        if (state.y_axis_potential > 0) {
            state.y_axis_potential = 0;
        }
    }

} // namespace P18

#endif // P18_ENGINE_HPP
