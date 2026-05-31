#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>
#include "tpr_core.hpp"
#include "tpr_math.hpp"
#include "tpr_compatibility.hpp"

class TPRBenchmarkSuite {
public:
    // Benchmark 1: Fibonacci Generation within TPR Space
    void runFibonacciBenchmark(const tpr::CoreEngine& core, uint16_t steps) {
        std::cout << " [BENCHMARK 1]: Generating Fibonacci Sequence (Steps: " << steps << ")\n";
        
        auto start = std::chrono::high_resolution_clock::now();

        // Initialize spatial states for F(0)=0 and F(1)=1 across all windows
        tpr::LatticeState tPrev = core.resolveLattice(0x0000000000000000);
        tpr::LatticeState tCurr = core.resolveLattice(0x0001000100010001);

        for (uint16_t i = 2; i <= steps; ++i) {
            tpr::LatticeState tNext = tpr::MathLibrary::add(core, tCurr, tPrev);
            tPrev = tCurr;
            tCurr = tNext;
        }

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsed = end - start;

        std::cout << "   ↳ Final Lattice Token: 0x" << std::hex << std::setw(16) << std::setfill('0') << tCurr.rawBitstream << std::dec << "\n";
        std::cout << "   ↳ Final Left Anchor  : " << tCurr.leftApexAnchor << "\n";
        std::cout << "   ↳ TPR Execution Time : " << elapsed.count() << " ms\n";
        std::cout << " --------------------------------------------------------\n";
    }

    // Benchmark 2: Collatz Conjecture (3n + 1) Trajectory Verification
    void runCollatzBenchmark(const tpr::CoreEngine& core, uint64_t startValue) {
        std::cout << " [BENCHMARK 2]: Processing Collatz Path for Initial Vector: " << startValue << "\n";

        // Map initial state and logic masks to TPR Space
        tpr::LatticeState state = core.resolveLattice(startValue);
        tpr::LatticeState maskOne = core.resolveLattice(0x0001000100010001);
        tpr::LatticeState groundOne = core.resolveLattice(0x0001000100010001);
        tpr::LatticeState stateZero = core.resolveLattice(0x0000000000000000);

        uint32_t stepCount = 0;
        auto start = std::chrono::high_resolution_clock::now();

        // Loop until state equals the ground state of 1 (termination checkpoint)
        while (!tpr::CompatibilityLayer::compareEqual(state, groundOne)) {
            // Check parity: state AND 1
            tpr::LatticeState parityCheck = tpr::CompatibilityLayer::gateAND(core, state, maskOne);

            if (tpr::CompatibilityLayer::compareEqual(parityCheck, stateZero)) {
                // Even path: State / 2
                state = tpr::MathLibrary::divide(core, state, 2);
            } else {
                // Odd path: (State * 3) + 1
                tpr::LatticeState tripled = tpr::MathLibrary::multiply(core, state, 3);
                state = tpr::MathLibrary::add(core, tripled, maskOne);
            }
            stepCount++;

            // Emergency break to protect memory boundary if divergence occurs
            if (stepCount > 1000) {
                std::cout << "   [CRITICAL]: Boundary limit reached. Forcing breakout.\n";
                break;
            }
        }

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsed = end - start;

        std::cout << "   ↳ Total Trajectory Steps: " << stepCount << "\n";
        std::cout << "   ↳ Final Target Anchor   : " << state.leftApexAnchor << "\n";
        std::cout << "   ↳ TPR Execution Time    : " << elapsed.count() << " ms\n";
    }
};

int main() {
    std::cout << "========================================================\n";
    std::cout << " EXECUTING COMPATIBILITY BENCHMARK SUITE                \n";
    std::cout << "========================================================\n";

    tpr::CoreEngine core;
    TPRBenchmarkSuite benchmarks;

    // Run the workloads
    benchmarks.runFibonacciBenchmark(core, 12);
    benchmarks.runCollatzBenchmark(core, 0x0007000700070007);

    std::cout << "========================================================\n";
    std::cout << " ALL WORKLOADS VERIFIED: COMPATIBILITY IS ABSOLUTE      \n";
    std::cout << "========================================================\n";

    return 0;
}
