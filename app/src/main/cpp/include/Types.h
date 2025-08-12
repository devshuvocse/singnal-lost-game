#ifndef SIGNALLOST_TYPES_H
#define SIGNALLOST_TYPES_H

#include "Common.h"
#include <arm_neon.h>
#include <algorithm>

// Forward declarations
class PlayerCharacter;
class SignalRadar;
class DroneAI;
class WirePuzzle;
class FrequencyTuner;
class PerformanceManager;
class MemoryManager;
class ThreadManager;
class Profiler;
class LevelStreaming;
class Physics2D;
class AudioManager;
class PowerManager;

// Vector types
struct FVector4 {
    float x, y, z, w;
    
    FVector4() : x(0), y(0), z(0), w(0) {}
    FVector4(float x, float y, float z = 0, float w = 0) : x(x), y(y), z(z), w(w) {}
    
    FORCEINLINE float32x4_t toSIMD() const {
        return vld1q_f32(&x);
    }
    
    FORCEINLINE void fromSIMD(float32x4_t vec) {
        vst1q_f32(&x, vec);
    }
    
    FORCEINLINE FVector4 operator+(const FVector4& other) const {
        return FVector4(x + other.x, y + other.y, z + other.z, w + other.w);
    }
    
    FORCEINLINE FVector4 operator-(const FVector4& other) const {
        return FVector4(x - other.x, y - other.y, z - other.z, w - other.w);
    }
    
    FORCEINLINE FVector4 operator*(float scalar) const {
        return FVector4(x * scalar, y * scalar, z * scalar, w * scalar);
    }
    
    FORCEINLINE float length() const {
        return sqrtf(x*x + y*y + z*z + w*w);
    }
    
    FORCEINLINE FVector4 normalized() const {
        float len = length();
        if (len > 0.0001f) {
            return *this * (1.0f / len);
        }
        return FVector4();
    }
};

// Input types
enum class EInputType {
    Touch,
    LongPress,
    Swipe,
    Pinch
};

struct FInputCommand {
    EInputType type;
    FVector4 position;
    FVector4 delta;
    float pressure;
    uint32_t pointerId;
    uint64_t timestamp;
    
    FInputCommand() : type(EInputType::Touch), pressure(0), pointerId(0), timestamp(0) {}
};

// Signal types
enum class ESignalType {
    Network,
    Drone,
    Security,
    Interference,
    Player
};

enum class ESignalPriority {
    Low,
    Medium,
    High,
    Critical
};

struct FSignalData {
    uint32_t id;
    FVector4 position;
    float strength;
    ESignalType type;
    ESignalPriority priority;
    float frequency;
    float lifetime;
    bool active;
    
    FSignalData() : id(0), strength(0), type(ESignalType::Network), 
                    priority(ESignalPriority::Medium), frequency(0), 
                    lifetime(0), active(false) {}
};

// Game state types
struct FGameState {
    float deltaTime;
    uint64_t frameCount;
    FVector4 playerPosition;
    FVector4 playerVelocity;
    float playerStamina;
    float playerHealth;
    bool gamePaused;
    bool gameOver;
    
    FGameState() : deltaTime(0), frameCount(0), playerStamina(100), 
                   playerHealth(100), gamePaused(false), gameOver(false) {}
};

// Network node structure
struct NetworkNode {
    uint32_t id;
    FVector4 position;
    float signalStrength;
    bool active;
    float lastUpdateTime;
    
    NetworkNode() : id(0), signalStrength(0), active(false), lastUpdateTime(0) {}
};

// Drone structure
struct Drone {
    uint32_t id;
    FVector4 position;
    FVector4 velocity;
    FVector4 target;
    float speed;
    float detectionRange;
    bool active;
    float lastUpdateTime;
    
    Drone() : id(0), speed(0), detectionRange(0), active(false), lastUpdateTime(0) {}
};

// Particle effect structure
struct ParticleEffect {
    uint32_t id;
    FVector4 position;
    FVector4 velocity;
    float lifetime;
    float maxLifetime;
    float size;
    bool active;
    
    ParticleEffect() : id(0), lifetime(0), maxLifetime(0), size(0), active(false) {}
};

// Performance metrics
struct FPerformanceMetrics {
    float frameTime;
    float cpuUsage;
    float memoryUsage;
    float batteryLevel;
    float temperature;
    uint32_t drawCalls;
    uint32_t triangles;
    
    FPerformanceMetrics() : frameTime(0), cpuUsage(0), memoryUsage(0), 
                           batteryLevel(100), temperature(0), drawCalls(0), triangles(0) {}
};

// Memory pool template
template<typename T, size_t PoolSize>
class ObjectPool {
private:
    std::array<T, PoolSize> objects;
    std::array<bool, PoolSize> used;
    std::mutex poolMutex;
    
public:
    ObjectPool() : used{} {}
    
    FORCEINLINE T* allocate() {
        std::lock_guard<std::mutex> lock(poolMutex);
        for (size_t i = 0; i < PoolSize; ++i) {
            if (!used[i]) {
                used[i] = true;
                return &objects[i];
            }
        }
        return nullptr;
    }
    
    FORCEINLINE void deallocate(T* obj) {
        std::lock_guard<std::mutex> lock(poolMutex);
        size_t index = obj - &objects[0];
        if (index < PoolSize) {
            used[index] = false;
        }
    }
    
    FORCEINLINE size_t getUsedCount() const {
        std::lock_guard<std::mutex> lock(poolMutex);
        size_t count = 0;
        for (bool isUsed : used) {
            if (isUsed) ++count;
        }
        return count;
    }
};

#endif // SIGNALLOST_TYPES_H
