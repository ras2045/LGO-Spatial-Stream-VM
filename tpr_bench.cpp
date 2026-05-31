#include <iostream>
#include <chrono>
#include <vector>
#include <iomanip>
#include "tpr_vm_engine.hpp"

void runALUBenchmark(size_t iterations) {
    tpr::VirtualMachine vm;
    std::vector<tpr::BytecodeInstruction> aluProgram;

    // Simulate standard ALU overhead: Load, Add loop, bitwise masking, store
    aluProgram.push_back({tpr::OP_LOAD_IMM, tpr::REG_TA, 0, 0x00000000DEADC001});
    aluProgram.push_back({tpr::OP_LOAD_IMM, tpr::REG_TB, 0, 1625});
    
    for (size_t i = 0; i < iterations; ++i) {
        aluProgram.push_back({tpr::OP_XOR, tpr::REG_TA, tpr::REG_TB, 0});
        aluProgram.push_back({tpr::OP_ADD, tpr::REG_TA, tpr::REG_TB, 0});
    }

    auto start = std::chrono::high_resolution_clock::now();
    vm.executeProgram(aluProgram);
    auto end = std::chrono::high_resolution_clock::now();

    std::chrono::duration<double, std::milli> elapsed = end - start;
    std::cout << "  Legacy ALU Loop Execution Time  : " << std::fixed << std::setprecision(4) << elapsed.count() << " ms\n";
}

void runGeometricBenchmark(size_t iterations) {
    tpr::VirtualMachine vm;
    std::vector<tpr::BytecodeInstruction> geoProgram;

    // Simulate Geometric topology: Anchor at center window, execute DCI transformation pass
    geoProgram.push_back({tpr::OP_LOAD_IMM, tpr::REG_TB, 0, 1024}); // Left Lobe Center
    geoProgram.push_back({tpr::OP_LOAD_IMM, tpr::REG_TA, 0, 0x00000000DEADC001});

    for (size_t i = 0; i < iterations; ++i) {
        geoProgram.push_back({tpr::OP_DCI, tpr::REG_TA, tpr::REG_TB, 0});
        geoProgram.push_back({tpr::OP_REFLECT, tpr::REG_TB, 0, 0});
    }

    auto start = std::chrono::high_resolution_clock::now();
    vm.executeProgram(geoProgram);
    auto end = std::chrono::high_resolution_clock::now();

    std::chrono::duration<double, std::milli> elapsed = end - start;
    std::cout << "  P18 Geometric Loop Execution Time: " << std::fixed << std::setprecision(4) << elapsed.count() << " ms\n";
}

int main() {
    const size_t ITERATIONS = 2000; // Constrained safely to fit within the VM's 5000 cycle watchdog limit

    std::cout << "========================================================\n";
    std::cout << "        TPR HARDWARE PIPELINE PROFILE BENCHMARK         \n";
    std::cout << "========================================================\n";
    std::cout << " Running operational sweeps over " << ITERATIONS << " cycles...\n\n";

    try {
        runALUBenchmark(ITERATIONS);
        runGeometricBenchmark(ITERATIONS);
    } catch (const std::exception& e) {
        std::cerr << "Benchmark Error: " << e.what() << "\n";
    }

    std::cout << "========================================================\n";
    return 0;
}
