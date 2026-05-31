#include <iostream>
#include <vector>
#include <chrono>
#include "p18_mods/p18_types.hpp"
#include "p18_mods/p18_filter.hpp"

int main() {
    // 1. Allocate a dense bitset block array in memory
    // 1,000,000 uint64_t elements = 64,000,000 candidate coordinates.
    // This requires exactly 8MB of memory, fitting perfectly inside your CPU's L3 cache line boundaries.
    size_t block_size = 1000000;
    
    // Initialize all bits to 1 (representing a completely unfilleted, raw data terrain)
    std::vector<uint64_t> bitset_arena(block_size, 0xFFFFFFFFFFFFFFFFULL);

    std::cout << "--- P18 Modular Construction Sieve Assembly Line ---" << std::endl;
    std::cout << "Allocated Bitset Arena Size: " << (block_size * sizeof(uint64_t)) / (1024 * 1024) << " MB" << std::endl;
    std::cout << "Total Coordinate Nodes to Screen: " << block_size * 64 << std::endl;

    // 2. Instantiate the pre-fabricated sieve stack module
    P18::ModularSieveStack<> sieve_stack;

    // Establishing a high-value starting coordinate on the prime index track
    uint64_t starting_index = 500000000ULL; 

    std::cout << "\nLaunching High-Speed Sieve Pass across dense cache lanes..." << std::endl;
    
    // 3. Start high-precision benchmark timing
    auto start_time = std::chrono::high_resolution_clock::now();

    // Run the data-oriented execution pass over the continuous memory array
    sieve_stack.execute_sieve_pass(bitset_arena.data(), block_size, starting_index);

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end_time - start_time;

    // 4. Output processing velocity calculations
    double total_seconds = elapsed.count() / 1000.0;
    double million_nodes_per_sec = (block_size * 64) / (total_seconds * 1000000.0);

    std::cout << "Sieve Pass Completed in: " << elapsed.count() << " ms" << std::endl;
    std::cout << "Processing Throughput Velocity: " << million_nodes_per_sec << " Million nodes/sec" << std::endl;

    // 5. Structural Sample Inspection to verify filter mechanics worked
    // We count the remaining active bits ('1's) in the first few blocks using hardware popcount
    size_t surviving_bits = 0;
    for (size_t i = 0; i < 10; ++i) {
        surviving_bits += __builtin_popcountll(bitset_arena[i]);
    }

    std::cout << "\nVerification Check on Initial Memory Blocks:" << std::endl;
    std::cout << "Remaining active structural nodes in sample window: " << surviving_bits << " out of 640" << std::endl;
    
    if (surviving_bits < 640) {
        std::cout << "[SUCCESS] Modular filter pass executed deterministically. Block anomalies isolated." << std::endl;
    } else {
        std::cout << "[ERROR] Structural modification failure. Bitset remained unaltered." << std::endl;
    }

    return 0;
}
