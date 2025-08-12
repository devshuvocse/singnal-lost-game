#ifndef SIGNALLOST_PHYSICS2D_H
#define SIGNALLOST_PHYSICS2D_H

class Physics2D {
public:
    Physics2D() = default;
    ~Physics2D() = default;
    
    FORCEINLINE void update(float deltaTime);
};

#endif // SIGNALLOST_PHYSICS2D_H
