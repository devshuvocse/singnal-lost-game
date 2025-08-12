#ifndef SIGNALLOST_DRONEAI_H
#define SIGNALLOST_DRONEAI_H

class DroneAI {
public:
    DroneAI() = default;
    ~DroneAI() = default;
    
    FORCEINLINE void update(float deltaTime);
};

#endif // SIGNALLOST_DRONEAI_H
