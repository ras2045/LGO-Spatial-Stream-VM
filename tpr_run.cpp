#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <chrono>
#include "tpr_vm_engine.hpp"
#include "tpr_asm.hpp"

// Integrated Micro-Preprocessor Engine
std::string runPreprocessor(const std::string& rawSource) {
    std::stringstream ss(rawSource);
    std::string line;
    std::vector<std::pair<std::string, std::string>> macroRegistry;
    std::string processedBody = "";

    while (std::getline(ss, line)) {
        size_t commentPos = line.find(';');
        std::string cleanLine = (commentPos != std::string::npos) ? line.substr(0, commentPos) : line;

        std::stringstream lineStream(cleanLine);
        std::string directive, macroName, macroValue;
        lineStream >> directive;

        if (directive == "%define") {
            lineStream >> macroName >> macroValue;
            if (!macroName.empty() && !macroValue.empty()) {
                macroRegistry.push_back({macroName, macroValue});
            }
        } else {
            processedBody += line + "\n";
        }
    }

    // Prevent partial token subset overwriting by sorting length descending
    std::sort(macroRegistry.begin(), macroRegistry.end(), [](const auto& a, const auto& b) {
        return a.first.length() > b.first.length();
    });

    // Execute Global Token Substitutions
    for (const auto& macro : macroRegistry) {
        size_t searchPos = 0;
        while ((searchPos = processedBody.find(macro.first, searchPos)) != std::string::npos) {
            processedBody.replace(searchPos, macro.first.length(), macro.second);
            searchPos += macro.second.length();
        }
    }

    return processedBody;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "USAGE FAULT: Provide target assembly path. (e.g., ./tpr_run fold_test.tpr)\n";
        return 1;
    }

    std::string filePath = argv[1];
    std::ifstream fileStream(filePath);
    if (!fileStream.is_open()) {
        std::cerr << "DISK CRITICAL: Failed to open targeted source path: " << filePath << "\n";
        return 1;
    }

    std::cout << "========================================================\n";
    std::cout << " INITIALIZING UNIFIED P18 SLIDING TAPE PIPELINE        \n";
    std::cout << "========================================================\n";
    std::cout << " [1] Loading Spatial Assembly: " << filePath << "\n";

    std::stringstream buffer;
    buffer << fileStream.rdbuf();
    fileStream.close();

    // 1. Run Preprocessor and Assembler Pipeline
    std::string preprocessedSource = runPreprocessor(buffer.str());
    std::vector<tpr::BytecodeInstruction> compiledBytecode;
    
    try {
        compiledBytecode = tpr::Assembler::compile(preprocessedSource);
        std::cout << "     Assembly Success. Program Footprint: " << compiledBytecode.size() << " instructions.\n";
    } catch (const std::exception& error) {
        std::cerr << "ASSEMBLER ERROR: " << error.what() << "\n";
        return 1;
    }

    // 2. Initialize the Streaming Tape Payload
    // Generating a 10,000 element transaction data stream to pass down the matrix
    std::cout << " [2] Generating Synthetic External Tape Stream (10,000 Tokens)...\n";
    std::vector<uint64_t> externalTapeStream;
    for (size_t i = 0; i < 10000; ++i) {
        externalTapeStream.push_back((i * 7) ^ 0x00000000DEADC001);
    }

    // 3. Fire the High-Throughput Sliding Tape Execution Loop
    std::cout << " [3] Coupling Stream to Fixed Coordinate Matrix...\n";
    tpr::VirtualMachine vm;
    auto& rf = vm.getRegisterFile();

    auto startTime = std::chrono::high_resolution_clock::now();

    // Streaming mechanics: Stream data chunks through the fixed spatial windows
    size_t activeCoordinate = 0;
    const size_t matrixCapacity = 4096;
    size_t processedCount = 0;
    size_t foldTriggers = 0;

    for (const auto& rawToken : externalTapeStream) {
        // Advance the sliding tape position modulo-style across spatial loop
        activeCoordinate = (activeCoordinate + 1) % matrixCapacity;

        // Map token context to architectural registers before executing the engine
        rf.write(tpr::REG_TA, rawToken);
        rf.write(tpr::REG_TB, activeCoordinate);

        // If data hits the Left Zeta Window boundary, execute the compiled program
        if (activeCoordinate == 1024) {
            try {
                vm.executeProgram(compiledBytecode);
                foldTriggers++;
            } catch (const std::exception& runtimeError) {
                std::cerr << "RUNTIME BREAK: " << runtimeError.what() << "\n";
                return 2;
            }
        }
        processedCount++;
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> executionDuration = endTime - startTime;

    // 4. Output Consolidated Architecture Metrics
    const auto& finalRam = vm.getRAM();
    uint64_t crossProjectedMirrorVal = finalRam[3072];

    std::cout << "\n========================================================\n";
    std::cout << "            PIPELINE EXECUTION METRIC SWEEP             \n";
    std::cout << "========================================================\n";
    std::cout << "  Total Streamed Tokens  : " << processedCount << "\n";
    std::cout << "  Left Lobe Intersects   : " << foldTriggers << "\n";
    std::cout << "  Total Processing Time  : " << std::fixed << std::setprecision(4) << executionDuration.count() << " ms\n";
    std::cout << "  Throughput Velocity    : " << std::fixed << std::setprecision(2) << (processedCount / (executionDuration.count() / 1000.0)) << " tokens/sec\n";
    std::cout << "--------------------------------------------------------\n";
    std::cout << "  Last Projected Mirror State (RAM[3072]):\n  -> 0x" 
              << std::setw(16) << std::setfill('0') << std::hex << crossProjectedMirrorVal << "\n";
    std::cout << "========================================================\n";

    if (foldTriggers > 0 && crossProjectedMirrorVal != 0) {
        std::cout << " STATUS: SLIDING TAPE RUNTIME FULLY OPERATIONAL WITH PARITY\n";
        std::cout << "========================================================\n";
    } else {
        std::cout << " STATUS: DISK STRATIFICATION ANOMALY DETECTED\n";
        std::cout << "========================================================\n";
    }

    return 0;
}
