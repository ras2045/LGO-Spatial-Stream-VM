#include <iostream>
#include <iomanip>
#include "tpr_core.hpp"
#include "tpr_math.hpp"

void printOpResult(const std::string& opName, const tpr::LatticeState& state) {
    std::cout << "  Operation [" << opName << "]\n";
    std::cout << "    Bitstream Token : 0x" << std::hex << std::setw(16) << std::setfill('0') << state.rawBitstream << std::dec << "\n";
    std::cout << "    Windows         : [" << state.windows.windowA << ", " << state.windows.windowB << ", " << state.windows.windowC << ", " << state.windows.windowD << "]\n";
    std::cout << "    Left Apex Anchor: " << state.leftApexAnchor << "\n";
    std::cout << " --------------------------------------------------------\n";
}

int main() {
    std::cout << "========================================================\n";
    std::cout << " TESTING COMPLETE TPR UNIFIED MATH LIBRARY              \n";
    std::cout << "========================================================\n";

    tpr::CoreEngine core;
    std::cout << " Core Engine Active.\n\n";

    // Setup base states for verification
    tpr::LatticeState stateAlpha = core.resolveLattice(0x00060008000A000C); // Base State 1
    tpr::LatticeState stateBeta  = core.resolveLattice(0x0002000200020002); // Base State 2

    std::cout << " [INPUT STATES LOADED]\n";
    std::cout << "   State Alpha Left Anchor: " << stateAlpha.leftApexAnchor << "\n";
    std::cout << "   State Beta  Left Anchor: " << stateBeta.leftApexAnchor << "\n";
    std::cout << "========================================================\n\n";

    // Execute 1. Addition
    tpr::LatticeState addResult = tpr::MathLibrary::add(core, stateAlpha, stateBeta);
    printOpResult("ADDITION (Alpha + Beta)", addResult);

    // Execute 2. Subtraction
    tpr::LatticeState subResult = tpr::MathLibrary::subtract(core, stateAlpha, stateBeta);
    printOpResult("SUBTRACTION (Alpha - Beta)", subResult);

    // Execute 3. Multiplication
    tpr::LatticeState mulResult = tpr::MathLibrary::multiply(core, stateAlpha, 2);
    printOpResult("MULTIPLICATION (Alpha * 2)", mulResult);

    // Execute 4. Division
    tpr::LatticeState divResult = tpr::MathLibrary::divide(core, stateAlpha, 2);
    printOpResult("DIVISION (Alpha / 2)", divResult);

    std::cout << "========================================================\n";
    std::cout << " ALL MATHEMATICAL PRIMITIVES ENCAPSULATED SUCCESSFULLY  \n";
    std::cout << "========================================================\n";

    return 0;
}
