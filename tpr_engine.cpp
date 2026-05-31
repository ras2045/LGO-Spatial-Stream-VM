#include <iostream>
#include <vector>
#include <cstdint>
#include <iomanip>

struct SpatialPacket {
    uint16_t windowA;
    uint16_t windowB;
    uint16_t windowC;
    uint16_t windowD;
};

class TPRMatrix {
private:
    std::vector<uint32_t> primeTimeline;
    const uint32_t GRID_FACTOR = 18;

    void generatePrimeTimeline() {
        const uint32_t SIEVE_LIMIT = 900000;
        std::vector<bool> isPrime(SIEVE_LIMIT, true);
        isPrime[0] = isPrime[1] = false;

        for (uint32_t p = 2; p * p < SIEVE_LIMIT; p++) {
            if (isPrime[p]) {
                for (uint32_t i = p * p; i < SIEVE_LIMIT; i += p)
                    isPrime[i] = false;
            }
        }

        primeTimeline.push_back(1); 

        for (uint32_t p = 2; p < SIEVE_LIMIT; ++p) {
            if (isPrime[p]) {
                primeTimeline.push_back(p);
            }
        }
    }

public:
    TPRMatrix() {
        generatePrimeTimeline();
    }

    SpatialPacket slicePacket(uint64_t rawData) {
        SpatialPacket packet;
        packet.windowA = static_cast<uint16_t>((rawData >> 48) & 0xFFFF);
        packet.windowB = static_cast<uint16_t>((rawData >> 32) & 0xFFFF);
        packet.windowC = static_cast<uint16_t>((rawData >> 16) & 0xFFFF);
        packet.windowD = static_cast<uint16_t>(rawData & 0xFFFF);
        return packet;
    }

    void processLattice(uint64_t rawData) {
        SpatialPacket packet = slicePacket(rawData);

        uint32_t idxA = packet.windowA;
        uint32_t idxB = packet.windowB;
        uint32_t idxC = packet.windowC;
        uint32_t idxD = packet.windowD;

        uint32_t pA = primeTimeline[idxA];
        uint32_t pB = primeTimeline[idxB];
        uint32_t pC = primeTimeline[idxC];
        uint32_t pD = primeTimeline[idxD];

        uint32_t centerA = idxA * GRID_FACTOR;
        uint32_t centerB = idxB * GRID_FACTOR;
        uint32_t centerC = idxC * GRID_FACTOR;
        uint32_t centerD = idxD * GRID_FACTOR;

        double deltaRight = (static_cast<double>(pB) - idxA) / 2.0;
        double deltaLeft  = (static_cast<double>(pD) - idxC) / 2.0;

        std::cout << "========================================================\n";
        std::cout << " RAW INGESTION BITSTREAM: 0x" << std::hex << std::setw(16) << std::setfill('0') << rawData << std::dec << "\n";
        std::cout << "========================================================\n";
        std::cout << " [RIGHT LOBE CONFIGURATION]\n";
        std::cout << "   Window A -> Index: " << idxA << " | P-Value: " << pA << " | Center X: " << centerA << "\n";
        std::cout << "   Window B -> Index: " << idxB << " | P-Value: " << pB << " | Center X: " << centerB << "\n";
        std::cout << "   Expansion Matrix Delta (Right): " << deltaRight << " (" << deltaRight * GRID_FACTOR << " Metric Units)\n\n";
        
        std::cout << " [LEFT LOBE ANTI-TENSION]\n";
        std::cout << "   Window C -> Index: " << idxC << " | P-Value: " << pC << " | Center X: " << centerC << "\n";
        std::cout << "   Window D -> Index: " << idxD << " | P-Value: " << pD << " | Center X: " << centerD << "\n";
        std::cout << "   Expansion Matrix Delta (Left) : " << deltaLeft << " (" << deltaLeft * GRID_FACTOR << " Metric Units)\n";
        std::cout << "--------------------------------------------------------\n";
        std::cout << " Asymptotic Left Apex Anchor: " << (centerC - (deltaLeft * GRID_FACTOR)) << " (Maintains Negative Trajectory)\n";
        std::cout << "========================================================\n\n";
    }
};

int main() {
    std::cout << "Initializing Topological Prime Resonance Foundation Table...\n";
    TPRMatrix engine;
    std::cout << "Lattice Synchronized. Matrix Ready for Stride Ingestion.\n\n";

    uint64_t samplePacket1 = 0x0001000200030004;
    engine.processLattice(samplePacket1);

    uint64_t samplePacket2 = 0x0005000A0003000C;
    engine.processLattice(samplePacket2);

    return 0;
}
