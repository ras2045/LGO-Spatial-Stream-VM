#include <iostream>
#include <iomanip>
#include "tpr_vm_engine.hpp"
#include "tpr_asm.hpp"

int main() {
    std::cout << "========================================================\n";
    std::cout << " COMPILING RAW TEXT SCRIPT RUN THROUGH FRONTEND PARSER  \n";
    std::cout << "========================================================\n\n";

    std::string geometricScript = R"(
        ; --- Phase 1: Clear and Build Boundary State ---
        LOAD_IMM tA, 0x0005000500050005
        MUL      tA, 0                       ; Force ground line collapse
        LOAD_IMM tB, 0x1000100010001000
        OR       tA, tB                      ; Verify structural OR gate
        LOAD_IMM tC, 0xFFFFFFFFFFFFFFFF
        NOT      tC                          ; Invert saturation point

        ; --- Phase 2: Logic Cross Mixing ---
        LOAD_IMM tA, 0xAAAA0000BBBB0000
        MOV      tB, tA
        MOV      tC, tB
        MOV      tX, tC
        LOAD_IMM tTMP, 0x5555FFFF5555FFFF
        XOR      tX, tTMP                    ; Core entropy filter mixture

        ; --- Phase 3: Stack Memory Guarding ---
        PUSH     tX                          ; Safekeeping current context state
        LOAD_IMM tX, 0x0000000000000000      ; Temporary purge
        POP      tX                          ; Safe structural retrieval

        ; --- Phase 4: Text Label Based Countdown Loop ---
        LOAD_IMM tA, 0x0001000100010001
        MUL      tA, 3                       ; Set decrement cycle count to 3
        LOAD_IMM tB, 0x0001000100010001      ; Metric step increment variable

    LOOP_HEAD:
        JZ       EXIT_PAD                    ; Dynamic label tracking jump out
        SUB      tA, tB                      ; Decrement counter sequence
        JMP      LOOP_HEAD                   ; Spin back up to loop header text label

    EXIT_PAD:
        LOAD_IMM tTMP, 0x00000000DEADC001    ; Final verification payload signature
    )";

    std::cout << " Text Script loaded. Calling Compiler Frontend...\n";
    
    std::vector<tpr::BytecodeInstruction> compiledBytecode;
    try {
        compiledBytecode = tpr::Assembler::compile(geometricScript);
        std::cout << " Assembly Compilation Complete. Generated " << compiledBytecode.size() << " bytecode chunks.\n";
    } catch (const std::exception& e) {
        std::cerr << " PARSING COMPILER INTERRUPT: " << e.what() << "\n";
        return 1;
    }

    std::cout << " Injecting bytecode vector directly into Hardware VM Core...\n\n";
    tpr::VirtualMachine vm;
    vm.executeProgram(compiledBytecode);

    tpr::RegisterFile& rf = vm.getRegisterFile();
    tpr::LatticeState stateTA = rf.read(tpr::REG_TA);
    tpr::LatticeState stateTX = rf.read(tpr::REG_TX);
    tpr::LatticeState stateTTMP = rf.read(tpr::REG_TMP);

    std::cout << "[POST-COMPILATION ENGINE VERIFICATION STATE]\n";
    // Explicitly enforce right alignment for data fields to prevent formatting leaks
    std::cout << "  Register [tA]   -> Token: 0x" << std::right << std::hex << std::setw(16) << std::setfill('0') << stateTA.rawBitstream << "\n";
    std::cout << "  Register [tX]   -> Token: 0x" << std::right << std::hex << std::setw(16) << std::setfill('0') << stateTX.rawBitstream << "\n";
    std::cout << "  Register [tTMP] -> Token: 0x" << std::right << std::hex << std::setw(16) << std::setfill('0') << stateTTMP.rawBitstream << "\n\n";

    std::cout << "========================================================\n";
    // Checking against the true raw literal parsed by the compiler
    if (stateTTMP.rawBitstream == 0x00000000DEADC001 && stateTA.rawBitstream == 0) {
        std::cout << " SUCCESS: FRONTEND TEXT PARSING IS COMPLETE AND AIRTIGHT \n";
    } else {
        std::cout << " CRISIS: DATA VALUE MISALIGNMENT DETECTED             \n";
    }
    std::cout << "========================================================\n";

    return 0;
}
