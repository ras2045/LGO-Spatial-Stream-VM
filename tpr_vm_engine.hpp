#ifndef TPR_VM_ENGINE_HPP
#define TPR_VM_ENGINE_HPP

#include <vector>
#include <string>
#include <stdexcept>
#include <cstdint>
#include <algorithm>

namespace tpr {

    enum Opcode : uint8_t {
        OP_LOAD_IMM = 0x01, OP_ADD = 0x02,  OP_SUB = 0x03,  OP_MUL = 0x04,
        OP_DIV      = 0x05, OP_AND = 0x06,  OP_OR  = 0x07,  OP_XOR = 0x08,
        OP_NOT      = 0x09, OP_MOV = 0x0A,  OP_JZ  = 0x0B,  OP_JNZ = 0x0C,
        OP_JMP      = 0x0D, OP_PUSH = 0x0E, OP_POP = 0x0F,
        OP_LOAD     = 0x10, OP_STORE = 0x11, OP_REFLECT = 0x12,
        OP_DCI      = 0x13,
        OP_FOLD     = 0x14  // Multi-Lobe Cross-Mapping Folding Operation
    };

    enum Register : uint8_t {
        REG_TA = 0, REG_TB = 1, REG_TC = 2, REG_TX = 3, REG_TMP = 4, REG_COUNT = 5
    };

    struct BytecodeInstruction {
        Opcode op;
        uint8_t regDest;
        uint8_t regSrc;
        uint64_t immediate;
    };

    struct LatticeState {
        uint64_t rawBitstream;
    };

    class RegisterFile {
    private:
        LatticeState registers[REG_COUNT];
    public:
        RegisterFile() { clear(); }
        void clear() {
            for (int i = 0; i < REG_COUNT; ++i) registers[i].rawBitstream = 0;
        }
        LatticeState read(uint8_t reg) const {
            if (reg >= REG_COUNT) throw std::out_of_range("Register index out of bounds.");
            return registers[reg];
        }
        void write(uint8_t reg, uint64_t value) {
            if (reg >= REG_COUNT) throw std::out_of_range("Register index out of bounds.");
            registers[reg].rawBitstream = value;
        }
    };

    class VirtualMachine {
    private:
        RegisterFile rf;
        std::vector<uint64_t> stack;
        std::vector<uint64_t> ram;
        size_t programCounter;
        const size_t WATCHDOG_LIMIT = 5000;
        const size_t RAM_WORDS = 4096;

    public:
        VirtualMachine() : programCounter(0) {
            ram.resize(RAM_WORDS, 0);
        }

        RegisterFile& getRegisterFile() { return rf; }
        const std::vector<uint64_t>& getRAM() const { return ram; }

        void executeProgram(const std::vector<BytecodeInstruction>& program) {
            rf.clear();
            stack.clear();
            std::fill(ram.begin(), ram.end(), 0);
            programCounter = 0;
            size_t totalCycles = 0;

            while (programCounter < program.size()) {
                if (++totalCycles > WATCHDOG_LIMIT) {
                    throw std::runtime_error("CRITICAL SAFETY INTERRUPT: Watchdog limit exceeded.");
                }

                const auto& inst = program[programCounter];
                bool branched = false;

                switch (inst.op) {
                    case OP_LOAD_IMM: rf.write(inst.regDest, inst.immediate); break;
                    case OP_ADD: rf.write(inst.regDest, rf.read(inst.regDest).rawBitstream + rf.read(inst.regSrc).rawBitstream); break;
                    case OP_SUB: rf.write(inst.regDest, rf.read(inst.regDest).rawBitstream - rf.read(inst.regSrc).rawBitstream); break;
                    case OP_MUL: rf.write(inst.regDest, rf.read(inst.regDest).rawBitstream * rf.read(inst.regSrc).rawBitstream); break;
                    case OP_DIV: {
                        uint64_t divisor = rf.read(inst.regSrc).rawBitstream;
                        if (divisor == 0) throw std::runtime_error("MATH FAULT: Division by Zero detected.");
                        rf.write(inst.regDest, rf.read(inst.regDest).rawBitstream / divisor);
                        break;
                    }
                    case OP_AND: rf.write(inst.regDest, rf.read(inst.regDest).rawBitstream & rf.read(inst.regSrc).rawBitstream); break;
                    case OP_OR:  rf.write(inst.regDest, rf.read(inst.regDest).rawBitstream | rf.read(inst.regSrc).rawBitstream); break;
                    case OP_XOR: rf.write(inst.regDest, rf.read(inst.regDest).rawBitstream ^ rf.read(inst.regSrc).rawBitstream); break;
                    case OP_NOT: rf.write(inst.regDest, ~rf.read(inst.regDest).rawBitstream); break;
                    case OP_MOV: rf.write(inst.regDest, rf.read(inst.regSrc).rawBitstream); break;
                    case OP_JZ:
                        if (rf.read(inst.regDest).rawBitstream == 0) { programCounter = inst.immediate; branched = true; }
                        break;
                    case OP_JNZ:
                        if (rf.read(inst.regDest).rawBitstream != 0) { programCounter = inst.immediate; branched = true; }
                        break;
                    case OP_JMP: programCounter = inst.immediate; branched = true; break;
                    case OP_PUSH: stack.push_back(rf.read(inst.regDest).rawBitstream); break;
                    case OP_POP:
                        if (stack.empty()) throw std::runtime_error("STACK UNDERFLOW: Pop executed on empty stack.");
                        rf.write(inst.regDest, stack.back()); stack.pop_back();
                        break;
                    case OP_LOAD: {
                        uint64_t targetAddress = rf.read(inst.regSrc).rawBitstream % RAM_WORDS;
                        rf.write(inst.regDest, ram[targetAddress]);
                        break;
                    }
                    case OP_STORE: {
                        uint64_t targetAddress = rf.read(inst.regSrc).rawBitstream % RAM_WORDS;
                        ram[targetAddress] = rf.read(inst.regDest).rawBitstream;
                        break;
                    }
                    case OP_REFLECT: {
                        uint64_t currentAddr = rf.read(inst.regDest).rawBitstream % RAM_WORDS;
                        uint64_t reflectedAddr = (currentAddr + (RAM_WORDS / 2)) % RAM_WORDS;
                        rf.write(inst.regDest, reflectedAddr);
                        break;
                    }
                    case OP_DCI: {
                        uint64_t currentCoordinate = rf.read(inst.regSrc).rawBitstream % RAM_WORDS;
                        if (currentCoordinate == 1024 || currentCoordinate == 3072) {
                            uint64_t tokenVal = rf.read(inst.regDest).rawBitstream;
                            uint64_t structuralImpedance = (tokenVal ^ 1625) + (currentCoordinate * 1625);
                            rf.write(inst.regDest, structuralImpedance);
                        } else {
                            throw std::runtime_error("GEOMETRIC ALIGNMENT FAULT: DCI modification attempted outside Zeta Zero Window.");
                        }
                        break;
                    }
                    case OP_FOLD: {
                        uint64_t currentCoordinate = rf.read(inst.regSrc).rawBitstream % RAM_WORDS;
                        if (currentCoordinate == 1024) {
                            uint64_t tokenVal = rf.read(inst.regDest).rawBitstream;
                            
                            // 1. Compute Left Lobe 1.625 DCI State Change
                            uint64_t dciState = (tokenVal ^ 1625) + (1024 * 1625);
                            
                            // 2. Execute Topological Inversion (The Fold)
                            uint64_t foldedInverse = ~dciState;
                            
                            // 3. Instant project straight onto Right Lobe Matrix Space (3072)
                            ram[3072] = foldedInverse;
                            
                            // Update destination register to track structural state parity
                            rf.write(inst.regDest, dciState);
                        } else {
                            throw std::runtime_error("GEOMETRIC ALIGNMENT FAULT: Multi-Lobe Fold must originate at Left Lobe Center (1024).");
                        }
                        break;
                    }
                }

                if (!branched) programCounter++;
            }
        }
    };
}

#endif
