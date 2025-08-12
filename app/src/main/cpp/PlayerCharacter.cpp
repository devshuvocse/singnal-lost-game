#include "PlayerCharacter.h"
#include <android/log.h>
#include <cmath>
#include <algorithm>

// SIMD constants
alignas(16) const float PlayerCharacter::SIMD_CONSTANTS[4] = {
    1.0f, 0.0f, 0.0f, 0.0f
};

PlayerCharacter::PlayerCharacter() 
    : position(0, 0, 0)
    , velocity(0, 0, 0)
    , movementVector(0, 0, 0)
    , targetPosition(0, 0, 0)
    , speed(5.0f)
    , acceleration(20.0f)
    , deceleration(15.0f)
    , maxSpeed(8.0f)
    , turnSpeed(360.0f)
    , inputLatency(0.0f)
    , processedInputs(0)
    , totalInputs(0)
    , collisionShape(position, 0.5f)
    , lastInputTime(std::chrono::high_resolution_clock::now()) {
    
    inputLatencyHistory.fill(0.0f);
    nearbyColliders.reserve(16);
    
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "PlayerCharacter initialized");
}

PlayerCharacter::~PlayerCharacter() {
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "PlayerCharacter destroyed");
}

FORCEINLINE void PlayerCharacter::update(float deltaTime) {
    // Process input buffer
    processInputBuffer();
    
    // Update movement
    if (isMovingFlag.load(std::memory_order_acquire)) {
        // Calculate new velocity using SIMD
        FVector4 targetVelocity = calculateMovementSIMD(movementVector, deltaTime);
        
        // Apply acceleration/deceleration
        float32x4_t currentVel = SIMD::loadVector(velocity);
        float32x4_t targetVel = SIMD::loadVector(targetVelocity);
        float32x4_t diff = SIMD::subtractVectors(targetVel, currentVel);
        
        float accel = (movementVector.length() > MOVEMENT_THRESHOLD) ? acceleration : deceleration;
        float32x4_t accelVec = SIMD::multiplyVector(diff, accel * deltaTime);
        float32x4_t newVel = SIMD::addVectors(currentVel, accelVec);
        
        // Clamp to max speed
        float currentSpeed = SIMD::vectorLength(newVel);
        if (currentSpeed > maxSpeed) {
            newVel = SIMD::multiplyVector(SIMD::normalizeVector(newVel), maxSpeed);
        }
        
        SIMD::storeVector(velocity, newVel);
        
        // Update position
        FVector4 newPosition = position + velocity * deltaTime;
        
        // Check collision before applying movement
        if (!checkCollisionFast(newPosition)) {
            position = newPosition;
            updateCollisionShape();
        } else {
            // Try sliding along walls
            FVector4 slideVector = calculateSlideVector(newPosition);
            FVector4 slidePosition = position + slideVector * deltaTime;
            
            if (!checkCollisionFast(slidePosition)) {
                position = slidePosition;
                updateCollisionShape();
            }
        }
    } else {
        // Apply deceleration when not moving
        float32x4_t currentVel = SIMD::loadVector(velocity);
        float32x4_t decelVec = SIMD::multiplyVector(currentVel, -deceleration * deltaTime);
        float32x4_t newVel = SIMD::addVectors(currentVel, decelVec);
        
        // Stop if velocity is very small
        if (SIMD::vectorLength(newVel) < 0.1f) {
            newVel = SIMD::loadVector(FVector4());
        }
        
        SIMD::storeVector(velocity, newVel);
        position = position + velocity * deltaTime;
    }
    
    // Update animation state
    updateAnimationState(deltaTime);
    
    // Update stealth mechanics
    updateStealthMechanics(deltaTime);
    
    // Update stamina
    updateStamina(deltaTime);
    
    // Update hacking progress
    if (isHacking) {
        hackingProgress += hackingSpeed * deltaTime;
        if (hackingProgress >= 100.0f) {
            hackingProgress = 100.0f;
            isHacking = false;
            // Trigger hacking completion event
        }
    }
}

FORCEINLINE void PlayerCharacter::handleInput() {
    // Input is handled through the input buffer
    // This function is called from the main thread
    auto currentTime = std::chrono::high_resolution_clock::now();
    
    // Process any pending input commands
    FInputCommand command;
    while (inputBuffer.pop(command)) {
        // Calculate input latency
        float latency = std::chrono::duration<float>(currentTime - lastInputTime).count();
        updateInputLatency(latency);
        lastInputTime = currentTime;
        
        // Process input based on type
        switch (command.inputType) {
            case 0: // Movement
                setMovementInput(command.movement);
                break;
            case 1: // Tap
                handleTapInput(command);
                break;
            case 2: // Long press
                handleLongPressInput(command);
                break;
        }
        
        processedInputs++;
    }
    
    totalInputs++;
}

FORCEINLINE void PlayerCharacter::render() {
    // Rendering is handled by the renderer
    // This function can be used for debug visualization
}

FORCEINLINE void PlayerCharacter::setMovementInput(const FVector4& input) {
    // Normalize input vector
    float inputLength = input.length();
    if (inputLength > 0.001f) {
        movementVector = input * (1.0f / inputLength);
        isMovingFlag.store(true, std::memory_order_release);
    } else {
        movementVector = FVector4();
        isMovingFlag.store(false, std::memory_order_release);
    }
    
    // Apply sprint modifier
    if (isSprinting.load(std::memory_order_acquire) && stamina > 0) {
        movementVector = movementVector * 1.5f;
    }
    
    // Apply crouch modifier
    if (isCrouching.load(std::memory_order_acquire)) {
        movementVector = movementVector * 0.5f;
    }
}

FORCEINLINE void PlayerCharacter::setPosition(const FVector4& newPosition) {
    position = newPosition;
    updateCollisionShape();
}

FORCEINLINE void PlayerCharacter::setVelocity(const FVector4& newVelocity) {
    velocity = newVelocity;
}

FORCEINLINE bool PlayerCharacter::checkCollision(const FVector4& newPosition) const {
    return checkCollisionFast(newPosition);
}

FORCEINLINE void PlayerCharacter::processInputBuffer() {
    // This function processes the input buffer in batches for efficiency
    FInputCommand command;
    int processed = 0;
    const int maxProcessedPerFrame = 4; // Limit processing per frame
    
    while (inputBuffer.pop(command) && processed < maxProcessedPerFrame) {
        // Apply input smoothing
        FVector4 smoothedInput = lastInput * 0.7f + command.movement * 0.3f;
        setMovementInput(smoothedInput);
        lastInput = command.movement;
        processed++;
    }
}

FORCEINLINE FVector4 PlayerCharacter::calculateMovementSIMD(const FVector4& input, float deltaTime) const {
    // SIMD-optimized movement calculation
    float32x4_t inputVec = SIMD::loadVector(input);
    float32x4_t speedVec = SIMD::multiplyVector(inputVec, speed);
    
    // Apply movement modifiers
    if (isSprinting.load(std::memory_order_acquire)) {
        speedVec = SIMD::multiplyVector(speedVec, 1.5f);
    }
    
    if (isCrouching.load(std::memory_order_acquire)) {
        speedVec = SIMD::multiplyVector(speedVec, 0.5f);
    }
    
    FVector4 result;
    SIMD::storeVector(result, speedVec);
    return result;
}

FORCEINLINE bool PlayerCharacter::checkCollisionFast(const FVector4& newPosition) const {
    // Fast collision detection using spatial partitioning
    // This is a simplified version - in practice, you'd query the spatial index
    
    // Check against nearby colliders
    for (const auto& collider : nearbyColliders) {
        FVector4 diff = newPosition - collider.center;
        float distance = diff.length();
        
        if (distance < (collisionShape.radius + collider.radius)) {
            return true; // Collision detected
        }
    }
    
    return false;
}

FORCEINLINE void PlayerCharacter::updateCollisionShape() {
    collisionShape.center = position;
}

FORCEINLINE void PlayerCharacter::updateInputLatency(float latency) {
    inputLatencyHistory[latencyIndex] = latency;
    latencyIndex = (latencyIndex + 1) % inputLatencyHistory.size();
    
    // Calculate average latency
    float sum = 0.0f;
    for (float l : inputLatencyHistory) {
        sum += l;
    }
    inputLatency = sum / inputLatencyHistory.size();
}

FORCEINLINE FVector4 PlayerCharacter::predictPosition(float timeAhead) const {
    return position + velocity * timeAhead;
}

FORCEINLINE void PlayerCharacter::applyMovementPrediction() {
    // Apply client-side prediction to reduce input lag
    float predictionTime = inputLatency * 0.5f; // Predict half the latency
    targetPosition = predictPosition(predictionTime);
}

FORCEINLINE FVector4 PlayerCharacter::calculateSlideVector(const FVector4& newPosition) const {
    // Calculate sliding vector along walls
    FVector4 slideVector = velocity;
    
    for (const auto& collider : nearbyColliders) {
        FVector4 toCollider = collider.center - position;
        FVector4 normal = toCollider.normalized();
        
        // Project velocity onto wall normal
        float32x4_t velVec = SIMD::loadVector(velocity);
        float32x4_t normVec = SIMD::loadVector(normal);
        float projection = SIMD::dotProduct(velVec, normVec);
        
        if (projection < 0) {
            // Remove component along normal
            float32x4_t normalComponent = SIMD::multiplyVector(normVec, projection);
            float32x4_t tangentComponent = SIMD::subtractVectors(velVec, normalComponent);
            SIMD::storeVector(slideVector, tangentComponent);
        }
    }
    
    return slideVector;
}

void PlayerCharacter::updateAnimationState(float deltaTime) {
    float currentSpeed = velocity.length();
    
    MovementState newState = MovementState::Idle;
    
    if (currentSpeed > 0.1f) {
        if (isSprinting.load(std::memory_order_acquire)) {
            newState = MovementState::Sprinting;
        } else if (isCrouching.load(std::memory_order_acquire)) {
            newState = MovementState::Crouching;
        } else if (currentSpeed > maxSpeed * 0.7f) {
            newState = MovementState::Running;
        } else {
            newState = MovementState::Walking;
        }
    }
    
    if (newState != currentState) {
        currentState = newState;
        animationTime = 0.0f;
    } else {
        animationTime += deltaTime;
    }
}

void PlayerCharacter::updateStealthMechanics(float deltaTime) {
    // Update noise level based on movement
    float baseNoise = 0.0f;
    
    if (isMovingFlag.load(std::memory_order_acquire)) {
        float speed = velocity.length();
        baseNoise = speed * 0.1f;
        
        if (isSprinting.load(std::memory_order_acquire)) {
            baseNoise *= 2.0f;
        } else if (isCrouching.load(std::memory_order_acquire)) {
            baseNoise *= 0.3f;
        }
    }
    
    // Apply stealth multiplier
    noiseLevel = baseNoise * stealthMultiplier;
    
    // Update visibility based on movement and environment
    float baseVisibility = 1.0f;
    
    if (isCrouching.load(std::memory_order_acquire)) {
        baseVisibility *= 0.5f;
    }
    
    if (hasStealthMode) {
        baseVisibility *= 0.3f;
    }
    
    visibilityLevel = baseVisibility;
}

void PlayerCharacter::updateStamina(float deltaTime) {
    // Regenerate stamina when not sprinting
    if (!isSprinting.load(std::memory_order_acquire)) {
        stamina = std::min(100.0f, stamina + staminaRegenRate * deltaTime);
    } else {
        // Drain stamina when sprinting
        stamina = std::max(0.0f, stamina - staminaDrainRate * deltaTime);
        
        // Stop sprinting if out of stamina
        if (stamina <= 0.0f) {
            isSprinting.store(false, std::memory_order_release);
        }
    }
}

void PlayerCharacter::handleTapInput(const FInputCommand& command) {
    // Handle tap input (e.g., hacking, interaction)
    if (hasHackingTool && !isHacking) {
        // Start hacking
        isHacking = true;
        hackingProgress = 0.0f;
    }
}

void PlayerCharacter::handleLongPressInput(const FInputCommand& command) {
    // Handle long press input (e.g., sprint, crouch)
    if (command.pressure > 200) { // High pressure
        isSprinting.store(true, std::memory_order_release);
    } else {
        isCrouching.store(!isCrouching.load(std::memory_order_acquire), std::memory_order_release);
    }
}
