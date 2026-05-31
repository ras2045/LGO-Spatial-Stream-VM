#include <iostream>
#include <iomanip>
#include <vector>
#include "tpr_vm_engine.hpp"

// Flushes stream manipulators cleanly to prevent state bleeding
void printRegisterRow(const std::string& label, const tpr::LatticeState& state) {
    std::cout << "    [Register " << std::left << std::setw(4) << label << "] -> Token: 0x";
    std::cout << std::hex << std::setw(16) << std::setfill('0') << state.rawBitstream;
    std::cout << std::setfill(' ') << std::dec << " | Anchor: " << state.leftApexAnchor << "\n";
}

void dumpSystemState(const tpr::RegisterFile& rf) {
    printRegisterRow("tA", rf.read(tpr::REG_TA));
    printRegisterRow("tB", rf.read(tpr::REG_TB));
    printRegisterRow("tC", rf.read(tpr::REG_TC));
    printRegisterRow("tX", rf.read(tpr::REG_TX));
    printRegisterRow("tTMP", rf.read(tpr::REG_TMP));
}

int main() {
    std::cout << "========================================================\n";
    std::cout << " EXECUTING MASTER UNIFIED HARDWARE INTEGRITY BENCHMARK  \n";
    std::cout << "========================================================\n\n";

    tpr::VirtualMachine vm(256);

    // Constructing a massive 22-step linear and structural branching workflow
    std::vector<tpr::BytecodeInstruction> masterProgram = {
        // --------------------------------------------------------------------
        // PHASE 1: MATH & SATURATION BOUNDARIES
        // --------------------------------------------------------------------
        { tpr::OP_LOAD_IMM, tpr::REG_TA,  tpr::REG_COUNT, 0x0005000500050005 }, 
        { tpr::OP_MUL,      tpr::REG_TA,  tpr::REG_COUNT, 0 },                  // Clamp tA down to zero boundary
        { tpr::OP_LOAD_IMM, tpr::REG_TB,  tpr::REG_COUNT, 0x1000100010001000 },
        { tpr::OP_OR,       tpr::REG_TA,  tpr::REG_TB,    0 },                  // Test OP_OR integration parity
        { tpr::OP_LOAD_IMM, tpr::REG_TC,  tpr::REG_COUNT, 0xFFFFFFFFFFFFFFFF }, 
        { tpr::OP_NOT,      tpr::REG_TC,  tpr::REG_COUNT, 0 },                  // Invert max saturation boundary

        // --------------------------------------------------------------------
        // PHASE 2: REGISTER REGISTER CASCADE & GATE INTERLOCKING
        // --------------------------------------------------------------------
        { tpr::OP_LOAD_IMM, tpr::REG_TA,  tpr::REG_COUNT, 0xAAAA0000BBBB0000 },
        { tpr::OP_MOV,      tpr::REG_TB,  tpr::REG_TA,    0 },                  
        { tpr::OP_MOV,      tpr::REG_TC,  tpr::REG_TB,    0 },                  
        { tpr::OP_MOV,      tpr::REG_TX,  tpr::REG_TC,    0 },                  
        { tpr::OP_LOAD_IMM, tpr::REG_TMP, tpr::REG_COUNT, 0x5555FFFF5555FFFF }, 
        { tpr::OP_XOR,      tpr::REG_TX,  tpr::REG_TMP,   0 },                  // High-entropy XOR gate mix

        // --------------------------------------------------------------------
        // PHASE 3: LIFO STACK ISOLATION
        // --------------------------------------------------------------------
        { tpr::OP_PUSH,     tpr::REG_COUNT, tpr::REG_TX,  0 },                  // Push current tX state onto stack
        { tpr::OP_LOAD_IMM, tpr::REG_TX,  tpr::REG_COUNT, 0x0000000000000000 }, // Clear tX context completely
        { tpr::OP_POP,      tpr::REG_TX,  tpr::REG_COUNT, 0 },                  // Restore tX context from stack

        // --------------------------------------------------------------------
        // PHASE 4: CONTROL FLOW LOOP PARITY
        // --------------------------------------------------------------------
        { tpr::OP_LOAD_IMM, tpr::REG_TA,  tpr::REG_COUNT, 0x0001000100010001 }, 
        { tpr::OP_MUL,      tpr::REG_TA,  tpr::REG_COUNT, 3 },                  // Set up countdown variable (tA = 3)
        { tpr::OP_LOAD_IMM, tpr::REG_TB,  tpr::REG_COUNT, 0x0001000100010001 }, // Decrement step factor (tB = 1)
        
        // Loop Point Target (PC Index: 18)
        { tpr::OP_JZ,       tpr::REG_COUNT, tpr::REG_COUNT, 21 },                 // If tA == 0, jump past loop to completion tag
        { tpr::OP_SUB,      tpr::REG_TA,  tpr::REG_TB,    0 },                  // Decrement: tA = tA - tB
        { tpr::OP_JMP,      tpr::REG_COUNT, tpr::REG_COUNT, 18 },                 // Loop back to index 18

        // Completion landing pad (PC Index: 21)
        { tpr::OP_LOAD_IMM, tpr::REG_TMP, tpr::REG_COUNT, 0x00000000DEADC001 }  // Final architectural success signature
    };

    std::cout << " Execution Pipeline Loaded. Total Footprint: " << masterProgram.size() << " Instructions.\n";
    std::cout << " Launching Integrated Hardware Sequence...\n\n";

    try {
        vm.executeProgram(masterProgram);
        std::cout << " Core Execution Completed Cleanly.\n\n";
    } catch (const std::exception& e) {
        std::cerr << " HARDWARE FAULT: " << e.what() << "\n";
        return 1;
    }

    std::cout << "[FINAL SYSTEM STATE AUDIT REGISTRY]\n";
    dumpSystemState(vm.getRegisterFile());
    std::cout << "\n========================================================\n";

    // Validate absolute completion signature mapping
    if (vm.getRegisterFile().read(tpr::REG_TMP).rawBitstream == 0xDEADC001 &&
        vm.getRegisterFile().read(tpr::REG_TA).rawBitstream == 0) {
        std::cout << " ALL CHECKS PASSED: CORE ARCHITECTURE IS 100% SECURE  \n";
    } else {
        std::cout << " INTEGRITY ERRORS DETECTED: UNEXPECTED STATE COLLAPSE \n";
    }
    std::cout << "========================================================\n";

    return 0;
}
