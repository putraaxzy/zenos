#ifndef PHYSICS_H
#define PHYSICS_H

struct GameState {
    float gojoZ = 0.0f;
    float objectZ = 15.0f;
    bool isImpact = false;
    bool isInfinityActive = false;
    bool isPaused = false;
    
    // tracking buat zeno
    int zenoSteps = 0;              // counter langkah
    float initialDistance = 15.0f;  // jarak awal dari gojo
    float totalTraveled = 0.0f;     // akumulasi jarak
    float currentVelocity = 0.0f;   // speed sekarang
};

class Physics {
private:
    float initialVelocity = 0.2f;
    float decayConstant = 0.1f;
    float infinityRange = 6.0f;

public:
    Physics();
    void update(GameState &state);
    void reset(GameState &state);
};

#endif