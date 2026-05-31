#ifndef TPR_MATH_HPP
#define TPR_MATH_HPP

#include "tpr_core.hpp"
#include <stdexcept>

namespace tpr {

class MathLibrary {
private:
    // Helper to rebuild a 64-bit bitstream from individual 16-bit spatial windows
    static uint64_t packStream(const SpatialPacket& windows) {
        return (static_cast<uint64_t>(windows.windowA) << 48) |
               (static_cast<uint64_t>(windows.windowB) << 32) |
               (static_cast<uint64_t>(windows.windowC) << 16) |
               (static_cast<uint64_t>(windows.windowD));
    }

public:
    // 1. ADDITION: Linear Superposition
    static LatticeState add(const CoreEngine& core, const LatticeState& s1, const LatticeState& s2) {
        SpatialPacket spatial;
        spatial.windowA = s1.windows.windowA + s2.windows.windowA;
        spatial.windowB = s1.windows.windowB + s2.windows.windowB;
        spatial.windowC = s1.windows.windowC + s2.windows.windowC;
        spatial.windowD = s1.windows.windowD + s2.windows.windowD;
        return core.resolveLattice(packStream(spatial));
    }

    // 2. SUBTRACTION: Phase Inversion Vector Translation
    static LatticeState subtract(const CoreEngine& core, const LatticeState& s1, const LatticeState& s2) {
        SpatialPacket spatial;
        spatial.windowA = (s1.windows.windowA > s2.windows.windowA) ? (s1.windows.windowA - s2.windows.windowA) : 0;
        spatial.windowB = (s1.windows.windowB > s2.windows.windowB) ? (s1.windows.windowB - s2.windows.windowB) : 0;
        spatial.windowC = (s1.windows.windowC > s2.windows.windowC) ? (s1.windows.windowC - s2.windows.windowC) : 0;
        spatial.windowD = (s1.windows.windowD > s2.windows.windowD) ? (s1.windows.windowD - s2.windows.windowD) : 0;
        return core.resolveLattice(packStream(spatial));
    }

    // 3. MULTIPLICATION: Global Lattice Dilation
    static LatticeState multiply(const CoreEngine& core, const LatticeState& baseState, uint16_t scalar) {
        SpatialPacket spatial;
        spatial.windowA = baseState.windows.windowA * scalar;
        spatial.windowB = baseState.windows.windowB * scalar;
        spatial.windowC = baseState.windows.windowC * scalar;
        spatial.windowD = baseState.windows.windowD * scalar;
        return core.resolveLattice(packStream(spatial));
    }

    // 4. DIVISION: Fractional Lattice Compression
    static LatticeState divide(const CoreEngine& core, const LatticeState& baseState, uint16_t divisor) {
        if (divisor == 0) {
            throw std::invalid_argument("TPR Matrix Critical: Division by spatial zero origin is undefined.");
        }
        SpatialPacket spatial;
        spatial.windowA = baseState.windows.windowA / divisor;
        spatial.windowB = baseState.windows.windowB / divisor;
        spatial.windowC = baseState.windows.windowC / divisor;
        spatial.windowD = baseState.windows.windowD / divisor;
        return core.resolveLattice(packStream(spatial));
    }
};

} // namespace tpr

#endif // TPR_MATH_HPP
