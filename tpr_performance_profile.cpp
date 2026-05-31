#include <iostream>
#include <chrono>
#include <vector>
#include <iomanip>
#include "tpr_vm_engine.hpp"
#include "tpr_asm.hpp"

int main() {
    std::cout << "========================================================\n";
    std::cout << "   TPR VIRTUAL CORE VS. NATIVE NANO-BENCHMARK SUITE     \n";
    std::cout << "========================================================\n\n";

    const int ITERATIONS = 100000;
    
    std::string profileScript = R"(
        LOAD_IMM tA, 0x1111222233334444
        LOAD_IMM tB, 0x5555666677778888
        ADD      tA, tB
        MOV      tC, tA
        SUB      tC, tB
        LOAD_IMM tTMP, 0x0F0F0F0F0F0F0F0F
        AND      tC, tTMP
        XOR      tX, tC
        NOT      tX
        MOV      tA, tX
        ADD      tA, tB
        SUB      tA, tC
        XOR      tA, tTMP
        MOV      tB, tA
        NOT      tB
        AND      tB, tTMP
        MOV      tC, tB
        ADD      tC, tA
        XOR      tX, tC
        LOAD_IMM tTMP, 0xDEADC001
    )";

    auto compiledBytecode = tpr::Assembler::compile(profileScript);
    size_t instCountPerRun = compiledBytecode.size();
    size_t totalInstructions = instCountPerRun * ITERATIONS;

    std::cout << " Core Footprint: " << instCountPerRun << " Instructions per block.\n";
    std::cout << " Total Workload: " << totalInstructions << " Total Instructions to process.\n\n";

    // --------------------------------------------------------------------
    // BENCHMARK 1: NATIVE C++ EQUIVALENT OPERATIONS
    // --------------------------------------------------------------------
    std::cout << " [1/2] Executing Native C++ Hardware Baseline... " << std::flush;
    
    // Using volatile vectors to completely stop Dead Code Elimination loops
    volatile uint64_t nA = 0, nB = 0, nC = 0, nX = 0, nTMP = 0;

    auto nativeStart = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < ITERATIONS; ++i) {
        nA = 0x1111222233334444;
        nB = 0x5555666677778888;
        nA += nB;
        nC = nA;
        nC -= nB;
        nTMP = 0x0F0F0F0F0F0F0F0F;
        nC &= nTMP;
        nX ^= nC;
        nX = ~nX;
        nA = nX;
        nA += nB;
        nA -= nC;
        nA ^= nTMP;
        nB = nA;
        nB = ~nB;
        nB &= nTMP;
        nC = nB;
        nC += nA;
        nX ^= nC;
        nTMP = 0xDEADC001;
    }
    auto nativeEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::nano> nativeNs = nativeEnd - nativeStart;
    std::cout << "Done.\n";

    // --------------------------------------------------------------------
    // BENCHMARK 2: TPR GEOMETRIC VM ENGINE
    // --------------------------------------------------------------------
    std::cout << " [2/2] Executing TPR Virtual Core Interpreter... " << std::flush;
    
    tpr::VirtualMachine vm;
    
    auto vmStart = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < ITERATIONS; ++i) {
        vm.executeProgram(compiledBytecode);
    }
    auto vmEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::nano> vmNs = vmEnd - vmStart;
    std::cout << "Done.\n\n";

    // --------------------------------------------------------------------
    // METRICS AND RELATIVE DIFFERENCE CALCULATION
    // --------------------------------------------------------------------
    double nativeSec = nativeNs.count() / 1e9;
    double vmSec = vmNs.count() / 1e9;

    double nativeMips = (totalInstructions / nativeSec) / 1e6;
    double vmMips = (totalInstructions / vmSec) / 1e6;

    double nanosecondsPerVmInst = vmNs.count() / totalInstructions;
    double nanosecondsPerNativeInst = nativeNs.count() / totalInstructions;
    
    double overheadFactor = vmNs.count() / nativeNs.count();

    std::cout << "[PERFORMANCE ANALYTICAL METRICS]\n";
    std::cout << std::fixed << std::setprecision(2);
    
    std::cout << "  Native C++ Execution Time : " << (nativeNs.count() / 1e6) << " ms (" << nativeMips << " MIPS)\n";
    std::cout << "  TPR Virtual Core Exec Time: " << (vmNs.count() / 1e6) << " ms (" << vmMips << " MIPS)\n";
    std::cout << "  Avg Latency per Native Op : " << nanosecondsPerNativeInst << " ns\n";
    std::cout << "  Avg Latency per Virtual Op: " << nanosecondsPerVmInst << " ns\n\n";

    std::cout << "========================================================\n";
    std::cout << " INTERPRETER OVERHEAD / RELATIVE DIFFERENCE FACTOR      \n";
    std::cout << "========================================================\n";
    std::cout << "  Native C++ is " << overheadFactor << "x faster than the Emulated Core.\n";
    std::cout << "  Virtual Execution Penalty: +" << ((overheadFactor - 1.0) * 100.0) << "%\n";
    std::cout << "========================================================\n";

    // Explicitly printing final structural footprints to force memory retention
    uint64_t dummyChecksum = nA + nX + nTMP;
    if (dummyChecksum == 0) std::cout << "State Flush Active.\n";

    return 0;
}
