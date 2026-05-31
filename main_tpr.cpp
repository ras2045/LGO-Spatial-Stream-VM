#include <iostream>
#include <iomanip>
#include "tpr_core.hpp"

// Example of a higher-level operation built entirely on top of the Core Engine
void executeCompressionTelemetry(const tpr::LatticeState& state) {
    std::cout << "--- [HIGHER LEVEL APPLICATION LAYER CALLED] ---\n";
    std::cout << "Target Bitstream Token: 0x" << std::hex << state.rawBitstream << std::dec << "\n";
    std::cout << "Calculated Left Anchor: " << state.leftApexAnchor << "\n";
    
    // High-level decision engine operating entirely on spatial properties
    if (state.leftApexAnchor < 0) {
        std::cout << ">> Action: Asymptotic tension verified. Compressing as HIGH-ENTROPY token.\n";
    } else {
        std::cout << ">> Action: Balanced state verified. Compressing as REGULAR-LINEAR token.\n";
    }
    std::cout << "------------------------------------------------\n\n";
}

int main() {
    std::cout << "Booting System Environment...\n";
    
    // Instantiating the universal engine once
    tpr::CoreEngine core;
    std::cout << "TPR Universal Core Synchronized and Ready.\n\n";

    // Simulating higher-level sequential processing calls
    uint64_t stream1 = 0x0001000200030004;
    uint64_t stream2 = 0x0005000A0003000C;

    tpr::LatticeState state1 = core.resolveLattice(stream1);
    executeCompressionTelemetry(state1);

    tpr::LatticeState state2 = core.resolveLattice(stream2);
    executeCompressionTelemetry(state2);

    return 0;
}
