#ifndef SIGNALLOST_SIGNALRADAR_H
#define SIGNALLOST_SIGNALRADAR_H

#include "include/Common.h"
#include <unordered_map>

// Forward declarations
class PlayerCharacter;

// Cache-friendly signal data structure
struct alignas(16) FSignalData {
    float position[3];    // x, y, z
    float strength;       // Signal strength (0.0 - 1.0)
    uint8_t nodeType;     // Type of signal source
    uint8_t priority;     // Priority for processing
    uint16_t id;          // Unique identifier
    uint32_t timestamp;   // Last update timestamp
    
    FSignalData() : position{0, 0, 0}, strength(0), nodeType(0), priority(0), id(0), timestamp(0) {}
    
    // SIMD-optimized distance calculation
    FORCEINLINE float distanceTo(const float* otherPos) const {
        float32x4_t pos1 = vld1q_f32(position);
        float32x4_t pos2 = vld1q_f32(otherPos);
        float32x4_t diff = vsubq_f32(pos1, pos2);
        float32x4_t squared = vmulq_f32(diff, diff);
        return sqrtf(vaddvq_f32(squared));
    }
    
    // Fast signal strength calculation
    FORCEINLINE float calculateStrengthAt(const float* observerPos) const {
        float distance = distanceTo(observerPos);
        float attenuation = 1.0f / (1.0f + distance * distance * 0.1f);
        return strength * attenuation;
    }
} __attribute__((packed)); // 20 bytes per entry

// Spatial hash for O(1) proximity queries
class SpatialHash {
private:
    static constexpr size_t HASH_SIZE = 1024;
    static constexpr float CELL_SIZE = 10.0f; // 10 meter cells
    
    struct HashEntry {
        uint32_t signalId;
        uint32_t next;
        
        HashEntry() : signalId(0), next(0) {}
    };
    
    std::array<HashEntry, HASH_SIZE> hashTable;
    std::vector<uint32_t> freeList;
    
public:
    SpatialHash() {
        // Initialize free list
        for (size_t i = 1; i < HASH_SIZE; ++i) {
            freeList.push_back(i);
        }
    }
    
    FORCEINLINE uint32_t hashPosition(const float* position) const {
        int x = static_cast<int>(position[0] / CELL_SIZE);
        int y = static_cast<int>(position[1] / CELL_SIZE);
        int z = static_cast<int>(position[2] / CELL_SIZE);
        
        // Simple hash function
        return (x * 73856093 + y * 19349663 + z * 83492791) % HASH_SIZE;
    }
    
    FORCEINLINE void insert(uint32_t signalId, const float* position);
    FORCEINLINE void remove(uint32_t signalId, const float* position);
    FORCEINLINE std::vector<uint32_t> query(const float* position, float radius) const;
    FORCEINLINE void clear();
};

// Signal types enumeration
enum class ESignalType : uint8_t {
    NetworkNode = 0,
    Drone = 1,
    SecurityCamera = 2,
    HackingTerminal = 3,
    PowerSource = 4,
    DataServer = 5,
    EmergencyBeacon = 6,
    JammingDevice = 7,
    Count
};

// Signal priority levels
enum class ESignalPriority : uint8_t {
    Low = 0,
    Medium = 1,
    High = 2,
    Critical = 3
};

// Radar visualization modes
enum class ERadarMode : uint8_t {
    Normal = 0,
    Stealth = 1,
    Enhanced = 2,
    Thermal = 3
};

// Main radar system class
class SignalRadar {
public:
    SignalRadar();
    ~SignalRadar();
    
    // Core update functions
    FORCEINLINE void update(float deltaTime);
    FORCEINLINE void render();
    
    // Signal management
    FORCEINLINE void addSignal(const FVector4& position, float strength, ESignalType type, ESignalPriority priority = ESignalPriority::Medium);
    FORCEINLINE void removeSignal(uint32_t signalId);
    FORCEINLINE void updateSignal(uint32_t signalId, const FVector4& position, float strength);
    
    // Signal detection
    FORCEINLINE std::vector<FSignalData> getNearbySignals(const FVector4& position, float radius) const;
    FORCEINLINE std::vector<FSignalData> getDroneSignals(const FVector4& position, float radius) const;
    FORCEINLINE float getSignalStrengthAt(const FVector4& position) const;
    
    // Radar configuration
    FORCEINLINE void setRadarMode(ERadarMode mode);
    FORCEINLINE void setDetectionRange(float range);
    FORCEINLINE void setSensitivity(float sensitivity);
    FORCEINLINE void setJammingLevel(float jamming);
    
    // Performance monitoring
    FORCEINLINE float getUpdateTime() const { return lastUpdateTime; }
    FORCEINLINE uint32_t getActiveSignals() const { return activeSignals.load(std::memory_order_acquire); }
    FORCEINLINE uint32_t getProcessedSignals() const { return processedSignals.load(std::memory_order_acquire); }
    
    // Multi-threading support
    FORCEINLINE void startBackgroundUpdate();
    FORCEINLINE void stopBackgroundUpdate();
    
private:
    // Signal storage
    static constexpr size_t MAX_SIGNALS = 256;
    std::array<FSignalData, MAX_SIGNALS> signals;
    std::array<bool, MAX_SIGNALS> signalActive;
    
    // Spatial partitioning
    SpatialHash spatialHash;
    
    // Radar configuration
    ERadarMode radarMode{ERadarMode::Normal};
    float detectionRange{50.0f};
    float sensitivity{1.0f};
    float jammingLevel{0.0f};
    float noiseLevel{0.1f};
    
    // Performance tracking
    std::atomic<uint32_t> activeSignals{0};
    std::atomic<uint32_t> processedSignals{0};
    float lastUpdateTime{0.0f};
    std::array<float, 60> updateTimeHistory;
    size_t updateTimeIndex{0};
    
    // Multi-threading
    std::atomic<bool> backgroundUpdateRunning{false};
    std::thread backgroundThread;
    std::mutex signalMutex;
    
    // Signal processing
    std::vector<FSignalData> nearbySignals;
    std::vector<FSignalData> droneSignals;
    std::vector<FSignalData> prioritySignals;
    
    // Visualization data
    struct RadarVisualization {
        std::vector<float> signalPositions;
        std::vector<float> signalStrengths;
        std::vector<uint8_t> signalColors;
        float radarRadius;
        float radarCenter[2];
    } visualization;
    
    // Internal functions
    FORCEINLINE void updateSignalsMT(float deltaTime);
    FORCEINLINE void processSignal(FSignalData& signal, const FVector4& observerPos);
    FORCEINLINE void updateSpatialHash();
    FORCEINLINE void updateVisualization();
    FORCEINLINE float calculateNoise(float time) const;
    FORCEINLINE bool isSignalVisible(const FSignalData& signal, const FVector4& observerPos) const;
    FORCEINLINE void applyJamming(FSignalData& signal) const;
    FORCEINLINE void sortSignalsByPriority();
    
    // SIMD-optimized functions
    FORCEINLINE void processSignalsSIMD(const FVector4& observerPos);
    FORCEINLINE float calculateSignalStrengthSIMD(const FSignalData& signal, const FVector4& observerPos) const;
    FORCEINLINE void updateSignalPositionsSIMD(float deltaTime);
    
    // Background processing
    void backgroundUpdateLoop();
    FORCEINLINE void updateSignalLifecycle();
    FORCEINLINE void cleanupInactiveSignals();
    
    // Signal generation
    FORCEINLINE void generateAmbientSignals();
    FORCEINLINE void generateDroneSignals();
    FORCEINLINE void generateNetworkSignals();
    
    // Performance optimization
    static constexpr float UPDATE_INTERVAL = 1.0f / 60.0f; // 60Hz updates
    static constexpr size_t MAX_NEARBY_SIGNALS = 64;
    static constexpr size_t MAX_DRONE_SIGNALS = 16;
    static constexpr float SIGNAL_DECAY_RATE = 0.1f;
    static constexpr float NOISE_FREQUENCY = 2.0f;
    
    // Signal ID management
    uint32_t nextSignalId{1};
    std::vector<uint32_t> freeSignalIds;
    
    // Cached calculations
    FVector4 lastObserverPosition;
    float lastObserverTime{0.0f};
    bool needsSpatialUpdate{true};
    
    // Debug information
    struct DebugInfo {
        uint32_t signalsAdded{0};
        uint32_t signalsRemoved{0};
        uint32_t spatialQueries{0};
        float averageQueryTime{0.0f};
        float peakUpdateTime{0.0f};
    } debugInfo;
};

// Signal processing utilities
namespace SignalUtils {
    FORCEINLINE float calculateAttenuation(float distance, float frequency);
    FORCEINLINE float calculateInterference(const FSignalData& signal1, const FSignalData& signal2);
    FORCEINLINE bool isInLineOfSight(const float* pos1, const float* pos2);
    FORCEINLINE float calculateDopplerShift(const FVector4& source, const FVector4& observer, const FVector4& velocity);
    
    // SIMD-optimized distance calculation
    FORCEINLINE float distanceSIMD(const float* pos1, const float* pos2) {
        float32x4_t p1 = vld1q_f32(pos1);
        float32x4_t p2 = vld1q_f32(pos2);
        float32x4_t diff = vsubq_f32(p1, p2);
        float32x4_t squared = vmulq_f32(diff, diff);
        return sqrtf(vaddvq_f32(squared));
    }
    
    // Fast signal strength calculation
    FORCEINLINE float signalStrengthSIMD(const FSignalData& signal, const float* observerPos) {
        float distance = signal.distanceTo(observerPos);
        float attenuation = 1.0f / (1.0f + distance * distance * 0.1f);
        return signal.strength * attenuation;
    }
}

// Radar visualization helpers
namespace RadarVisualization {
    FORCEINLINE void drawRadarCircle(float centerX, float centerY, float radius);
    FORCEINLINE void drawSignalBlip(float x, float y, float strength, uint8_t color);
    FORCEINLINE void drawRangeRings(float centerX, float centerY, float maxRange);
    FORCEINLINE void drawDirectionIndicator(float centerX, float centerY, float angle);
    
    // Color utilities
    FORCEINLINE uint32_t getSignalColor(ESignalType type, float strength);
    FORCEINLINE uint32_t getPriorityColor(ESignalPriority priority);
    FORCEINLINE uint32_t blendColors(uint32_t color1, uint32_t color2, float blend);
}

#endif // SIGNALLOST_SIGNALRADAR_H
