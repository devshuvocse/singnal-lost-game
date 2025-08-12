#ifndef SIGNALLOST_GAMEINSTANCE_H
#define SIGNALLOST_GAMEINSTANCE_H

#include "include/Common.h"
#include <queue>
#include <unordered_map>
#include <condition_variable>

// Performance-critical data structures
struct alignas(16) GameState {
    float deltaTime;
    uint64_t frameCount;
    float playerPosition[3];
    float playerVelocity[3];
    uint32_t activeDrones;
    uint32_t activeSignals;
    float cpuUsage;
    float memoryUsage;
    float batteryLevel;
    float temperature;
};

// Lock-free circular buffer for high-frequency updates
template<typename T, size_t Size>
class LockFreeCircularBuffer {
private:
    std::array<T, Size> buffer;
    std::atomic<size_t> writeIndex{0};
    std::atomic<size_t> readIndex{0};
    
public:
    FORCEINLINE bool push(const T& item) {
        size_t currentWrite = writeIndex.load(std::memory_order_relaxed);
        size_t nextWrite = (currentWrite + 1) % Size;
        
        if (nextWrite == readIndex.load(std::memory_order_acquire)) {
            return false; // Buffer full
        }
        
        buffer[currentWrite] = item;
        writeIndex.store(nextWrite, std::memory_order_release);
        return true;
    }
    
    FORCEINLINE bool pop(T& item) {
        size_t currentRead = readIndex.load(std::memory_order_relaxed);
        
        if (currentRead == writeIndex.load(std::memory_order_acquire)) {
            return false; // Buffer empty
        }
        
        item = buffer[currentRead];
        readIndex.store((currentRead + 1) % Size, std::memory_order_release);
        return true;
    }
    
    FORCEINLINE size_t size() const {
        size_t write = writeIndex.load(std::memory_order_acquire);
        size_t read = readIndex.load(std::memory_order_acquire);
        return (write >= read) ? (write - read) : (Size - read + write);
    }
};

// Memory pool for zero-allocation gameplay
template<typename T, size_t PoolSize>
class ObjectPool {
private:
    std::array<T, PoolSize> objects;
    std::array<bool, PoolSize> used;
    std::mutex poolMutex;
    
public:
    ObjectPool() {
        used.fill(false);
    }
    
    FORCEINLINE T* allocate() {
        std::lock_guard<std::mutex> lock(poolMutex);
        for (size_t i = 0; i < PoolSize; ++i) {
            if (!used[i]) {
                used[i] = true;
                return &objects[i];
            }
        }
        return nullptr; // Pool exhausted
    }
    
    FORCEINLINE void deallocate(T* obj) {
        std::lock_guard<std::mutex> lock(poolMutex);
        size_t index = obj - &objects[0];
        if (index < PoolSize) {
            used[index] = false;
        }
    }
};

// Spatial partitioning for efficient collision detection
template<typename T>
class QuadTree {
private:
    struct QuadTreeNode {
        float bounds[4]; // x, y, width, height
        std::vector<T*> objects;
        std::array<std::unique_ptr<QuadTreeNode>, 4> children;
        bool isLeaf;
        
        QuadTreeNode(float x, float y, float w, float h) 
            : bounds{x, y, w, h}, isLeaf(true) {}
    };
    
    std::unique_ptr<QuadTreeNode> root;
    size_t maxObjectsPerNode;
    size_t maxDepth;
    
public:
    QuadTree(float x, float y, float width, float height, 
             size_t maxObjects = 10, size_t maxDepth = 8)
        : root(std::make_unique<QuadTreeNode>(x, y, width, height))
        , maxObjectsPerNode(maxObjects)
        , maxDepth(maxDepth) {}
    
    FORCEINLINE void insert(T* object, float x, float y, float radius);
    FORCEINLINE std::vector<T*> query(float x, float y, float radius) const;
    FORCEINLINE void clear();
    
private:
    void subdivide(QuadTreeNode* node);
    void queryNode(const QuadTreeNode* node, float x, float y, float radius, 
                   std::vector<T*>& result) const;
};

// Main game instance class
class GameInstance {
public:
    static GameInstance& getInstance();
    
    // Core game loop
    FORCEINLINE void update(float deltaTime);
    FORCEINLINE void render();
    FORCEINLINE void handleInput();
    
    // Performance-critical systems
    FORCEINLINE void updateGameLogic(float deltaTime);
    FORCEINLINE void updateAI(float deltaTime);
    FORCEINLINE void updatePhysics(float deltaTime);
    FORCEINLINE void updateAudio(float deltaTime);
    
    // Memory management
    FORCEINLINE void* allocateGameObject(size_t size);
    FORCEINLINE void deallocateGameObject(void* ptr);
    
    // Threading
    FORCEINLINE void startWorkerThreads();
    FORCEINLINE void stopWorkerThreads();
    
    // Performance monitoring
    FORCEINLINE float getAverageFrameTime() const;
    FORCEINLINE float getMemoryUsageMB() const;
    FORCEINLINE bool isPerformanceAcceptable() const;
    
    // Device-specific optimization
    FORCEINLINE void detectDeviceCapabilities();
    FORCEINLINE void adjustQualitySettings(float frameTime);
    
    // Getters for game systems
    FORCEINLINE PlayerCharacter* getPlayer() const { return player.get(); }
    FORCEINLINE SignalRadar* getRadar() const { return radar.get(); }
    FORCEINLINE PerformanceManager* getPerformanceManager() const { return performanceManager.get(); }
    
private:
    GameInstance();
    ~GameInstance();
    
    // Core game systems
    std::unique_ptr<PlayerCharacter> player;
    std::unique_ptr<SignalRadar> radar;
    std::unique_ptr<DroneAI> droneAI;
    std::unique_ptr<WirePuzzle> wirePuzzle;
    std::unique_ptr<FrequencyTuner> frequencyTuner;
    std::unique_ptr<PerformanceManager> performanceManager;
    std::unique_ptr<MemoryManager> memoryManager;
    std::unique_ptr<ThreadManager> threadManager;
    std::unique_ptr<Profiler> profiler;
    std::unique_ptr<LevelStreaming> levelStreaming;
    std::unique_ptr<Physics2D> physics;
    std::unique_ptr<AudioManager> audioManager;
    std::unique_ptr<PowerManager> powerManager;
    
    // High-performance data structures
    LockFreeCircularBuffer<GameState, 300> gameStateBuffer; // 5 seconds at 60 FPS
    QuadTree<void*> spatialIndex;
    
    // Memory pools for zero-allocation gameplay
    ObjectPool<struct NetworkNode, 1024> nodePool;
    ObjectPool<struct Drone, 256> dronePool;
    ObjectPool<struct ParticleEffect, 512> effectPool;
    
    // Threading
    std::atomic<bool> running{false};
    std::thread gameLogicThread;
    std::thread aiThread;
    std::thread audioThread;
    std::thread networkingThread;
    
    // Performance tracking
    std::chrono::high_resolution_clock::time_point frameStart;
    std::array<float, 300> frameTimeHistory;
    size_t frameTimeIndex{0};
    
    // Game state
    GameState currentState;
    std::atomic<uint64_t> frameCount{0};
    
    // Device capabilities
    enum class DeviceTier { Low, Mid, High, Flagship };
    DeviceTier deviceTier{DeviceTier::Mid};
    
    // Quality settings
    struct QualitySettings {
        uint32_t targetFrameRate{60};
        float renderScale{1.0f};
        uint32_t particleCount{500};
        bool enableAdvancedAI{true};
        bool enableRealTimeLighting{true};
    } qualitySettings;
    
    // Singleton pattern
    static std::unique_ptr<GameInstance> instance;
    static std::mutex instanceMutex;
};

// Performance profiling macros
#define PROFILE_SCOPE(name) auto _prof_##name = Profiler::getInstance().beginScope(#name)
#define PROFILE_FUNCTION() PROFILE_SCOPE(__FUNCTION__)
#define PROFILE_FRAME() auto _prof_frame = Profiler::getInstance().beginFrame()

// SIMD optimization macros
#define FORCEINLINE __attribute__((always_inline)) inline
#define ALIGN16 __attribute__((aligned(16)))
#define ALIGN32 __attribute__((aligned(32)))

// Memory alignment helpers
template<typename T>
FORCEINLINE T* aligned_alloc(size_t alignment, size_t size) {
    void* ptr = nullptr;
    posix_memalign(&ptr, alignment, size);
    return static_cast<T*>(ptr);
}

template<typename T>
FORCEINLINE void aligned_free(T* ptr) {
    free(ptr);
}

#endif // SIGNALLOST_GAMEINSTANCE_H
