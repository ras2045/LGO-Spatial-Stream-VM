#include <iostream>
#include <iomanip>
#include "tpr_vm_engine.hpp"

void printVMRegister(const tpr::RegisterFile& rf, tpr::RegisterType reg) {
    tpr::LatticeState state = rf.read(reg);
    std::cout << "  [Register " << rf.getRegisterName(reg) << "] Stream: 0x"
              << std::hex << std::setw(16) << std::setfill('0') << state.rawBitstream << std::dec
              << " | Coordinate Anchor: " << state.leftApexAnchor << "\n";
}

int main() {
    std::cout << "========================================================\n";
    std::cout << " ASSEMBLING AND LINKING COMPLETE TPR COMPATIBLE PROGRAM \n";
    std::cout << "========================================================\n";

    tpr::VirtualMachine vm;

    // Build a structured, step-by-step sequential bytecode program array
    std::vector<tpr::BytecodeInstruction> program = {
        // 1. Stage baseline inputs into registers
        { tpr::OP_LOAD_IMM, tpr::REG_TA,  tpr::REG_COUNT, 0x0002000400060008 }, // LOAD tA, 0x0002000400060008
        { tpr::OP_LOAD_IMM, tpr::REG_TB,  tpr::REG_COUNT, 0x0001000100010001 }, // LOAD tB, 0x0001000100010001
        
        // 2. Perform register arithmetic 
        { tpr::OP_ADD,      tpr::REG_TA,  tpr::REG_TB,    0 },                  // ADD tA, tB  (tA becomes 0x0003000500070009)
        { tpr::OP_MUL,      tpr::REG_TA,  tpr::REG_COUNT, 2 },                  // MUL tA, 2   (tA becomes 0x0006000a000e0012)
        
        // 3. Stash execution context onto the structural stack 
        { tpr::OP_PUSH,     tpr::REG_COUNT, tpr::REG_TA,  0 },                  // PUSH tA
        
        // 4. Overwrite register via a logic gate mask operation
        { tpr::OP_LOAD_IMM, tpr::REG_TC,  tpr::REG_COUNT, 0x000F000F000F000F }, // LOAD tC, mask
        { tpr::OP_AND,      tpr::REG_TA,  tpr::REG_TC,    0 },                  // AND tA, tC  (Alters execution state)
        
        // 5. Restore original calculation context back from stack to data register tX
        { tpr::OP_POP,      tpr::REG_TX,  tpr::REG_COUNT, 0 }                   // POP tX
    };

    std::cout << " Program Linked successfully. Code footprint: " << program.size() << " instructions.\n";
    std::cout << " Running bytecode stack assembly stream...\n\n";

    // Fire processing loop
    vm.executeProgram(program);

    // Pull metrics directly from VM memory space post-run
    tpr::RegisterFile& postRegs = vm.getRegisterFile();

    std::cout << "[POST-EXECUTION REGISTER DUMP]\n";
    printVMRegister(postRegs, tpr::REG_TA);  // Shows modified state post-AND mask execution
    printVMRegister(postRegs, tpr::REG_TB);  // Shows preserved original input state
    printVMRegister(postRegs, tpr::REG_TC);  // Shows logic filter register
    printVMRegister(postRegs, tpr::REG_TX);  // Shows perfectly restored state pulled from stack memory

    std::cout << "========================================================\n";
    std::cout << " PROGRAM COMPLETE: HARDWARE ARCHITECTURE LINKED FLUSH   \n";
    std::cout << "========================================================\n";

    return 0;
}
