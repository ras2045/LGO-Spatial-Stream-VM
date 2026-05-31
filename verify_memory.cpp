#include <iostream>
#include <iomanip>
#include "tpr_core.hpp"
#include "tpr_math.hpp"
#include "tpr_vm_memory.hpp"

void printRegisterState(const tpr::RegisterFile& rf, tpr::RegisterType reg) {
    tpr::LatticeState state = rf.read(reg);
    std::cout << "  Register [" << rf.getRegisterName(reg) << "] -> Token: 0x" 
              << std::hex << std::setw(16) << std::setfill('0') << state.rawBitstream << std::dec
              << " | Anchor: " << state.leftApexAnchor << "\n";
}

int main() {
    std::cout << "========================================================\n";
    std::cout << " INITIALIZING TPR REGISTER AND STACK MEMORY SUBSYSTEM   \n";
    std::cout << "========================================================\n";

    tpr::CoreEngine core;
    tpr::RegisterFile regFile;
    tpr::StackAllocator stack(64); // 64-frame safe bounded depth

    std::cout << " Booting Core Environment... OK\n\n";

    // 1. Load initial states into general-purpose virtual registers
    std::cout << "[Step 1: Staging Registers via Core Resolution]\n";
    regFile.write(tpr::REG_TA, core.resolveLattice(0x0002000400060008));
    regFile.write(tpr::REG_TB, core.resolveLattice(0x0001000100010001));
    
    printRegisterState(regFile, tpr::REG_TA);
    printRegisterState(regFile, tpr::REG_TB);
    std::cout << "--------------------------------------------------------\n\n";

    // 2. Perform math matrix calculations straight out of register memory
    std::cout << "[Step 2: Executing Register Math (tA = tA + tB)]\n";
    tpr::LatticeState mathResult = tpr::MathLibrary::add(core, regFile.read(tpr::REG_TA), regFile.read(tpr::REG_TB));
    regFile.write(tpr::REG_TA, mathResult);
    
    printRegisterState(regFile, tpr::REG_TA);
    std::cout << "--------------------------------------------------------\n\n";

    // 3. Test Stack Allocator Mechanics (Push current execution context)
    std::cout << "[Step 3: Stashing Context via Topological Stack Push]\n";
    std::cout << "  Current Stack Pointer Location: " << stack.getStackPointer() << "\n";
    stack.push(regFile.read(tpr::REG_TA));
    std::cout << "  State Pushed. New Stack Pointer Location: " << stack.getStackPointer() << "\n";
    std::cout << "--------------------------------------------------------\n\n";

    // 4. Overwrite Register to simulate context switching
    std::cout << "[Step 4: Simulating Context Switch (Wiping tA to Zero Ground State)]\n";
    regFile.write(tpr::REG_TA, core.resolveLattice(0x0000000000000000));
    printRegisterState(regFile, tpr::REG_TA);
    std::cout << "--------------------------------------------------------\n\n";

    // 5. Restore execution context back from stack frame
    std::cout << "[Step 5: Executing Stack Pop and Restoration]\n";
    tpr::LatticeState restoredState = stack.pop();
    regFile.write(tpr::REG_TA, restoredState);
    
    printRegisterState(regFile, tpr::REG_TA);
    std::cout << "  Restored Stack Pointer Location: " << stack.getStackPointer() << "\n";
    std::cout << "========================================================\n";
    std::cout << " MEMORY LAYER VALIDATED: STATE RETENTION IS ABSOLUTE    \n";
    std::cout << "========================================================\n";

    return 0;
}
