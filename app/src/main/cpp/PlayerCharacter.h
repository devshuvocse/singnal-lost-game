#ifndef SIGNALLOST_PLAYERCHARACTER_H
#define SIGNALLOST_PLAYERCHARACTER_H

#include "include/Common.h"



// Lock-free input buffer
class InputBuffer {
private:
    static constexpr size_t BUFFER_SIZE = 16;
    std::array<FInputCommand, BUFFER_SIZE> buffer;
    std::atomic<uint32_t> writeIndex{0};
    std::atomic<uint32_t> readIndex{0};
    
public:
    FORCEINLINE bool push(const FInputCommand& command) {
        uint32_t currentWrite = writeIndex.load(std::memory_order_relaxed);
        uint32_t nextWrite = (currentWrite + 1) % BUFFER_SIZE;
        
        if (nextWrite == readIndex.load(std::memory_order_acquire)) {
            return false; // Buffer full
        }
        
        buffer[currentWrite] = command;
        writeIndex.store(nextWrite, std::memory_order_release);
        return true;
    }
    
    FORCEINLINE bool pop(FInputCommand& command) {
        uint32_t currentRead = readIndex.load(std::memory_order_relaxed);
        
        if (currentRead == writeIndex.load(std::memory_order_acquire)) {
            return false; // Buffer empty
        }
        
        command = buffer[currentRead];
        readIndex.store((currentRead + 1) % BUFFER_SIZE, std::memory_order_release);
        return true;
    }
    
    FORCEINLINE size_t size() const {
        uint32_t write = writeIndex.load(std::memory_order_acquire);
        uint32_t read = readIndex.load(std::memory_order_acquire);
        return (write >= read) ? (write - read) : (BUFFER_SIZE - read + write);
    }
};

// Collision shape for fast collision detection
struct alignas(16) FCollisionShape {
    FVector4 center;
    float radius;
    uint32_t collisionMask;
    uint32_t reserved;
    
    FCollisionShape() : center(), radius(0), collisionMask(0), reserved(0) {}
    FCollisionShape(const FVector4& c, float r, uint32_t mask = 0xFFFFFFFF) 
        : center(c), radius(r), collisionMask(mask), reserved(0) {}
};

// Player character class
class PlayerCharacter {
public:
    PlayerCharacter();
    ~PlayerCharacter();
    
    // Core update functions
    FORCEINLINE void update(float deltaTime);
    FORCEINLINE void handleInput();
    FORCEINLINE void render();
    
    // Movement functions
    FORCEINLINE void setMovementInput(const FVector4& input);
    FORCEINLINE void setPosition(const FVector4& position);
    FORCEINLINE void setVelocity(const FVector4& velocity);
    
    // Getters
    FORCEINLINE const FVector4& getPosition() const { return position; }
    FORCEINLINE const FVector4& getVelocity() const { return velocity; }
    FORCEINLINE const FVector4& getMovementVector() const { return movementVector; }
    FORCEINLINE float getSpeed() const { return speed; }
    FORCEINLINE bool isMoving() const { return isMovingFlag; }
    
    // Collision detection
    FORCEINLINE bool checkCollision(const FVector4& newPosition) const;
    FORCEINLINE const FCollisionShape& getCollisionShape() const { return collisionShape; }
    
    // Performance monitoring
    FORCEINLINE void updateAnimationState(float deltaTime);
    FORCEINLINE void updateStealthMechanics(float deltaTime);
    FORCEINLINE void updateStamina(float deltaTime);
    FORCEINLINE void handleTapInput(const FInputCommand& command);
    FORCEINLINE void handleLongPressInput(const FInputCommand& command);
    FORCEINLINE FVector4 calculateSlideVector(const FVector4& newPosition) const;
    FORCEINLINE float getInputLatency() const { return inputLatency; }
    FORCEINLINE uint32_t getProcessedInputs() const { return processedInputs; }
    
private:
    // Position and movement
    alignas(16) FVector4 position;
    alignas(16) FVector4 velocity;
    alignas(16) FVector4 movementVector;
    alignas(16) FVector4 targetPosition;
    
    // Movement parameters
    float speed;
    float acceleration;
    float deceleration;
    float maxSpeed;
    float turnSpeed;
    
    // Input handling
    InputBuffer inputBuffer;
    FVector4 lastInput;
    float inputLatency;
    uint32_t processedInputs;
    uint32_t totalInputs;
    
    // State flags
    std::atomic<bool> isMovingFlag{false};
    std::atomic<bool> isSprinting{false};
    std::atomic<bool> isCrouching{false};
    
    // Collision
    FCollisionShape collisionShape;
    std::vector<FCollisionShape> nearbyColliders;
    
    // Performance tracking
    std::chrono::high_resolution_clock::time_point lastInputTime;
    std::array<float, 60> inputLatencyHistory;
    size_t latencyIndex{0};
    
    // Internal functions
    FORCEINLINE void processInputBuffer();
    FORCEINLINE FVector4 calculateMovementSIMD(const FVector4& input, float deltaTime) const;
    FORCEINLINE bool checkCollisionFast(const FVector4& newPosition) const;
    FORCEINLINE void updateCollisionShape();
    FORCEINLINE void updateInputLatency(float latency);
    
    // Movement prediction
    FORCEINLINE FVector4 predictPosition(float timeAhead) const;
    FORCEINLINE void applyMovementPrediction();
    
    // Animation state
    enum class MovementState : uint8_t {
        Idle,
        Walking,
        Running,
        Sprinting,
        Crouching
    };
    
    MovementState currentState{MovementState::Idle};
    float animationTime{0.0f};
    
    // Health and status
    float health{100.0f};
    float stamina{100.0f};
    float staminaRegenRate{10.0f};
    float staminaDrainRate{15.0f};
    
    // Equipment and abilities
    bool hasRadar{true};
    bool hasHackingTool{true};
    bool hasStealthMode{false};
    
    // Stealth mechanics
    float noiseLevel{0.0f};
    float visibilityLevel{1.0f};
    float stealthMultiplier{1.0f};
    
    // Hacking abilities
    float hackingRange{5.0f};
    float hackingSpeed{1.0f};
    bool isHacking{false};
    float hackingProgress{0.0f};
    
    // Signal detection
    float signalDetectionRange{10.0f};
    float signalStrength{1.0f};
    bool isDetected{false};
    
    // Performance optimization
    static constexpr float MOVEMENT_THRESHOLD = 0.01f;
    static constexpr float COLLISION_EPSILON = 0.001f;
    static constexpr uint32_t MAX_COLLISION_CHECKS = 8;
    
    // SIMD constants
    alignas(16) static const float SIMD_CONSTANTS[4];
};



#endif // SIGNALLOST_PLAYERCHARACTER_H
