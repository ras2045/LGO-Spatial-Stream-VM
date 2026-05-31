#ifndef TPR_COMPATIBILITY_HPP
#define TPR_COMPATIBILITY_HPP

#include "tpr_core.hpp"

namespace tpr {

class CompatibilityLayer {
private:
    static uint64_t packStream(const SpatialPacket& windows) {
        return (static_cast<uint64_t>(windows.windowA) << 48) |
               (static_cast<uint64_t>(windows.windowB) << 32) |
               (static_cast<uint64_t>(windows.windowC) << 16) |
               (static_cast<uint64_t>(windows.windowD));
    }

public:
    // --- BITWISE DEPENDENCIES (Spatial Boundary Logic) ---

    // GATE: AND (Minimum Boundary Intersection)
    static LatticeState gateAND(const CoreEngine& core, const LatticeState& s1, const LatticeState& s2) {
        SpatialPacket spatial;
        spatial.windowA = s1.windows.windowA & s2.windows.windowA;
        spatial.windowB = s1.windows.windowB & s2.windows.windowB;
        spatial.windowC = s1.windows.windowC & s2.windows.windowC;
        spatial.windowD = s1.windows.windowD & s2.windows.windowD;
        return core.resolveLattice(packStream(spatial));
    }

    // GATE: OR (Maximum Boundary Coalescence)
    static LatticeState gateOR(const CoreEngine& core, const LatticeState& s1, const LatticeState& s2) {
        SpatialPacket spatial;
        spatial.windowA = s1.windows.windowA | s2.windows.windowA;
        spatial.windowB = s1.windows.windowB | s2.windows.windowB;
        spatial.windowC = s1.windows.windowC | s2.windows.windowC;
        spatial.windowD = s1.windows.windowD | s2.windows.windowD;
        return core.resolveLattice(packStream(spatial));
    }

    // GATE: XOR (Asymmetric Phase Difference)
    static LatticeState gateXOR(const CoreEngine& core, const LatticeState& s1, const LatticeState& s2) {
        SpatialPacket spatial;
        spatial.windowA = s1.windows.windowA ^ s2.windows.windowA;
        spatial.windowB = s1.windows.windowB ^ s2.windows.windowB;
        spatial.windowC = s1.windows.windowC ^ s2.windows.windowC;
        spatial.windowD = s1.windows.windowD ^ s2.windows.windowD;
        return core.resolveLattice(packStream(spatial));
    }

    // GATE: NOT (Spatial Reflection)
    static LatticeState gateNOT(const CoreEngine& core, const LatticeState& baseState) {
        SpatialPacket spatial;
        spatial.windowA = ~baseState.windows.windowA;
        spatial.windowB = ~baseState.windows.windowB;
        spatial.windowC = ~baseState.windows.windowC;
        spatial.windowD = ~baseState.windows.windowD;
        return core.resolveLattice(packStream(spatial));
    }

    // --- RELATIONAL DEPENDENCIES (Anchor Coordinate Evaluations) ---

    // COMPARE: EQUAL (Identical Structural Footprint)
    static bool compareEqual(const LatticeState& s1, const LatticeState& s2) {
        // Legitimate identity check bypasses individual window scans by validating the Left Anchor and bitstream instantly
        return (s1.leftApexAnchor == s2.leftApexAnchor) && (s1.rawBitstream == s2.rawBitstream);
    }

    // COMPARE: LESS THAN (Left Anchor Magnitude Threshold)
    static bool compareLessThan(const LatticeState& s1, const LatticeState& s2) {
        return s1.rawBitstream < s2.rawBitstream;
    }

    // COMPARE: GREATER THAN (Left Anchor Magnitude Threshold)
    static bool compareGreaterThan(const LatticeState& s1, const LatticeState& s2) {
        return s1.rawBitstream > s2.rawBitstream;
    }
};

} // namespace tpr

#endif // TPR_COMPATIBILITY_HPP
