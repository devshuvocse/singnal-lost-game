#ifndef SIGNALLOST_FREQUENCYTUNER_H
#define SIGNALLOST_FREQUENCYTUNER_H

class FrequencyTuner {
public:
    FrequencyTuner() = default;
    ~FrequencyTuner() = default;
    
    FORCEINLINE void update(float deltaTime);
    FORCEINLINE void handleInput();
    FORCEINLINE void render();
};

#endif // SIGNALLOST_FREQUENCYTUNER_H
