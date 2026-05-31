#include <iostream>
#include <vector>
#include "p18_mods/p18_types.hpp"
#include "p18_mods/p18_engine.hpp"

int main() {
    // 1. Initialize our mock compressed geo-string block (simulating an integer-only landscape)
    // Allocating a small array for testing purposes
    std::vector<uint64_t> geo_string(100, 0);

    // 2. Initialize the P18 Engine State Register
    // Using arbitrary initial prime anchor values for verification
    P18::GeoState state;
    state.current_prime_index = 5;  // I_k
    state.current_prime_value = 11; // P_k (The 5th prime index if 1-indexed baseline)
    state.next_prime_value = 13;    // P_k+1 (The next prime state target)
    state.y_axis_potential = 0;     // Balanced entry

    // 3. Instantiate the Dual Window Apertures
    P18::ZetaZipWindows windows;
    windows.w1_target = nullptr;
    windows.w2_stabilize = nullptr;
    windows.window_size = 1;

    std::cout << "--- P18 Engine Initialization ---" << std::endl;
    std::cout << "Initial Index Tracker (I_k): " << state.current_prime_index << std::endl;

    // 4. Execute a compressed-domain write operation
    // We are injecting a whole integer data payload without decompressing the surrounding layout
    uint64_t input_payload = 99999;
    std::cout << "\nExecuting write operation..." << std::endl;
    std::cout << "Injecting Data Payload: " << input_payload << std::endl;
    
    // Lock the current index before the jump for validation printing
    uint64_t write_index = state.current_prime_index;
    P18::write_compressed_node(state, windows, geo_string.data(), input_payload);

    std::cout << "Asymmetrical Jump Completed. New Index Tracker: " << state.current_prime_index << std::endl;
    std::cout << "Current Accumulated y-Axis Potential: " << state.y_axis_potential << std::endl;

    // 5. Reset engine state pointers back to the original write coordinate to read it back
    state.current_prime_index = write_index;
    state.y_axis_potential = 0; // Re-level the trajectory baseline

    // 6. Execute a compressed-domain read operation to verify absolute data integrity
    std::cout << "\nExecuting read operation..." << std::endl;
    uint64_t recovered_payload = P18::read_compressed_node(state, windows, geo_string.data());

    std::cout << "Recovered Data Payload: " << recovered_payload << std::endl;
    
    // 7. Core Invariant Validation Check
    if (recovered_payload == input_payload) {
        std::cout << "\n[SUCCESS] Deterministic Integer Handshake Validated. Zero Drift Checked." << std::endl;
    } else {
        std::cout << "\n[ERROR] Mathematical Precision Mismatch Detected." << std::endl;
    }

    return 0;
}
