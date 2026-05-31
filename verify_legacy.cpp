#include <iostream>
#include <iomanip>
#include "tpr_core.hpp"
#include "tpr_compatibility.hpp"

void printBinaryState(const std::string& label, const tpr::LatticeState& state) {
    std::cout << "  " << label << " Token: 0x" << std::hex << std::setw(16) << std::setfill('0') << state.rawBitstream << std::dec << "\n";
    std::cout << "    Geometric Anchor: " << state.leftApexAnchor << "\n";
}

int main() {
    std::cout << "========================================================\n";
    std::cout << " BOOTING TPR LEGACY COMPATIBILITY DEPENDENCY LAYER      \n";
    std::cout << "========================================================\n";

    tpr::CoreEngine core;
    
    // Load two classic legacy data states
    tpr::LatticeState registerAlpha = core.resolveLattice(0x00FF00FF00FF00FF);
    tpr::LatticeState registerBeta  = core.resolveLattice(0x0F0F0F0F0F0F0F0F);

    std::cout << "[Evaluating Legacy Registers As Geometric States]\n";
    printBinaryState("Reg Alpha", registerAlpha);
    printBinaryState("Reg Beta ", registerBeta);
    std::cout << "--------------------------------------------------------\n\n";

    // 1. Verify AND Gate Compatibility
    tpr::LatticeState andResult = tpr::CompatibilityLayer::gateAND(core, registerAlpha, registerBeta);
    std::cout << "[LOGIC GATE COMPATIBILITY TESTS]\n";
    printBinaryState("Executed AND", andResult); // Expected: 0x000F000F000F000F

    // 2. Verify XOR Gate Compatibility
    tpr::LatticeState xorResult = tpr::CompatibilityLayer::gateXOR(core, registerAlpha, registerBeta);
    printBinaryState("Executed XOR", xorResult); // Expected: 0x0FFF0FFF0FFF0FFF

    // 3. Verify NOT Gate Reflection
    tpr::LatticeState notResult = tpr::CompatibilityLayer::gateNOT(core, registerAlpha);
    printBinaryState("Executed NOT (Reg Alpha)", notResult); // Expected: 0xFF00FF00FF00FF00
    std::cout << "--------------------------------------------------------\n\n";

    // 4. Verify Relational Comparators
    std::cout << "[RELATIONAL OPERATOR COMPATIBILITY TESTS]\n";
    bool isEqual = tpr::CompatibilityLayer::compareEqual(registerAlpha, registerBeta);
    bool isLess  = tpr::CompatibilityLayer::compareLessThan(registerAlpha, registerBeta);
    
    std::cout << "  Is Alpha == Beta? -> " << (isEqual ? "TRUE (1)" : "FALSE (0)") << "\n";
    std::cout << "  Is Alpha < Beta?  -> " << (isLess ? "TRUE (1)" : "FALSE (0)") << "\n";
    std::cout << "========================================================\n";

    return 0;
}
