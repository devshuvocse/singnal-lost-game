#include "PerformanceManager.h"
#include <android/log.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>

// Static members
std::unique_ptr<PerformanceManager> PerformanceManager::instance = nullptr;
std::mutex PerformanceManager::instanceMutex;

PerformanceManager::PerformanceManager() 
    : lastUpdateTime(std::chrono::high_resolution_clock::now())
    , lastCpuCheck(std::chrono::high_resolution_clock::now()) {
    
    // Initialize performance thresholds
    thresholds.maxFrameTime = 1.0f / 30.0f;  // 30 FPS minimum
    thresholds.maxCpuUsage = 80.0f;          // 80% CPU max
    thresholds.maxMemoryUsage = 1500.0f;     // 1.5GB max
    thresholds.maxTemperature = 70.0f;       // 70°C max
    thresholds.minBatteryLevel = 20.0f;      // 20% min
    thresholds.maxDroppedFrames = 10;        // 10 dropped frames max
    
    // Initialize arrays
    frameTimeHistory.fill(0.0f);
    performanceHistory.fill(PerformanceMetrics());
    activeOptimizations.fill(false);
    
    // Detect device capabilities
    detectDeviceCapabilities();
    
    // Start background monitoring
    startBackgroundMonitoring();
    
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "PerformanceManager initialized");
}

PerformanceManager::~PerformanceManager() {
    stopBackgroundMonitoring();
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "PerformanceManager destroyed");
}

PerformanceManager& PerformanceManager::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (!instance) {
        instance = std::make_unique<PerformanceManager>();
    }
    return *instance;
}

FORCEINLINE void PerformanceManager::update(float deltaTime) {
    auto currentTime = std::chrono::high_resolution_clock::now();
    float timeSinceLastUpdate = std::chrono::duration<float>(currentTime - lastUpdateTime).count();
    
    // Update metrics periodically
    if (timeSinceLastUpdate >= UPDATE_INTERVAL) {
        updateSystemMetrics();
        calculateAverageMetrics();
        detectPerformanceIssues();
        applyAutomaticOptimizations();
        
        // Store in history
        performanceHistory[historyIndex] = currentMetrics;
        historyIndex = (historyIndex + 1) % performanceHistory.size();
        
        lastUpdateTime = currentTime;
    }
}

FORCEINLINE void PerformanceManager::measureFrameTime(float frameTime) {
    // Update frame time history
    frameTimeSum -= frameTimeHistory[frameTimeIndex];
    frameTimeHistory[frameTimeIndex] = frameTime;
    frameTimeSum += frameTime;
    frameTimeIndex = (frameTimeIndex + 1) % frameTimeHistory.size();
    
    // Update current metrics
    currentMetrics.frameTime = frameTime;
    currentMetrics.averageFrameTime = frameTimeSum / frameTimeHistory.size();
    currentMetrics.frameCount++;
    
    // Track peak frame time
    if (frameTime > currentMetrics.peakFrameTime) {
        currentMetrics.peakFrameTime = frameTime;
    }
    
    // Check for dropped frames
    if (frameTime > MAX_ACCEPTABLE_FRAME_TIME) {
        recordDroppedFrame();
    }
}

FORCEINLINE void PerformanceManager::recordDroppedFrame() {
    currentMetrics.droppedFrames++;
}

FORCEINLINE bool PerformanceManager::isPerformanceAcceptable() const {
    return currentMetrics.averageFrameTime <= thresholds.maxFrameTime &&
           currentMetrics.cpuUsage <= thresholds.maxCpuUsage &&
           currentMetrics.memoryUsage <= thresholds.maxMemoryUsage &&
           currentMetrics.droppedFrames <= thresholds.maxDroppedFrames;
}

FORCEINLINE bool PerformanceManager::isThermalThrottling() const {
    return currentMetrics.temperature >= thresholds.maxTemperature;
}

FORCEINLINE bool PerformanceManager::isLowBattery() const {
    return currentMetrics.batteryLevel <= thresholds.minBatteryLevel;
}

FORCEINLINE EOptimizationStrategy PerformanceManager::getRecommendedOptimization() const {
    if (currentMetrics.averageFrameTime > thresholds.maxFrameTime) {
        if (currentMetrics.cpuUsage > thresholds.maxCpuUsage) {
            return EOptimizationStrategy::ReduceAIDetail;
        } else if (currentMetrics.memoryUsage > thresholds.maxMemoryUsage) {
            return EOptimizationStrategy::ReduceParticleCount;
        } else {
            return EOptimizationStrategy::ReduceRenderQuality;
        }
    }
    
    if (isThermalThrottling()) {
        return EOptimizationStrategy::ReduceRenderQuality;
    }
    
    if (isLowBattery()) {
        return EOptimizationStrategy::EnableVSync;
    }
    
    return EOptimizationStrategy::None;
}

FORCEINLINE void PerformanceManager::detectDeviceCapabilities() {
    // Read system information
    readDeviceInfo();
    readMemoryInfo();
    
    // Determine device tier based on RAM
    if (systemInfo.totalRAM < 2048) {
        deviceTier = EDeviceTier::Low;
    } else if (systemInfo.totalRAM < 4096) {
        deviceTier = EDeviceTier::Mid;
    } else if (systemInfo.totalRAM < 8192) {
        deviceTier = EDeviceTier::High;
    } else {
        deviceTier = EDeviceTier::Flagship;
    }
    
    // Adjust thresholds based on device tier
    switch (deviceTier) {
        case EDeviceTier::Low:
            thresholds.maxFrameTime = 1.0f / 30.0f;
            thresholds.maxCpuUsage = 70.0f;
            thresholds.maxMemoryUsage = 800.0f;
            break;
        case EDeviceTier::Mid:
            thresholds.maxFrameTime = 1.0f / 60.0f;
            thresholds.maxCpuUsage = 80.0f;
            thresholds.maxMemoryUsage = 1500.0f;
            break;
        case EDeviceTier::High:
            thresholds.maxFrameTime = 1.0f / 90.0f;
            thresholds.maxCpuUsage = 85.0f;
            thresholds.maxMemoryUsage = 2500.0f;
            break;
        case EDeviceTier::Flagship:
            thresholds.maxFrameTime = 1.0f / 120.0f;
            thresholds.maxCpuUsage = 90.0f;
            thresholds.maxMemoryUsage = 3500.0f;
            break;
    }
    
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", 
                       "Device tier: %d, RAM: %zu MB, Model: %s", 
                       static_cast<int>(deviceTier), systemInfo.totalRAM, systemInfo.deviceModel.c_str());
}

FORCEINLINE void PerformanceManager::setPerformanceThresholds(const PerformanceThresholds& newThresholds) {
    thresholds = newThresholds;
}

FORCEINLINE void PerformanceManager::applyOptimization(EOptimizationStrategy strategy) {
    if (strategy >= EOptimizationStrategy::Count) return;
    
    activeOptimizations[static_cast<size_t>(strategy)] = true;
    
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", 
                       "Applied optimization: %d", static_cast<int>(strategy));
}

FORCEINLINE void PerformanceManager::resetOptimizations() {
    activeOptimizations.fill(false);
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "Reset all optimizations");
}

FORCEINLINE bool PerformanceManager::isOptimizationActive(EOptimizationStrategy strategy) const {
    if (strategy >= EOptimizationStrategy::Count) return false;
    return activeOptimizations[static_cast<size_t>(strategy)];
}

FORCEINLINE PerformanceMetrics PerformanceManager::getAverageMetrics() const {
    PerformanceMetrics average;
    
    for (const auto& metric : performanceHistory) {
        average.cpuUsage += metric.cpuUsage;
        average.memoryUsage += metric.memoryUsage;
        average.gpuUsage += metric.gpuUsage;
        average.batteryLevel += metric.batteryLevel;
        average.temperature += metric.temperature;
        average.frameTime += metric.frameTime;
        average.averageFrameTime += metric.averageFrameTime;
        average.peakFrameTime = std::max(average.peakFrameTime, metric.peakFrameTime);
        average.frameCount += metric.frameCount;
        average.droppedFrames += metric.droppedFrames;
        average.networkLatency += metric.networkLatency;
        average.diskUsage += metric.diskUsage;
    }
    
    size_t count = performanceHistory.size();
    average.cpuUsage /= count;
    average.memoryUsage /= count;
    average.gpuUsage /= count;
    average.batteryLevel /= count;
    average.temperature /= count;
    average.frameTime /= count;
    average.averageFrameTime /= count;
    average.networkLatency /= count;
    average.diskUsage /= count;
    
    return average;
}

FORCEINLINE void PerformanceManager::logPerformanceReport() {
    auto avg = getAverageMetrics();
    
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", 
                       "Performance Report:\n"
                       "  CPU Usage: %.1f%%\n"
                       "  Memory Usage: %.1f MB\n"
                       "  Frame Time: %.2f ms\n"
                       "  FPS: %.1f\n"
                       "  Dropped Frames: %d\n"
                       "  Battery: %.1f%%\n"
                       "  Temperature: %.1f°C",
                       avg.cpuUsage, avg.memoryUsage, 
                       avg.averageFrameTime * 1000.0f, 1.0f / avg.averageFrameTime,
                       avg.droppedFrames, avg.batteryLevel, avg.temperature);
}

FORCEINLINE void PerformanceManager::exportPerformanceData(const char* filename) {
    std::ofstream file(filename);
    if (!file.is_open()) return;
    
    file << "Timestamp,CPU,Memory,FrameTime,FPS,DroppedFrames,Battery,Temperature\n";
    
    for (const auto& metric : performanceHistory) {
        file << metric.timestamp << ","
             << metric.cpuUsage << ","
             << metric.memoryUsage << ","
             << metric.averageFrameTime << ","
             << (1.0f / metric.averageFrameTime) << ","
             << metric.droppedFrames << ","
             << metric.batteryLevel << ","
             << metric.temperature << "\n";
    }
}

FORCEINLINE void PerformanceManager::updateSystemMetrics() {
    updateCPUMetrics();
    updateMemoryMetrics();
    updateBatteryMetrics();
    updateTemperatureMetrics();
    updateDiskMetrics();
    
    currentMetrics.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

FORCEINLINE void PerformanceManager::updateCPUMetrics() {
    auto currentTime = std::chrono::high_resolution_clock::now();
    float timeSinceLastCheck = std::chrono::duration<float>(currentTime - lastCpuCheck).count();
    
    if (timeSinceLastCheck >= CPU_CHECK_INTERVAL) {
        uint64_t total, idle;
        readCPUTime(total, idle);
        
        if (lastCpuTime > 0) {
            uint64_t totalDiff = total - lastCpuTime;
            uint64_t idleDiff = idle - lastCpuIdleTime;
            
            if (totalDiff > 0) {
                currentMetrics.cpuUsage = 100.0f * (1.0f - static_cast<float>(idleDiff) / totalDiff);
            }
        }
        
        lastCpuTime = total;
        lastCpuIdleTime = idle;
        lastCpuCheck = currentTime;
    }
}

FORCEINLINE void PerformanceManager::updateMemoryMetrics() {
    readMemoryInfo();
    currentMetrics.memoryUsage = static_cast<float>(systemInfo.totalRAM - systemInfo.availableRAM) / (1024.0f * 1024.0f);
}

FORCEINLINE void PerformanceManager::updateBatteryMetrics() {
    readBatteryInfo();
}

FORCEINLINE void PerformanceManager::updateTemperatureMetrics() {
    readTemperatureInfo();
}

FORCEINLINE void PerformanceManager::updateDiskMetrics() {
    struct statvfs stat;
    if (statvfs("/data", &stat) == 0) {
        uint64_t total = stat.f_blocks * stat.f_frsize;
        uint64_t available = stat.f_bavail * stat.f_frsize;
        currentMetrics.diskUsage = 100.0f * (1.0f - static_cast<float>(available) / total);
    }
}

FORCEINLINE void PerformanceManager::updateNetworkMetrics() {
    // Network latency measurement would go here
    currentMetrics.networkLatency = 0.0f;
}

FORCEINLINE void PerformanceManager::calculateAverageMetrics() {
    // Already calculated in measureFrameTime
}

FORCEINLINE void PerformanceManager::detectPerformanceIssues() {
    // Performance issues are detected in getRecommendedOptimization
}

FORCEINLINE void PerformanceManager::applyAutomaticOptimizations() {
    auto recommendation = getRecommendedOptimization();
    if (recommendation != EOptimizationStrategy::None && !isOptimizationActive(recommendation)) {
        applyOptimization(recommendation);
    }
}

FORCEINLINE void PerformanceManager::readCPUTime(uint64_t& total, uint64_t& idle) {
    std::ifstream file("/proc/stat");
    if (file.is_open()) {
        std::string line;
        if (std::getline(file, line)) {
            // Parse first line (total CPU stats)
            std::istringstream iss(line);
            std::string cpu;
            uint64_t user, nice, system, idle_time, iowait, irq, softirq, steal;
            
            iss >> cpu >> user >> nice >> system >> idle_time >> iowait >> irq >> softirq >> steal;
            
            total = user + nice + system + idle_time + iowait + irq + softirq + steal;
            idle = idle_time + iowait;
        }
    }
}

FORCEINLINE void PerformanceManager::readMemoryInfo() {
    struct sysinfo info;
    if (sysinfo(&info) == 0) {
        systemInfo.totalRAM = info.totalram * info.mem_unit;
        systemInfo.availableRAM = info.freeram * info.mem_unit;
    }
}

FORCEINLINE void PerformanceManager::readBatteryInfo() {
    // Read battery level from Android system
    // This is a simplified version - in practice you'd use Android APIs
    currentMetrics.batteryLevel = 100.0f; // Placeholder
}

FORCEINLINE void PerformanceManager::readTemperatureInfo() {
    // Read temperature from system files
    // This is a simplified version - in practice you'd use Android APIs
    currentMetrics.temperature = 25.0f; // Placeholder
}

FORCEINLINE void PerformanceManager::readDeviceInfo() {
    // Read device model and Android version
    systemInfo.deviceModel = "Android Device";
    systemInfo.androidVersion = "API Level 24+";
    systemInfo.cpuCores = 4; // Placeholder
    systemInfo.cpuMaxFreq = 2000000000.0f; // 2GHz placeholder
}

void PerformanceManager::startBackgroundMonitoring() {
    monitoringActive.store(true, std::memory_order_release);
    monitoringThread = std::thread(&PerformanceManager::monitoringLoop, this);
}

void PerformanceManager::stopBackgroundMonitoring() {
    monitoringActive.store(false, std::memory_order_release);
    if (monitoringThread.joinable()) {
        monitoringThread.join();
    }
}

void PerformanceManager::monitoringLoop() {
    while (monitoringActive.load(std::memory_order_acquire)) {
        // Background monitoring tasks
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
}
