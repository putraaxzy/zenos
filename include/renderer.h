#ifndef RENDERER_H
#define RENDERER_H

#include "physics.h" 
#include <GL/gl.h>
#include <vector>
#include <cmath>

// camera modes
enum CameraMode { 
    CAM_FREE = 0,
    CAM_FOLLOW = 1,
    CAM_AUTO_ORBIT = 2
};

// particle for barrier effects
struct Particle {
    float x, y, z;
    float vx, vy, vz;
    float life, maxLife;
    float size;
    float r, g, b, a;
};

// impact particle
struct ImpactParticle {
    float x, y, z;
    float vx, vy, vz;
    float life, maxLife;
    float size;
    float r, g, b, a;
    float gravity;
    float rotSpeed;
    float rotation;
};

// ablation particle
struct AblationParticle {
    float x, y, z;
    float vx, vy, vz;
    float life, maxLife;
    float size;
    float r, g, b, a;
    float drag;
};

// shockwave ring
struct Shockwave {
    float radius;
    float maxRadius;
    float alpha;
    float thickness;
    float speed;
};

// trail point for projectile
struct TrailPoint {
    float x, y, z;
    float alpha;
};

// energy ring
struct EnergyRing {
    float radius;
    float alpha;
    float speed;
};

// spark particle
struct Spark {
    float x, y, z;
    float vx, vy, vz;
    float life;
    float r, g, b;
};

// heat wave distortion
struct HeatWave {
    float z;
    float intensity;
    float life;
};

class Renderer {
public:
    void init();
    void draw(const GameState &state);
    void resize(int w, int h);
    
    void zoom(float delta);
    void rotate(float dx, float dy);
    void pan(float dx, float dy);
    void resetCamera();
    
    void setCameraMode(CameraMode mode);
    CameraMode getCameraMode() const { return cameraMode; }
    
    // effects triggers
    void triggerImpactFlash();
    void triggerCameraShake(float intensity);
    void triggerExplosion(float x, float y, float z);
    void triggerShockwave(float x, float y, float z);
    
private:
    void setupLights();
    void generateTextures();
    void drawGrid();
    void drawGojoBody(const GameState &state);
    void drawBarrier(const GameState &state);
    void drawProjectile(const GameState &state);
    
    // effects
    void updateCamera(const GameState &state);
    void updateParticles(float dt);
    void updateTrail(const GameState &state);
    void updateEnergyRings(float dt);
    void updateImpactParticles(float dt);
    void updateShockwaves(float dt);
    void updateSparks(float dt);
    void updateAblation(const GameState &state);
    void updateHeatWaves(float dt);
    
    void drawParticles();
    void drawTrail();
    void drawEnergyRings(const GameState &state);
    void drawGlow(const GameState &state);
    void drawImpactFlash();
    void drawAuraRings(const GameState &state);
    void drawImpactParticles();
    void drawShockwaves();
    void drawSparks();
    void drawExplosionGlow();
    void drawAblationParticles();
    void drawAblationTrail(const GameState &state);
    void drawHeatGlow(const GameState &state);
    void drawHeatWaves(const GameState &state);
    void drawFrictionSparks(const GameState &state);
    
    void renderHud(const GameState &state);
    void renderBitmapString(float x, float y, void *font, const char *string);
    
    int windowWidth = 1024;
    int windowHeight = 768;
    void drawTexturedSphere(float radius, int slices, int stacks);
    void drawTexturedCube(float size);
    
    // camera state
    float cameraDistance = 20.0f;
    float cameraAngleX = 30.0f;
    float cameraAngleY = 45.0f;
    float cameraPanX = 0.0f;
    float cameraPanY = 0.0f;
    
    float targetDistance = 20.0f;
    float targetAngleX = 30.0f;
    float targetAngleY = 45.0f;
    float targetPanX = 0.0f;
    float targetPanY = 0.0f;
    
    CameraMode cameraMode = CAM_FREE;
    float autoOrbitAngle = 0.0f;
    float cameraShakeIntensity = 0.0f;
    float cameraShakeDecay = 0.90f;
    
    // impact flash
    float impactFlashAlpha = 0.0f;
    float impactFlashDecay = 0.92f;
    float impactFlashR = 1.0f, impactFlashG = 0.8f, impactFlashB = 0.5f;
    
    // explosion glow
    float explosionGlowAlpha = 0.0f;
    float explosionGlowX = 0.0f, explosionGlowY = 0.0f, explosionGlowZ = 0.0f;
    float explosionGlowRadius = 0.0f;
    
    // projectile heat (atmospheric entry)
    float projectileHeat = 0.0f;
    float projectileShrink = 1.0f;  
    
    // particles
    std::vector<Particle> barrierParticles;
    static constexpr int MAX_PARTICLES = 150;
    
    std::vector<TrailPoint> projectileTrail;
    static constexpr int MAX_TRAIL_POINTS = 25;
    
    std::vector<EnergyRing> energyRings;
    static constexpr int MAX_RINGS = 4;
    float ringSpawnTimer = 0.0f;
    
    std::vector<ImpactParticle> impactParticles;
    static constexpr int MAX_IMPACT_PARTICLES = 80;
    
    std::vector<Shockwave> shockwaves;
    static constexpr int MAX_SHOCKWAVES = 3;
    
    std::vector<Spark> sparks;
    static constexpr int MAX_SPARKS = 100;
    
    // ablation (atmospheric entry) 
    std::vector<AblationParticle> ablationParticles;
    static constexpr int MAX_ABLATION = 200;
    float ablationSpawnTimer = 0.0f;
    
    // heat waves
    std::vector<HeatWave> heatWaves;
    static constexpr int MAX_HEAT_WAVES = 8;
    float heatWaveTimer = 0.0f;
    
    float auraRotation = 0.0f;
    float animTime = 0.0f;
    
    GLuint textureGojo;
    GLuint textureBarrier;
    GLuint textureProjectile;
};

#endif