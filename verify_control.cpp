#include <iostream>
#include <iomanip>
#include <vector>
#include "tpr_vm_engine.hpp"

int main() {
    std::cout << "========================================================\n";
    std::cout << " INITIALIZING CONTROL PATH FLOW VALIDATION RUN          \n";
    std::cout << "========================================================\n";

    tpr::VirtualMachine vm;

    // Constructing an explicit assembly countdown loop
    std::vector<tpr::BytecodeInstruction> loopProgram = {
        // [PC 0]: Load our countdown iterator into the Accumulator (tA = 3)
        { tpr::OP_LOAD_IMM, tpr::REG_TA,   tpr::REG_COUNT, 0x0001000100010001 }, 
        { tpr::OP_MUL,      tpr::REG_TA,   tpr::REG_COUNT, 3 },                  // Multiply to scale token value to 3
        
        // [PC 2]: Load decrement operand step into Base register (tB = 1)
        { tpr::OP_LOAD_IMM, tpr::REG_TB,   tpr::REG_COUNT, 0x0001000100010001 },

        // LOOP HEAD checkpoint
        // [PC 3]: Conditional Branch -> If tA hits Ground Zero state, jump past loop to PC 6
        { tpr::OP_JZ,       tpr::REG_COUNT, tpr::REG_COUNT, 6 },

        // [PC 4]: Loop Body -> Decrement tA by subtracting tB (tA = tA - tB)
        { tpr::OP_SUB,      tpr::REG_TA,   tpr::REG_TB,    0 },

        // [PC 5]: Unconditional Branch -> Jump right back up to the Loop Head at PC 3
        { tpr::OP_JMP,      tpr::REG_COUNT, tpr::REG_COUNT, 3 },

        // LOOP EXIT checkpoint
        // [PC 6]: Target termination confirmation marker -> Flag Data Register to verify safe jump landing
        { tpr::OP_LOAD_IMM, tpr::REG_TX,   tpr::REG_COUNT, 0x000000000000A1A1 }
    };

    std::cout << " Assembly loaded successfully. Step Footprint: " << loopProgram.size() << " instructions.\n";
    std::cout << " Firing Program Counter Loop Execution...\n\n";

    try {
        vm.executeProgram(loopProgram);
        std::cout << " Execution Pipeline halted cleanly.\n\n";
    } catch (const std::exception& e) {
        std::cerr << " RUNTIME CRITICAL CRASH: " << e.what() << "\n";
        return 1;
    }

    tpr::RegisterFile& postRegs = vm.getRegisterFile();
    tpr::LatticeState stateTA = postRegs.read(tpr::REG_TA);
    tpr::LatticeState stateTX = postRegs.read(tpr::REG_TX);

    std::cout << "[POST-LOOP STATE REGISTRY INSPECTION]\n";
    std::cout << "  Register [tA] -> Token: 0x" << std::hex << std::setw(16) << std::setfill('0') 
              << stateTA.rawBitstream << std::dec << " | Anchor: " << stateTA.leftApexAnchor << "\n";
    std::cout << "  Register [tX] -> Token: 0x" << std::hex << std::setw(16) << std::setfill('0') 
              << stateTX.rawBitstream << std::dec << " | Anchor: " << stateTX.leftApexAnchor << "\n";

    std::cout << "========================================================\n";
    if (stateTA.rawBitstream == 0 && stateTX.rawBitstream == 0xA1A1) {
        std::cout << " SUCCESS: CONTROL PATH VALIDATED. JUMPS ARE DETERMINISTIC \n";
    } else {
        std::cout << " FAILURE: RE-AUDIT PROGRAM COUNTER ITERATIONS         \n";
    }
    std::cout << "========================================================\n";

    return 0;
}
