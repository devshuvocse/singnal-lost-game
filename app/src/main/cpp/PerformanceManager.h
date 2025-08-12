#ifndef SIGNALLOST_PERFORMANCEMANAGER_H
#define SIGNALLOST_PERFORMANCEMANAGER_H

#include "include/Common.h"
#include <fstream>

// Performance metrics structure
struct alignas(16) PerformanceMetrics {
    float cpuUsage;           // CPU usage percentage
    float memoryUsage;        // Memory usage in MB
    float gpuUsage;           // GPU usage percentage (estimated)
    float batteryLevel;       // Battery level percentage
    float temperature;        // Device temperature
    float frameTime;          // Current frame time
    float averageFrameTime;   // Average frame time over 60 frames
    float peakFrameTime;      // Peak frame time
    uint32_t frameCount;      // Total frame count
    uint32_t droppedFrames;   // Number of dropped frames
    float networkLatency;     // Network latency (if applicable)
    float diskUsage;          // Disk usage percentage
    uint64_t timestamp;       // Timestamp of measurement
};

// Performance thresholds
struct PerformanceThresholds {
    float maxFrameTime;           // Maximum acceptable frame time
    float maxCpuUsage;            // Maximum acceptable CPU usage
    float maxMemoryUsage;         // Maximum acceptable memory usage
    float maxTemperature;         // Maximum acceptable temperature
    float minBatteryLevel;        // Minimum acceptable battery level
    uint32_t maxDroppedFrames;    // Maximum acceptable dropped frames
};

// Performance optimization strategies
enum class EOptimizationStrategy : uint8_t {
    None = 0,
    ReduceRenderQuality = 1,
    ReduceParticleCount = 2,
    ReduceAIDetail = 3,
    ReduceAudioQuality = 4,
    ReducePhysicsDetail = 5,
    EnableVSync = 6,
    ReduceDrawDistance = 7,
    DisablePostProcessing = 8,
    Count
};

// Device performance tier
enum class EDeviceTier : uint8_t {
    Low = 0,        // 2GB RAM, older SoC
    Mid = 1,        // 4GB RAM, mid-range SoC
    High = 2,       // 6GB+ RAM, high-end SoC
    Flagship = 3    // 8GB+ RAM, latest SoC
};

// Main performance manager class
class PerformanceManager {
public:
    static PerformanceManager& getInstance();
    
    // Core functions
    FORCEINLINE void update(float deltaTime);
    FORCEINLINE void measureFrameTime(float frameTime);
    FORCEINLINE void recordDroppedFrame();
    
    // Performance monitoring
    FORCEINLINE float getCPUUsage() const { return currentMetrics.cpuUsage; }
    FORCEINLINE float getMemoryUsage() const { return currentMetrics.memoryUsage; }
    FORCEINLINE float getGPUUsage() const { return currentMetrics.gpuUsage; }
    FORCEINLINE float getBatteryLevel() const { return currentMetrics.batteryLevel; }
    FORCEINLINE float getTemperature() const { return currentMetrics.temperature; }
    FORCEINLINE float getAverageFrameTime() const { return currentMetrics.averageFrameTime; }
    FORCEINLINE float getPeakFrameTime() const { return currentMetrics.peakFrameTime; }
    FORCEINLINE uint32_t getFrameCount() const { return currentMetrics.frameCount; }
    FORCEINLINE uint32_t getDroppedFrames() const { return currentMetrics.droppedFrames; }
    
    // Performance analysis
    FORCEINLINE bool isPerformanceAcceptable() const;
    FORCEINLINE bool isThermalThrottling() const;
    FORCEINLINE bool isLowBattery() const;
    FORCEINLINE EOptimizationStrategy getRecommendedOptimization() const;
    
    // Device capabilities
    FORCEINLINE EDeviceTier getDeviceTier() const { return deviceTier; }
    FORCEINLINE void detectDeviceCapabilities();
    FORCEINLINE void setPerformanceThresholds(const PerformanceThresholds& thresholds);
    
    // Optimization
    FORCEINLINE void applyOptimization(EOptimizationStrategy strategy);
    FORCEINLINE void resetOptimizations();
    FORCEINLINE bool isOptimizationActive(EOptimizationStrategy strategy) const;
    
    // Performance history
    FORCEINLINE const std::array<PerformanceMetrics, 300>& getPerformanceHistory() const { return performanceHistory; }
    FORCEINLINE PerformanceMetrics getAverageMetrics() const;
    
    // Debug and logging
    FORCEINLINE void logPerformanceReport();
    FORCEINLINE void exportPerformanceData(const char* filename);
    
private:
    PerformanceManager();
    ~PerformanceManager();
    
    // Performance metrics
    PerformanceMetrics currentMetrics;
    std::array<PerformanceMetrics, 300> performanceHistory; // 5 seconds at 60 FPS
    size_t historyIndex{0};
    
    // Performance thresholds
    PerformanceThresholds thresholds;
    EDeviceTier deviceTier{EDeviceTier::Mid};
    
    // Frame time tracking
    std::array<float, 60> frameTimeHistory;
    size_t frameTimeIndex{0};
    float frameTimeSum{0.0f};
    
    // Optimization tracking
    std::array<bool, static_cast<size_t>(EOptimizationStrategy::Count)> activeOptimizations;
    
    // System information
    struct SystemInfo {
        size_t totalRAM;
        size_t availableRAM;
        int cpuCores;
        float cpuMaxFreq;
        std::string deviceModel;
        std::string androidVersion;
    } systemInfo;
    
    // Performance monitoring
    std::chrono::high_resolution_clock::time_point lastUpdateTime;
    std::chrono::high_resolution_clock::time_point lastCpuCheck;
    uint64_t lastCpuTime{0};
    uint64_t lastCpuIdleTime{0};
    
    // Background monitoring
    std::atomic<bool> monitoringActive{false};
    std::thread monitoringThread;
    
    // Internal functions
    FORCEINLINE void updateSystemMetrics();
    FORCEINLINE void updateCPUMetrics();
    FORCEINLINE void updateMemoryMetrics();
    FORCEINLINE void updateBatteryMetrics();
    FORCEINLINE void updateTemperatureMetrics();
    FORCEINLINE void updateDiskMetrics();
    FORCEINLINE void updateNetworkMetrics();
    
    FORCEINLINE void calculateAverageMetrics();
    FORCEINLINE void detectPerformanceIssues();
    FORCEINLINE void applyAutomaticOptimizations();
    
    // System-specific functions
    FORCEINLINE void readCPUTime(uint64_t& total, uint64_t& idle);
    FORCEINLINE void readMemoryInfo();
    FORCEINLINE void readBatteryInfo();
    FORCEINLINE void readTemperatureInfo();
    FORCEINLINE void readDeviceInfo();
    
    // Background monitoring loop
    void monitoringLoop();
    
    // Performance constants
    static constexpr float UPDATE_INTERVAL = 1.0f; // Update every second
    static constexpr float CPU_CHECK_INTERVAL = 0.5f; // Check CPU every 500ms
    static constexpr float MAX_ACCEPTABLE_FRAME_TIME = 1.0f / 30.0f; // 30 FPS minimum
    static constexpr float TARGET_FRAME_TIME = 1.0f / 60.0f; // 60 FPS target
    static constexpr float THERMAL_THROTTLE_TEMP = 70.0f; // 70°C
    static constexpr float LOW_BATTERY_THRESHOLD = 20.0f; // 20%
    
    // Singleton pattern
    static std::unique_ptr<PerformanceManager> instance;
    static std::mutex instanceMutex;
};

// Performance profiling utilities
namespace PerformanceProfiler {
    class ScopedProfiler {
    public:
        ScopedProfiler(const char* name);
        ~ScopedProfiler();
        
    private:
        const char* profileName;
        std::chrono::high_resolution_clock::time_point startTime;
    };
    
    FORCEINLINE void beginFrame();
    FORCEINLINE void endFrame();
    FORCEINLINE void markEvent(const char* eventName);
    
    // Performance counters
    FORCEINLINE void incrementCounter(const char* counterName, uint32_t value = 1);
    FORCEINLINE uint32_t getCounter(const char* counterName);
    FORCEINLINE void resetCounters();
}

// Performance optimization helpers
namespace PerformanceOptimization {
    FORCEINLINE float calculateOptimalRenderScale(float frameTime, float targetFrameTime);
    FORCEINLINE uint32_t calculateOptimalParticleCount(float frameTime, float targetFrameTime);
    FORCEINLINE bool shouldReduceAIDetail(float cpuUsage, float frameTime);
    FORCEINLINE bool shouldReduceAudioQuality(float cpuUsage, float memoryUsage);
    FORCEINLINE bool shouldEnableVSync(float frameTime, float targetFrameTime);
}

// Performance monitoring macros
#define PROFILE_SCOPE(name) PerformanceProfiler::ScopedProfiler _prof_##name(#name)
#define PROFILE_FUNCTION() PROFILE_SCOPE(__FUNCTION__)
#define PROFILE_FRAME() PerformanceProfiler::beginFrame()
#define PROFILE_EVENT(name) PerformanceProfiler::markEvent(name)
#define PROFILE_COUNTER(name, value) PerformanceProfiler::incrementCounter(name, value)

#endif // SIGNALLOST_PERFORMANCEMANAGER_H
