#include <iostream>
#include <iomanip>
#include "tpr_core.hpp"

class TPRMultiplier {
public:
    // Executes direct geometric multiplication via scalar dilation
    tpr::LatticeState executeDilation(const tpr::CoreEngine& core, const tpr::LatticeState& baseState, uint16_t multiplier) {
        tpr::LatticeState result;

        // 1. Dilate the linear coordinate windows instantly
        result.windows.windowA = baseState.windows.windowA * multiplier;
        result.windows.windowB = baseState.windows.windowB * multiplier;
        result.windows.windowC = baseState.windows.windowC * multiplier;
        result.windows.windowD = baseState.windows.windowD * multiplier;

        // Reconstruct the 64-bit token from the dilated spatial windows
        result.rawBitstream = (static_cast<uint64_t>(result.windows.windowA) << 48) |
                              (static_cast<uint64_t>(result.windows.windowB) << 32) |
                              (static_cast<uint64_t>(result.windows.windowC) << 16) |
                              (static_cast<uint64_t>(result.windows.windowD));

        // 2. Resolve the new spatial coordinates natively through the core
        return core.resolveLattice(result.rawBitstream);
    }
};

int main() {
    std::cout << "Initializing TPR Global Dilation Engine...\n";
    tpr::CoreEngine core;
    TPRMultiplier multiplierEngine;

    // Load base State 1 (0x0001000200030004)
    tpr::LatticeState state1 = core.resolveLattice(0x0001000200030004);
    uint16_t M = 3;

    std::cout << "Executing Global Lattice Dilation (Scale Factor: " << M << ")...\n\n";

    // Run the dilation transformation
    tpr::LatticeState dilatedState = multiplierEngine.executeDilation(core, state1, M);

    // Calculate the expected linear anchor vs the actual topological anchor
    double expectedLinearAnchor = state1.leftApexAnchor * M;
    double kDilationGap = expectedLinearAnchor - dilatedState.leftApexAnchor;

    std::cout << "========================================================\n";
    std::cout << " GLOBAL DILATION OPERATION COMPLETED\n";
    std::cout << "========================================================\n";
    std::cout << " Base State 1 Left Anchor: " << state1.leftApexAnchor << "\n";
    std::cout << " Expected Linear Scale   : " << expectedLinearAnchor << " (" << state1.leftApexAnchor << " * " << M << ")\n";
    std::cout << "--------------------------------------------------------\n";
    std::cout << " True Dilated Left Anchor: " << dilatedState.leftApexAnchor << "\n";
    std::cout << " Resulting Bitstream Token: 0x" << std::hex << std::setw(16) << std::setfill('0') << dilatedState.rawBitstream << std::dec << "\n";
    std::cout << "--------------------------------------------------------\n";
    std::cout << " K_dilation_gap Invariant: " << kDilationGap << " Metric Units\n";
    std::cout << "========================================================\n";

    return 0;
}
