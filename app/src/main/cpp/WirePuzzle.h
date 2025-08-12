#ifndef SIGNALLOST_WIREPUZZLE_H
#define SIGNALLOST_WIREPUZZLE_H

class WirePuzzle {
public:
    WirePuzzle() = default;
    ~WirePuzzle() = default;
    
    FORCEINLINE void update(float deltaTime);
    FORCEINLINE void handleInput();
    FORCEINLINE void render();
};

#endif // SIGNALLOST_WIREPUZZLE_H
