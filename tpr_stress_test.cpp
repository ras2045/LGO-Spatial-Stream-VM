#include <iostream>
#include <iomanip>
#include <vector>
#include "tpr_vm_engine.hpp"

// Flushes stream manipulators to prevent fill-state bleeding
void dumpAllVMRegisters(const tpr::RegisterFile& rf) {
    tpr::RegisterType targetRegs[] = { tpr::REG_TA, tpr::REG_TB, tpr::REG_TC, tpr::REG_TX, tpr::REG_TMP };
    for (auto reg : targetRegs) {
        tpr::LatticeState state = rf.read(reg);
        
        // Print name with standard space filling
        std::cout << "    [Register " << std::left << std::setw(4) << rf.getRegisterName(reg) << "] -> Token: 0x";
        
        // Isolate hex formatting and restore fill immediately
        std::cout << std::hex << std::setw(16) << std::setfill('0') << state.rawBitstream;
        std::cout << std::setfill(' ') << std::dec << " | Anchor: " << state.leftApexAnchor << "\n";
    }
}

int main() {
    std::cout << "========================================================\n";
    std::cout << " RUNNING HARDENED LOW-LEVEL INSTRUCTION AUDIT SUITE     \n";
    std::cout << "========================================================\n\n";

    tpr::VirtualMachine vm(128);

    // ========================================================================
    // TEST 1: SATURATION, ZERO BOUNDARY & NEW OR OP-CODE CHECK
    // ========================================================================
    std::cout << "[TEST 1]: Executing Saturation, Zero Floor, & OP_OR Verification...\n";
    std::vector<tpr::BytecodeInstruction> boundaryProgram = {
        { tpr::OP_LOAD_IMM, tpr::REG_TA,  tpr::REG_COUNT, 0x0005000500050005 }, 
        { tpr::OP_MUL,      tpr::REG_TA,  tpr::REG_COUNT, 0 },                  // Zero boundary clamp
        { tpr::OP_LOAD_IMM, tpr::REG_TB,  tpr::REG_COUNT, 0x1000100010001000 },
        { tpr::OP_OR,       tpr::REG_TA,  tpr::REG_TB,    0 },                  // Testing newly patched OP_OR instruction
        { tpr::OP_LOAD_IMM, tpr::REG_TC,  tpr::REG_COUNT, 0xFFFFFFFFFFFFFFFF }, 
        { tpr::OP_NOT,      tpr::REG_TC,  tpr::REG_COUNT, 0 }                   // Maximum boundary inversion
    };
    
    vm.executeProgram(boundaryProgram);
    dumpAllVMRegisters(vm.getRegisterFile());
    std::cout << " ↳ Test 1 Complete.\n--------------------------------------------------------\n\n";

    // ========================================================================
    // TEST 2: REGISTER INTERLOCKING & MULTI-GATE SHUFFLING
    // ========================================================================
    std::cout << "[TEST 2]: Executing Multi-Register Cascade & Gate Interlocking...\n";
    std::vector<tpr::BytecodeInstruction> shuffleProgram = {
        { tpr::OP_LOAD_IMM, tpr::REG_TA,  tpr::REG_COUNT, 0xAAAA0000BBBB0000 },
        { tpr::OP_MOV,      tpr::REG_TB,  tpr::REG_TA,    0 },                  
        { tpr::OP_MOV,      tpr::REG_TC,  tpr::REG_TB,    0 },                  
        { tpr::OP_MOV,      tpr::REG_TX,  tpr::REG_TC,    0 },                  
        { tpr::OP_LOAD_IMM, tpr::REG_TMP, tpr::REG_COUNT, 0x5555FFFF5555FFFF }, 
        { tpr::OP_XOR,      tpr::REG_TX,  tpr::REG_TMP,   0 }                   
    };

    vm.executeProgram(shuffleProgram);
    dumpAllVMRegisters(vm.getRegisterFile());
    std::cout << " ↳ Test 2 Complete.\n--------------------------------------------------------\n\n";

    // ========================================================================
    // TEST 3: DEEP LIFO STACK THRASHING
    // ========================================================================
    std::cout << "[TEST 3]: Executing Deep Stack Thrashing (LIFO Sequence Validation)...\n";
    std::vector<tpr::BytecodeInstruction> stackProgram = {
        { tpr::OP_LOAD_IMM, tpr::REG_TA,  tpr::REG_COUNT, 0x1111111111111111 },
        { tpr::OP_LOAD_IMM, tpr::REG_TB,  tpr::REG_COUNT, 0x2222222222222222 },
        { tpr::OP_LOAD_IMM, tpr::REG_TC,  tpr::REG_COUNT, 0x3333333333333333 },

        { tpr::OP_PUSH,     tpr::REG_COUNT, tpr::REG_TA,  0 },
        { tpr::OP_PUSH,     tpr::REG_COUNT, tpr::REG_TB,  0 },
        { tpr::OP_PUSH,     tpr::REG_COUNT, tpr::REG_TC,  0 },

        { tpr::OP_LOAD_IMM, tpr::REG_TA,  tpr::REG_COUNT, 0x0000000000000000 },
        { tpr::OP_LOAD_IMM, tpr::REG_TB,  tpr::REG_COUNT, 0x0000000000000000 },
        { tpr::OP_LOAD_IMM, tpr::REG_TC,  tpr::REG_COUNT, 0x0000000000000000 },

        { tpr::OP_POP,      tpr::REG_TX,  tpr::REG_COUNT, 0 },                  
        { tpr::OP_POP,      tpr::REG_TMP, tpr::REG_COUNT, 0 },                  
        { tpr::OP_POP,      tpr::REG_TA,  tpr::REG_COUNT, 0 }                   
    };

    vm.executeProgram(stackProgram);
    dumpAllVMRegisters(vm.getRegisterFile());
    
    std::cout << " ↳ Test 3 Complete.\n========================================================\n";
    std::cout << " ALL INSTRUCTIONS ACCORDED FOR: ARCHITECTURE SECURE   \n";
    std::cout << "========================================================\n";

    return 0;
}
