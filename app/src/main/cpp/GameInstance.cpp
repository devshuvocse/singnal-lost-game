#include "GameInstance.h"
#include "PlayerCharacter.h"
#include "SignalRadar.h"
#include "DroneAI.h"
#include "WirePuzzle.h"
#include "FrequencyTuner.h"
#include "PerformanceManager.h"
#include "MemoryManager.h"
#include "ThreadManager.h"
#include "Profiler.h"
#include "LevelStreaming.h"
#include "Physics2D.h"
#include "AudioManager.h"
#include "PowerManager.h"
#include <android/log.h>
#include <sys/sysinfo.h>
#include <fstream>

// Static members
std::unique_ptr<GameInstance> GameInstance::instance = nullptr;
std::mutex GameInstance::instanceMutex;

// Performance constants
constexpr float TARGET_FRAME_TIME = 1.0f / 60.0f;  // 60 FPS target
constexpr float MAX_FRAME_TIME = 1.0f / 30.0f;     // 30 FPS minimum
constexpr size_t MEMORY_POOL_SIZE = 64 * 1024 * 1024;  // 64MB

GameInstance::GameInstance() 
    : spatialIndex(0, 0, 10000, 10000, 20, 8)  // 10km x 10km world
    , frameStart(std::chrono::high_resolution_clock::now()) {
    
    // Initialize performance tracking
    frameTimeHistory.fill(0.0f);
    
    // Initialize game systems
    performanceManager = std::make_unique<PerformanceManager>();
    memoryManager = std::make_unique<MemoryManager>();
    threadManager = std::make_unique<ThreadManager>();
    profiler = std::make_unique<Profiler>();
    
    // Initialize core game systems
    player = std::make_unique<PlayerCharacter>();
    radar = std::make_unique<SignalRadar>();
    droneAI = std::make_unique<DroneAI>();
    wirePuzzle = std::make_unique<WirePuzzle>();
    frequencyTuner = std::make_unique<FrequencyTuner>();
    levelStreaming = std::make_unique<LevelStreaming>();
    physics = std::make_unique<Physics2D>();
    audioManager = std::make_unique<AudioManager>();
    powerManager = std::make_unique<PowerManager>();
    
    // Detect device capabilities
    detectDeviceCapabilities();
    
    // Start worker threads
    startWorkerThreads();
    
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "GameInstance initialized successfully");
}

GameInstance::~GameInstance() {
    stopWorkerThreads();
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "GameInstance destroyed");
}

GameInstance& GameInstance::getInstance() {
    std::lock_guard<std::mutex> lock(instanceMutex);
    if (!instance) {
        instance = std::make_unique<GameInstance>();
    }
    return *instance;
}

FORCEINLINE void GameInstance::update(float deltaTime) {
    PROFILE_FUNCTION();
    
    // Update frame timing
    auto currentTime = std::chrono::high_resolution_clock::now();
    float actualDeltaTime = std::chrono::duration<float>(currentTime - frameStart).count();
    frameStart = currentTime;
    
    // Clamp delta time to prevent spiral of death
    actualDeltaTime = std::min(actualDeltaTime, MAX_FRAME_TIME);
    
    // Update frame time history
    frameTimeHistory[frameTimeIndex] = actualDeltaTime;
    frameTimeIndex = (frameTimeIndex + 1) % frameTimeHistory.size();
    
    // Update frame counter
    frameCount.fetch_add(1, std::memory_order_relaxed);
    
    // Update current game state
    currentState.deltaTime = actualDeltaTime;
    currentState.frameCount = frameCount.load(std::memory_order_relaxed);
    
    // Get player state
    if (player) {
        auto pos = player->getPosition();
        auto vel = player->getVelocity();
        currentState.playerPosition[0] = pos.x;
        currentState.playerPosition[1] = pos.y;
        currentState.playerPosition[2] = pos.z;
        currentState.playerVelocity[0] = vel.x;
        currentState.playerVelocity[1] = vel.y;
        currentState.playerVelocity[2] = vel.z;
    }
    
    // Update performance metrics
    currentState.cpuUsage = performanceManager->getCPUUsage();
    currentState.memoryUsage = memoryManager->getMemoryUsageMB();
    currentState.batteryLevel = powerManager->getBatteryLevel();
    currentState.temperature = powerManager->getTemperature();
    
    // Push state to circular buffer
    gameStateBuffer.push(currentState);
    
    // Adjust quality settings based on performance
    adjustQualitySettings(actualDeltaTime);
}

FORCEINLINE void GameInstance::render() {
    PROFILE_FUNCTION();
    
    // Render game systems
    if (player) player->render();
    if (radar) radar->render();
    if (wirePuzzle) wirePuzzle->render();
    if (frequencyTuner) frequencyTuner->render();
}

FORCEINLINE void GameInstance::handleInput() {
    PROFILE_FUNCTION();
    
    // Handle input for all game systems
    if (player) player->handleInput();
    if (wirePuzzle) wirePuzzle->handleInput();
    if (frequencyTuner) frequencyTuner->handleInput();
}

FORCEINLINE void GameInstance::updateGameLogic(float deltaTime) {
    PROFILE_FUNCTION();
    
    // Update core game systems
    if (player) player->update(deltaTime);
    if (radar) radar->update(deltaTime);
    if (wirePuzzle) wirePuzzle->update(deltaTime);
    if (frequencyTuner) frequencyTuner->update(deltaTime);
    if (levelStreaming) levelStreaming->update(deltaTime);
}

FORCEINLINE void GameInstance::updateAI(float deltaTime) {
    PROFILE_FUNCTION();
    
    if (droneAI) droneAI->update(deltaTime);
}

FORCEINLINE void GameInstance::updatePhysics(float deltaTime) {
    PROFILE_FUNCTION();
    
    if (physics) physics->update(deltaTime);
}

FORCEINLINE void GameInstance::updateAudio(float deltaTime) {
    PROFILE_FUNCTION();
    
    if (audioManager) audioManager->update(deltaTime);
}

FORCEINLINE void* GameInstance::allocateGameObject(size_t size) {
    return memoryManager->allocate(size);
}

FORCEINLINE void GameInstance::deallocateGameObject(void* ptr) {
    memoryManager->deallocate(ptr);
}

FORCEINLINE void GameInstance::startWorkerThreads() {
    running.store(true, std::memory_order_release);
    
    // Game logic thread (120Hz)
    gameLogicThread = std::thread([this]() {
        while (running.load(std::memory_order_acquire)) {
            auto start = std::chrono::high_resolution_clock::now();
            
            updateGameLogic(1.0f / 120.0f);
            
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<float>(end - start);
            auto sleepTime = std::chrono::duration<float>(1.0f / 120.0f) - duration;
            
            if (sleepTime.count() > 0) {
                std::this_thread::sleep_for(sleepTime);
            }
        }
    });
    
    // AI thread (60Hz)
    aiThread = std::thread([this]() {
        while (running.load(std::memory_order_acquire)) {
            auto start = std::chrono::high_resolution_clock::now();
            
            updateAI(1.0f / 60.0f);
            
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<float>(end - start);
            auto sleepTime = std::chrono::duration<float>(1.0f / 60.0f) - duration;
            
            if (sleepTime.count() > 0) {
                std::this_thread::sleep_for(sleepTime);
            }
        }
    });
    
    // Audio thread (48kHz)
    audioThread = std::thread([this]() {
        while (running.load(std::memory_order_acquire)) {
            auto start = std::chrono::high_resolution_clock::now();
            
            updateAudio(1.0f / 48000.0f);
            
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration<float>(end - start);
            auto sleepTime = std::chrono::duration<float>(1.0f / 48000.0f) - duration;
            
            if (sleepTime.count() > 0) {
                std::this_thread::sleep_for(sleepTime);
            }
        }
    });
    
    // Networking thread (10Hz)
    networkingThread = std::thread([this]() {
        while (running.load(std::memory_order_acquire)) {
            // Handle analytics, achievements, etc.
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });
    
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "Worker threads started");
}

FORCEINLINE void GameInstance::stopWorkerThreads() {
    running.store(false, std::memory_order_release);
    
    if (gameLogicThread.joinable()) gameLogicThread.join();
    if (aiThread.joinable()) aiThread.join();
    if (audioThread.joinable()) audioThread.join();
    if (networkingThread.joinable()) networkingThread.join();
    
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "Worker threads stopped");
}

FORCEINLINE float GameInstance::getAverageFrameTime() const {
    float sum = 0.0f;
    for (float time : frameTimeHistory) {
        sum += time;
    }
    return sum / frameTimeHistory.size();
}

FORCEINLINE float GameInstance::getMemoryUsageMB() const {
    return memoryManager->getMemoryUsageMB();
}

FORCEINLINE bool GameInstance::isPerformanceAcceptable() const {
    float avgFrameTime = getAverageFrameTime();
    return avgFrameTime <= TARGET_FRAME_TIME * 1.5f; // Allow 50% margin
}

FORCEINLINE void GameInstance::detectDeviceCapabilities() {
    // Read device information
    struct sysinfo info;
    if (sysinfo(&info) == 0) {
        size_t totalRAM = info.totalram * info.mem_unit / (1024 * 1024); // Convert to MB
        
        if (totalRAM < 2048) {
            deviceTier = DeviceTier::Low;
            qualitySettings.targetFrameRate = 30;
            qualitySettings.renderScale = 0.5f;
            qualitySettings.particleCount = 100;
            qualitySettings.enableAdvancedAI = false;
            qualitySettings.enableRealTimeLighting = false;
        } else if (totalRAM < 4096) {
            deviceTier = DeviceTier::Mid;
            qualitySettings.targetFrameRate = 60;
            qualitySettings.renderScale = 0.75f;
            qualitySettings.particleCount = 500;
            qualitySettings.enableAdvancedAI = true;
            qualitySettings.enableRealTimeLighting = false;
        } else if (totalRAM < 8192) {
            deviceTier = DeviceTier::High;
            qualitySettings.targetFrameRate = 90;
            qualitySettings.renderScale = 1.0f;
            qualitySettings.particleCount = 1000;
            qualitySettings.enableAdvancedAI = true;
            qualitySettings.enableRealTimeLighting = true;
        } else {
            deviceTier = DeviceTier::Flagship;
            qualitySettings.targetFrameRate = 120;
            qualitySettings.renderScale = 1.25f;
            qualitySettings.particleCount = 2000;
            qualitySettings.enableAdvancedAI = true;
            qualitySettings.enableRealTimeLighting = true;
        }
        
        __android_log_print(ANDROID_LOG_INFO, "SignalLost", 
                           "Device tier: %d, RAM: %zu MB, Target FPS: %d", 
                           static_cast<int>(deviceTier), totalRAM, qualitySettings.targetFrameRate);
    }
}

FORCEINLINE void GameInstance::adjustQualitySettings(float frameTime) {
    float targetFrameTime = 1.0f / qualitySettings.targetFrameRate;
    
    // If we're running too slow, reduce quality
    if (frameTime > targetFrameTime * 1.2f) {
        if (qualitySettings.renderScale > 0.5f) {
            qualitySettings.renderScale *= 0.9f;
            __android_log_print(ANDROID_LOG_INFO, "SignalLost", 
                               "Reducing render scale to %.2f", qualitySettings.renderScale);
        }
        
        if (qualitySettings.particleCount > 100) {
            qualitySettings.particleCount = static_cast<uint32_t>(qualitySettings.particleCount * 0.8f);
            __android_log_print(ANDROID_LOG_INFO, "SignalLost", 
                               "Reducing particle count to %d", qualitySettings.particleCount);
        }
    }
    // If we're running fast, increase quality
    else if (frameTime < targetFrameTime * 0.8f) {
        if (qualitySettings.renderScale < 1.5f) {
            qualitySettings.renderScale *= 1.1f;
            __android_log_print(ANDROID_LOG_INFO, "SignalLost", 
                               "Increasing render scale to %.2f", qualitySettings.renderScale);
        }
        
        if (qualitySettings.particleCount < 2000) {
            qualitySettings.particleCount = static_cast<uint32_t>(qualitySettings.particleCount * 1.2f);
            __android_log_print(ANDROID_LOG_INFO, "SignalLost", 
                               "Increasing particle count to %d", qualitySettings.particleCount);
        }
    }
}
