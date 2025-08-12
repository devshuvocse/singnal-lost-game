#ifndef SIGNALLOST_LEVELSTREAMING_H
#define SIGNALLOST_LEVELSTREAMING_H

class LevelStreaming {
public:
    LevelStreaming() = default;
    ~LevelStreaming() = default;
    
    FORCEINLINE void update(float deltaTime);
};

#endif // SIGNALLOST_LEVELSTREAMING_H
