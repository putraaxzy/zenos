#include "physics.h"
#include <cmath>
#include <algorithm>

Physics::Physics() {}

void Physics::update(GameState &state) {
    if (state.isPaused || state.isImpact) return;

    static constexpr float BARRIER_RADIUS = 2.5f;
    static constexpr float OBJECT_RADIUS = 0.6f;
    static constexpr float SAFE_DIST = BARRIER_RADIUS + OBJECT_RADIUS;
    static constexpr float ZENO_FRAC = 0.05f;
    
    const float distance = state.objectZ - state.gojoZ;
    
    if (state.isInfinityActive) {
        const float gap = distance - SAFE_DIST;
        
        if (gap <= 0.0f) {
            state.objectZ = state.gojoZ + SAFE_DIST;
            state.currentVelocity = 0.0f;
            return;
        }
        
        const float velocity = gap * ZENO_FRAC;
        
        state.zenoSteps++;
        state.totalTraveled += velocity;
        state.currentVelocity = velocity;
        state.objectZ -= velocity;
    }
    else {
        static constexpr float IMPACT_DIST = 1.0f;
        
        state.currentVelocity = initialVelocity;
        state.totalTraveled += initialVelocity;
        state.objectZ -= initialVelocity;
        
        if (distance <= IMPACT_DIST) {
            state.isImpact = true;
            state.objectZ = state.gojoZ + IMPACT_DIST;
        }
    }
}

void Physics::reset(GameState &state) {
    state.objectZ = 15.0f;
    state.isImpact = false;
    state.zenoSteps = 0;
    state.totalTraveled = 0.0f;
    state.currentVelocity = 0.0f;
    state.initialDistance = 15.0f - state.gojoZ;
}