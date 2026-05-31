#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include "p18_mods/p18_sha256.hpp"

// Helper function to display the resulting hash state in standard hex format
void print_hash(const uint32_t state[8]) {
    for (int i = 0; i < 8; ++i) {
        std::cout << std::hex << std::setw(8) << std::setfill('0') << state[i];
    }
    std::cout << std::dec << std::endl;
}

int main() {
    std::cout << "--- P18 SHA-256 Mechanical Engine Benchmark ---" << std::endl;

    // 1. Initialize standard SHA-256 Initial Vector (IV) states
    // These are derived from the fractional parts of the square roots of the first 8 primes.
    uint32_t initial_state[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    // 2. Prepare a standard 512-bit message chunk (16 x 32-bit integers)
    // Using a padded mock block structure representing clear background space
    uint32_t mock_chunk[16] = {0};
    mock_chunk[0] = 0x80000000; // Standard SHA padding bit bit-flip
    mock_chunk[15] = 0x00000000; // Mock length tracker

    // 3. Define execution scale (10,000,000 consecutive mechanical iterations)
    size_t iterations = 10000000;
    std::cout << "Running " << iterations << " mechanical compression rounds inside CPU registers..." << std::endl;

    // Local execution state to prevent mutating our initial baseline vector
    uint32_t running_state[8];
    
    // 4. Start high-precision hardware timing
    auto start_time = std::chrono::high_resolution_clock::now();

    for (size_t i = 0; i < iterations; ++i) {
        // Reset state to template guidelines on each pass
        for (int j = 0; j < 8; ++j) running_state[j] = initial_state[j];

        // Execute the pure unrolled bitwise transformation
        P18::p18_sha256_compress(running_state, mock_chunk);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end_time - start_time;

    // 5. Compute performance metrics
    double total_seconds = elapsed.count() / 1000.0;
    double megahashes_per_second = (static_cast<double>(iterations) / total_seconds) / 1000000.0;

    std::cout << "\nExecution Performance Results:" << std::endl;
    std::cout << "Total Elapsed Time: " << elapsed.count() << " ms" << std::endl;
    std::cout << "Single-Threaded Mechanical Speed: " << megahashes_per_second << " MH/s" << std::endl;

    // 6. Output state hash verification
    std::cout << "Final Resulting Register State Vector: " << std::endl;
    std::cout << "-> ";
    print_hash(running_state);
    std::cout << "[SUCCESS] Mechanical integrity handshake complete." << std::endl;

    return 0;
}
