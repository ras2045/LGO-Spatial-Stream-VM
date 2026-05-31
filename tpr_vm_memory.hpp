#ifndef TPR_VM_MEMORY_HPP
#define TPR_VM_MEMORY_HPP

#include "tpr_core.hpp"
#include <vector>
#include <stdexcept>
#include <string>

namespace tpr {

// Enum to map legacy symbolic register tags to fixed hardware array indices
enum RegisterType {
    REG_TA = 0, // Accumulator Register A
    REG_TB = 1, // Base Register B
    REG_TC = 2, // Counter Register C
    REG_TX = 3, // Data/Extension Register X
    REG_TMP = 4, // Internal Scratchpad Register
    REG_COUNT = 5
};

class RegisterFile {
private:
    LatticeState registers[REG_COUNT];

public:
    RegisterFile() {
        // Zero-initialize all registers to the geometric origin on bootup
        for (int i = 0; i < REG_COUNT; ++i) {
            registers[i].rawBitstream = 0;
            registers[i].leftApexAnchor = 0.0;
            registers[i].windows = {0, 0, 0, 0};
        }
    }

    // Write a resolved geometric state directly into a target register
    void write(RegisterType reg, const LatticeState& state) {
        if (reg >= REG_COUNT) throw std::out_of_range("VM Memory Fault: Invalid register index.");
        registers[reg] = state;
    }

    // Read a geometric state from a target register
    LatticeState read(RegisterType reg) const {
        if (reg >= REG_COUNT) throw std::out_of_range("VM Memory Fault: Invalid register index.");
        return registers[reg];
    }

    // Helper to get symbolic names for terminal outputs
    std::string getRegisterName(RegisterType reg) const {
        switch (reg) {
            case REG_TA: return "tA";
            case REG_TB: return "tB";
            case REG_TC: return "tC";
            case REG_TX: return "tX";
            case REG_TMP: return "tTMP";
            default: return "UNKNOWN";
        }
    }
};

class StackAllocator {
private:
    std::vector<LatticeState> stackSpace;
    size_t stackPointer;
    size_t maxDepth;

public:
    StackAllocator(size_t depth = 1024) : stackPointer(0), maxDepth(depth) {
        stackSpace.resize(depth);
    }

    // PUSH: Save state onto the topological stack frame
    void push(const LatticeState& state) {
        if (stackPointer >= maxDepth) {
            throw std::runtime_error("VM Stack Overflow: Geometric allocation depth exceeded.");
        }
        stackSpace[stackPointer] = state;
        stackPointer++;
    }

    // POP: Deallocate state and pull it back into execution scope
    LatticeState pop() {
        if (stackPointer == 0) {
            throw std::runtime_error("VM Stack Underflow: Attempted to pop from empty memory boundary.");
        }
        stackPointer--;
        return stackSpace[stackPointer];
    }

    // Inspect current stack usage depth
    size_t getStackPointer() const {
        return stackPointer;
    }
};

} // namespace tpr

#endif // TPR_VM_MEMORY_HPP
