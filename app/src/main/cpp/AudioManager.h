#ifndef SIGNALLOST_AUDIOMANAGER_H
#define SIGNALLOST_AUDIOMANAGER_H

class AudioManager {
public:
    AudioManager() = default;
    ~AudioManager() = default;
    
    FORCEINLINE void update(float deltaTime);
};

#endif // SIGNALLOST_AUDIOMANAGER_H
