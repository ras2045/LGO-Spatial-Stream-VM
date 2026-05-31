#include <iostream>
#include <vector>
#include <iomanip>
#include <cassert>
#include "tpr_core.hpp"

// Helper to format output display cleanly
void printTestResult(const std::string& testName, const tpr::LatticeState& state) {
    std::cout << " [TEST]: " << testName << "\n";
    std::cout << "   Raw stream : 0x" << std::hex << std::setw(16) << std::setfill('0') << state.rawBitstream << std::dec << "\n";
    std::cout << "   Windows    : [" << state.windows.windowA << ", " << state.windows.windowB << ", " << state.windows.windowC << ", " << state.windows.windowD << "]\n";
    std::cout << "   Primes     : [" << state.primeA << ", " << state.primeB << ", " << state.primeC << ", " << state.primeD << "]\n";
    std::cout << "   Left Anchor: " << state.leftApexAnchor << "\n";
    std::cout << " --------------------------------------------------------\n";
}

int main() {
    std::cout << "========================================================\n";
    std::cout << " INITIALIZING TPR CORE ENGINE STRESS-TEST SUITE         \n";
    std::cout << "========================================================\n";

    tpr::CoreEngine core;
    std::cout << " Engine Core Loaded Successfully.\n\n";

    // ----------------------------------------------------------------
    // TEST CASE 1: Absolute Ground State / Zero Matrix
    // Tests behavior when every 16-bit register hits minimum bounds.
    // ----------------------------------------------------------------
    uint64_t groundState = 0x0000000000000000;
    tpr::LatticeState res1 = core.resolveLattice(groundState);
    printTestResult("1. Absolute Ground State (Zero Input)", res1);
    // Left anchor calculation: CenterC(0) - (DeltaLeft(0.5) * 18) = -9
    assert(res1.leftApexAnchor == -9); 

    // ----------------------------------------------------------------
    // TEST CASE 2: Maximum Vector Saturation (Full 16-bit Limits)
    // Tests the exact peak index edge-case bounds of the precomputed table.
    // ----------------------------------------------------------------
    uint64_t maxSaturate = 0xFFFFFFFFFFFFFFFF;
    tpr::LatticeState res2 = core.resolveLattice(maxSaturate);
    printTestResult("2. Maximum Vector Saturation (0xFFFF Index)", res2);
    // Verifies that lookups at index 65535 do not trigger segfaults
    assert(res2.primeA > 0);

    // ----------------------------------------------------------------
    // TEST CASE 3: Identical Mirror Matching
    // Left and right channels process identical mirrored frequencies.
    // ----------------------------------------------------------------
    uint64_t mirrorState = 0x000A000A000A000A; // All windows set to index 10
    tpr::LatticeState res3 = core.resolveLattice(mirrorState);
    printTestResult("3. Identical Mirror Matching", res3);
    // When indices match, left and right tension scales should stay identical
    assert(res3.deltaRight == res3.deltaLeft);

    // ----------------------------------------------------------------
    // TEST CASE 4: Catastrophic Gradient Velocity Swing
    // Flings Window C to near-zero and Window D to absolute maximum limits 
    // to verify ultimate structural left-apex compression performance.
    // ----------------------------------------------------------------
    uint64_t extremeChaos = 0x000100010000FFFF; 
    tpr::LatticeState res4 = core.resolveLattice(extremeChaos);
    printTestResult("4. Catastrophic Left-Apex Compression Swing", res4);
    // This should push the anchor into an enormous negative space cleanly
    assert(res4.leftApexAnchor < -500000);

    std::cout << "========================================================\n";
    std::cout << " ALL SYSTEM TEST VECTORS PASSED COMPLETELY [100% SUCCESS]\n";
    std::cout << "========================================================\n";

    return 0;
}
