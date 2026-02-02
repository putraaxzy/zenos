#include "renderer.h"
#include <GL/glut.h>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <cstdlib>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static inline float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

static inline float randFloat(float min, float max) {
    return min + static_cast<float>(rand()) / RAND_MAX * (max - min);
}

void Renderer::init() {
    glClearColor(0.01f, 0.01f, 0.03f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    setupLights();
    generateTextures();
    resetCamera();
    
    barrierParticles.reserve(MAX_PARTICLES);
    projectileTrail.reserve(MAX_TRAIL_POINTS);
    energyRings.reserve(MAX_RINGS);
    impactParticles.reserve(MAX_IMPACT_PARTICLES);
    shockwaves.reserve(MAX_SHOCKWAVES);
    sparks.reserve(MAX_SPARKS);
    ablationParticles.reserve(MAX_ABLATION);
    heatWaves.reserve(MAX_HEAT_WAVES);
    projectileHeat = 0.0f;
    projectileShrink = 1.0f;
}

void Renderer::generateTextures() {
    constexpr int TEX_SIZE = 256;
    constexpr float TEX_HALF = TEX_SIZE / 2.0f;
    constexpr float TEX_INV = 1.0f / TEX_HALF;
    
    auto* texData = new unsigned char[TEX_SIZE * TEX_SIZE * 4];
    
    glGenTextures(1, &textureGojo);
    glBindTexture(GL_TEXTURE_2D, textureGojo);
    for (int y = 0; y < TEX_SIZE; ++y) {
        for (int x = 0; x < TEX_SIZE; ++x) {
            const int idx = (y * TEX_SIZE + x) * 4;
            const float fx = (x - TEX_HALF) * TEX_INV;
            const float fy = (y - TEX_HALF) * TEX_INV;
            const float dist = std::sqrt(fx*fx + fy*fy);
            
            float wave1 = sin(dist * 20.0f) * 0.5f + 0.5f;
            float wave2 = sin(dist * 35.0f + 1.5f) * 0.3f + 0.7f;
            float glow = exp(-dist * 1.8f);
            float combined = wave1 * wave2 * glow;
            
            texData[idx + 0] = (unsigned char)(20 + combined * 80);
            texData[idx + 1] = (unsigned char)(80 + combined * 120);
            texData[idx + 2] = (unsigned char)(180 + combined * 75);
            texData[idx + 3] = 255;
        }
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, TEX_SIZE, TEX_SIZE, 0, GL_RGBA, GL_UNSIGNED_BYTE, texData);
    
    glGenTextures(1, &textureBarrier);
    glBindTexture(GL_TEXTURE_2D, textureBarrier);
    for (int y = 0; y < TEX_SIZE; ++y) {
        for (int x = 0; x < TEX_SIZE; ++x) {
            const int idx = (y * TEX_SIZE + x) * 4;
            const float fx = (x - TEX_HALF) * TEX_INV;
            const float fy = (y - TEX_HALF) * TEX_INV;
            const float dist = std::sqrt(fx*fx + fy*fy);
            
            float ripple = sin(dist * 25.0f) * 0.5f + 0.5f;
            float hex = sin(fx * 18.0f) * sin(fy * 18.0f) * 0.4f + 0.6f;
            float radial = exp(-dist * 0.8f);
            float intensity = ripple * hex * radial;
            
            texData[idx + 0] = (unsigned char)(30 + 80 * intensity);
            texData[idx + 1] = (unsigned char)(180 + 60 * intensity);
            texData[idx + 2] = (unsigned char)(220 + 35 * intensity);
            texData[idx + 3] = (unsigned char)(150 + 80 * intensity);
        }
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, TEX_SIZE, TEX_SIZE, 0, GL_RGBA, GL_UNSIGNED_BYTE, texData);
    
    glGenTextures(1, &textureProjectile);
    glBindTexture(GL_TEXTURE_2D, textureProjectile);
    constexpr float TEX_SIZE_INV = 1.0f / TEX_SIZE;
    for (int y = 0; y < TEX_SIZE; ++y) {
        for (int x = 0; x < TEX_SIZE; ++x) {
            const int idx = (y * TEX_SIZE + x) * 4;
            const float noise = (std::rand() % 100) * 0.004f;
            const float fx = x * TEX_SIZE_INV;
            const float fy = y * TEX_SIZE_INV;
            const float fire = std::sin(fx * 12.0f + fy * 10.0f) * 0.5f + 0.5f;
            const float swirl = std::sin(fx * 8.0f - fy * 6.0f) * 0.3f + 0.7f;
            const float intensity = std::fmin(fire * swirl + noise, 1.0f);
            
            texData[idx + 0] = (unsigned char)(255 * intensity);
            texData[idx + 1] = (unsigned char)(100 * intensity + 30);
            texData[idx + 2] = (unsigned char)(30 * intensity);
            texData[idx + 3] = 255;
        }
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, TEX_SIZE, TEX_SIZE, 0, GL_RGBA, GL_UNSIGNED_BYTE, texData);
    
    delete[] texData;
}

void Renderer::setCameraMode(CameraMode mode) {
    cameraMode = mode;
    if (mode == CAM_FREE) {
        targetDistance = cameraDistance;
        targetAngleX = cameraAngleX;
        targetAngleY = cameraAngleY;
    }
}


void Renderer::triggerImpactFlash() {
    impactFlashAlpha = 2.0f;
    impactFlashR = 1.0f;
    impactFlashG = 0.9f;
    impactFlashB = 0.7f;
}

void Renderer::triggerCameraShake(float intensity) {
    cameraShakeIntensity = intensity;
}

void Renderer::triggerExplosion(float x, float y, float z) {
    impactParticles.clear();
    sparks.clear();
    
    for (int i = 0; i < MAX_IMPACT_PARTICLES; ++i) {
        ImpactParticle p;
        p.x = x + randFloat(-0.3f, 0.3f);
        p.y = y + randFloat(-0.3f, 0.3f);
        p.z = z + randFloat(-0.3f, 0.3f);
        
        float theta = randFloat(0, 2.0f * M_PI);
        float phi = randFloat(-M_PI * 0.4f, M_PI * 0.6f);
        float speed = randFloat(0.3f, 0.8f);
        
        p.vx = speed * cos(phi) * cos(theta);
        p.vy = speed * sin(phi) + randFloat(0.2f, 0.5f);
        p.vz = speed * cos(phi) * sin(theta);
        
        p.maxLife = randFloat(60.0f, 120.0f);
        p.life = p.maxLife;
        p.size = randFloat(0.15f, 0.4f);
        p.gravity = randFloat(0.008f, 0.015f);
        p.rotSpeed = randFloat(-15.0f, 15.0f);
        p.rotation = randFloat(0, 360.0f);
        
        float colorRand = randFloat(0, 1);
        if (colorRand < 0.3f) {
            p.r = 1.0f; p.g = 1.0f; p.b = 0.8f;
        } else if (colorRand < 0.6f) {
            p.r = 1.0f; p.g = 0.8f; p.b = 0.2f;
        } else {
            p.r = 1.0f; p.g = 0.4f; p.b = 0.1f;
        }
        p.a = 1.0f;
        
        impactParticles.push_back(p);
    }
    
    for (int i = 0; i < MAX_SPARKS; ++i) {
        Spark s;
        s.x = x;
        s.y = y;
        s.z = z;
        
        float theta = randFloat(0, 2.0f * M_PI);
        float phi = randFloat(-M_PI * 0.3f, M_PI * 0.6f);
        float speed = randFloat(0.4f, 1.0f);
        
        s.vx = speed * cos(phi) * cos(theta);
        s.vy = speed * sin(phi) + 0.3f;
        s.vz = speed * cos(phi) * sin(theta);
        
        s.life = randFloat(40.0f, 80.0f);
        
        s.r = 1.0f;
        s.g = randFloat(0.9f, 1.0f);
        s.b = randFloat(0.7f, 1.0f);
        
        sparks.push_back(s);
    }
    
    explosionGlowAlpha = 3.0f;
    explosionGlowX = x;
    explosionGlowY = y;
    explosionGlowZ = z;
    explosionGlowRadius = 1.0f;
}

void Renderer::triggerShockwave(float x, float y, float z) {
    shockwaves.clear();
    
    Shockwave sw;
    sw.radius = 0.5f;
    sw.maxRadius = 10.0f;
    sw.alpha = 1.5f;
    sw.thickness = 0.3f;
    sw.speed = 0.2f;
    shockwaves.push_back(sw);
    
    Shockwave sw2;
    sw2.radius = 0.3f;
    sw2.maxRadius = 7.0f;
    sw2.alpha = 1.0f;
    sw2.thickness = 0.2f;
    sw2.speed = 0.15f;
    shockwaves.push_back(sw2);
    
    Shockwave sw3;
    sw3.radius = 0.1f;
    sw3.maxRadius = 5.0f;
    sw3.alpha = 0.8f;
    sw3.thickness = 0.15f;
    sw3.speed = 0.1f;
    shockwaves.push_back(sw3);
}

void Renderer::zoom(float delta) {
    targetDistance = std::clamp(targetDistance - delta * 2.0f, 5.0f, 100.0f);
}

void Renderer::rotate(float dx, float dy) {
    if (cameraMode == CAM_FREE) {
        targetAngleY += dx * 0.5f;
        targetAngleX = std::clamp(targetAngleX + dy * 0.5f, -89.0f, 89.0f);
    }
}

void Renderer::pan(float dx, float dy) {
    if (cameraMode == CAM_FREE) {
        targetPanX -= dx * 0.05f;
        targetPanY += dy * 0.05f;
    }
}

void Renderer::resetCamera() {
    targetDistance = cameraDistance = 20.0f;
    targetAngleX = cameraAngleX = 30.0f;
    targetAngleY = cameraAngleY = 45.0f;
    targetPanX = cameraPanX = 0.0f;
    targetPanY = cameraPanY = 0.0f;
    cameraMode = CAM_FREE;
    autoOrbitAngle = 0.0f;
}

void Renderer::updateCamera(const GameState &state) {
    constexpr float LERP_SPEED = 0.08f;
    
    switch (cameraMode) {
        case CAM_FOLLOW: {
            targetPanX = 0.0f;
            targetPanY = 1.0f;
            targetDistance = 12.0f;
            targetAngleX = 15.0f;
            float objAngle = atan2(state.objectZ, 1.0f) * 180.0f / M_PI;
            targetAngleY = 90.0f + objAngle * 0.3f;
            break;
        }
        case CAM_AUTO_ORBIT: {
            autoOrbitAngle += 0.3f;
            targetAngleY = autoOrbitAngle;
            targetAngleX = 20.0f + sin(autoOrbitAngle * 0.02f) * 10.0f;
            targetDistance = 22.0f + sin(autoOrbitAngle * 0.01f) * 5.0f;
            targetPanX = 0.0f;
            targetPanY = 0.0f;
            break;
        }
        case CAM_FREE:
        default:
            break;
    }
    
    cameraDistance = lerp(cameraDistance, targetDistance, LERP_SPEED);
    cameraAngleX = lerp(cameraAngleX, targetAngleX, LERP_SPEED);
    cameraAngleY = lerp(cameraAngleY, targetAngleY, LERP_SPEED);
    cameraPanX = lerp(cameraPanX, targetPanX, LERP_SPEED);
    cameraPanY = lerp(cameraPanY, targetPanY, LERP_SPEED);
    

    if (cameraShakeIntensity > 0.01f) {
        cameraShakeIntensity *= 0.95f;
    } else {
        cameraShakeIntensity = 0.0f;
    }
    

    if (impactFlashAlpha > 0.01f) {
        impactFlashAlpha *= 0.95f;
    } else {
        impactFlashAlpha = 0.0f;
    }
    
    if (explosionGlowAlpha > 0.01f) {
        explosionGlowAlpha *= 0.96f;
        explosionGlowRadius += 0.08f;
    } else {
        explosionGlowAlpha = 0.0f;
    }
}

void Renderer::updateParticles(float dt) {
    if (barrierParticles.size() < MAX_PARTICLES) {
        for (int i = 0; i < 2; ++i) {
            Particle p;
            float angle = randFloat(0, 2.0f * M_PI);
            float elevation = randFloat(-M_PI/2, M_PI/2);
            float radius = 2.5f;
            
            p.x = radius * cos(elevation) * cos(angle);
            p.y = 1.0f + radius * sin(elevation);
            p.z = radius * cos(elevation) * sin(angle);
            
            p.vx = randFloat(-0.015f, 0.015f);
            p.vy = randFloat(0.01f, 0.04f);
            p.vz = randFloat(-0.015f, 0.015f);
            
            p.maxLife = randFloat(50.0f, 90.0f);
            p.life = p.maxLife;
            p.size = randFloat(0.04f, 0.12f);
            
            p.r = randFloat(0.3f, 0.5f);
            p.g = randFloat(0.7f, 1.0f);
            p.b = 1.0f;
            p.a = 1.0f;
            
            barrierParticles.push_back(p);
        }
    }
    
    for (auto it = barrierParticles.begin(); it != barrierParticles.end();) {
        it->x += it->vx;
        it->y += it->vy;
        it->z += it->vz;
        it->life -= 1.0f;
        it->a = it->life / it->maxLife;
        
        if (it->life <= 0) {
            it = barrierParticles.erase(it);
        } else {
            ++it;
        }
    }
}

void Renderer::updateImpactParticles(float dt) {
    for (auto it = impactParticles.begin(); it != impactParticles.end();) {
        it->x += it->vx;
        it->y += it->vy;
        it->z += it->vz;
        
        it->vy -= it->gravity;
        
        it->vx *= 0.99f;
        it->vy *= 0.99f;
        it->vz *= 0.99f;
        
        it->rotation += it->rotSpeed;
        
        it->life -= 1.0f;
        it->a = std::max(0.0f, it->life / it->maxLife);
        

        if (it->y < 0.1f && it->vy < 0) {
            it->y = 0.1f;
            it->vy *= -0.4f;
            it->vx *= 0.8f;
            it->vz *= 0.8f;
        }
        
        if (it->life <= 0) {
            it = impactParticles.erase(it);
        } else {
            ++it;
        }
    }
}

void Renderer::updateShockwaves(float dt) {
    for (auto it = shockwaves.begin(); it != shockwaves.end();) {
        it->radius += it->speed;
        it->alpha = (1.0f - (it->radius / it->maxRadius)) * 1.5f;
        it->thickness *= 0.995f;
        
        if (it->radius >= it->maxRadius || it->alpha <= 0) {
            it = shockwaves.erase(it);
        } else {
            ++it;
        }
    }
}

void Renderer::updateSparks(float dt) {
    for (auto it = sparks.begin(); it != sparks.end();) {
        it->x += it->vx;
        it->y += it->vy;
        it->z += it->vz;
        
        it->vy -= 0.012f;
        it->vx *= 0.98f;
        it->vz *= 0.98f;
        
        it->life -= 1.0f;
        
        if (it->life <= 0 || it->y < 0) {
            it = sparks.erase(it);
        } else {
            ++it;
        }
    }
}

void Renderer::updateTrail(const GameState &state) {
    TrailPoint tp;
    tp.x = 0.0f;
    tp.y = 1.0f;
    tp.z = state.objectZ;
    tp.alpha = 1.0f;
    
    projectileTrail.insert(projectileTrail.begin(), tp);
    
    while (projectileTrail.size() > MAX_TRAIL_POINTS) {
        projectileTrail.pop_back();
    }
    
    for (size_t i = 0; i < projectileTrail.size(); ++i) {
        projectileTrail[i].alpha = 1.0f - (float)i / MAX_TRAIL_POINTS;
    }
}

void Renderer::updateEnergyRings(float dt) {
    ringSpawnTimer += dt;
    
    if (ringSpawnTimer > 18.0f && energyRings.size() < MAX_RINGS) {
        EnergyRing ring;
        ring.radius = 0.5f;
        ring.alpha = 1.0f;
        ring.speed = randFloat(0.025f, 0.05f);
        energyRings.push_back(ring);
        ringSpawnTimer = 0.0f;
    }
    
    for (auto it = energyRings.begin(); it != energyRings.end();) {
        it->radius += it->speed;
        it->alpha = 1.0f - (it->radius / 4.0f);
        
        if (it->alpha <= 0 || it->radius > 4.0f) {
            it = energyRings.erase(it);
        } else {
            ++it;
        }
    }
}


void Renderer::updateAblation(const GameState &state) {
    float barrierZ = state.gojoZ + 2.5f;
    
    if (!state.isInfinityActive || state.isImpact) {
        projectileHeat = std::max(0.0f, projectileHeat - 0.03f);
        projectileShrink = std::min(1.0f, projectileShrink + 0.01f);
        ablationParticles.clear();
        heatWaves.clear();
        return;
    }
    
    float distance = state.objectZ - state.gojoZ;
    float entryZone = 7.0f;
    float barrierEdge = 3.1f;
    
    if (distance < entryZone && distance > barrierEdge) {
        float proximity = 1.0f - ((distance - barrierEdge) / (entryZone - barrierEdge));
        proximity = std::clamp(proximity, 0.0f, 1.0f);
        
        projectileHeat = lerp(projectileHeat, proximity * 1.5f, 0.04f);
        
        float targetShrink = 1.0f - proximity * 0.2f;
        projectileShrink = lerp(projectileShrink, targetShrink, 0.015f);
        
        ablationSpawnTimer += 1.0f;
        int spawnRate = 4 + (int)(proximity * 6.0f);
        
        if (ablationSpawnTimer > 1.0f && ablationParticles.size() < MAX_ABLATION) {
            float cubeHalf = 0.4f * projectileShrink;
            float frontZ = state.objectZ - cubeHalf;
            
            for (int i = 0; i < spawnRate; ++i) {
                AblationParticle p;
                p.x = randFloat(-cubeHalf, cubeHalf);
                p.y = 1.0f + randFloat(-cubeHalf, cubeHalf);
                p.z = frontZ + randFloat(-0.05f, 0.05f);
                
                float spreadAngle = randFloat(0, 2.0f * M_PI);
                float spreadSpeed = randFloat(0.04f, 0.12f);
                p.vx = cos(spreadAngle) * spreadSpeed;
                p.vy = sin(spreadAngle) * spreadSpeed + randFloat(0.01f, 0.03f);
                p.vz = randFloat(0.05f, 0.15f);
                
                p.maxLife = randFloat(15.0f, 35.0f);
                p.life = p.maxLife;
                p.size = randFloat(0.015f, 0.04f);
                p.drag = 0.96f;
                
                p.r = 1.0f;
                p.g = randFloat(0.35f, 0.65f);
                p.b = randFloat(0.0f, 0.1f);
                p.a = randFloat(0.7f, 1.0f);
                
                ablationParticles.push_back(p);
            }
            ablationSpawnTimer = 0.0f;
        }
    } else {
        projectileHeat = std::max(0.0f, projectileHeat - 0.02f);
        projectileShrink = std::min(1.0f, projectileShrink + 0.008f);
    }
    
    for (auto it = ablationParticles.begin(); it != ablationParticles.end();) {
        it->x += it->vx;
        it->y += it->vy;
        it->z += it->vz;
        
        it->vx *= it->drag;
        it->vy *= it->drag;
        it->vz *= 0.98f;
        
        it->life -= 1.0f;
        it->a = (it->life / it->maxLife);
        it->size *= 0.97f;
        it->g *= 0.98f;
        
        if (it->life <= 0 || it->size < 0.008f || it->z < barrierZ) {
            it = ablationParticles.erase(it);
        } else {
            ++it;
        }
    }
}

void Renderer::updateHeatWaves(float dt) {
    heatWaves.clear();
}

void Renderer::drawAblationParticles() {
    if (ablationParticles.empty()) return;
    
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    for (const auto& p : ablationParticles) {
        glColor4f(p.r, p.g, p.b, p.a);
        glVertex3f(p.x, p.y, p.z);
    }
    glEnd();
    
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (const auto& p : ablationParticles) {
        float trailLen = 0.15f;
        glColor4f(p.r, p.g, p.b, p.a * 0.8f);
        glVertex3f(p.x, p.y, p.z);
        glColor4f(p.r * 0.5f, p.g * 0.3f, 0.0f, 0.0f);
        glVertex3f(p.x - p.vx * trailLen / 0.1f, p.y - p.vy * trailLen / 0.1f, p.z - trailLen);
    }
    glEnd();
    glLineWidth(1.0f);
    
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawAblationTrail(const GameState &state) {
}

void Renderer::drawHeatGlow(const GameState &state) {
}

void Renderer::drawHeatWaves(const GameState &state) {
    if (heatWaves.empty()) return;
    
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    
    for (const auto& hw : heatWaves) {
        float alpha = (hw.life / 30.0f) * hw.intensity * 0.3f;
        
        glPushMatrix();
        glTranslatef(0.0f, 1.0f, hw.z);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        

        glLineWidth(2.0f);
        float radius = (30.0f - hw.life) / 30.0f * 2.0f + 0.5f;
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 32; ++i) {
            float angle = 2.0f * M_PI * i / 32.0f;
            float wave = sin(angle * 4.0f + animTime * 0.2f) * 0.1f;
            float r = radius + wave;
            glColor4f(1.0f, 0.7f, 0.3f, alpha);
            glVertex3f(r * cos(angle), r * sin(angle), 0);
        }
        glEnd();
        
        glPopMatrix();
    }
    
    glLineWidth(1.0f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawFrictionSparks(const GameState &state) {
    if (!state.isInfinityActive || projectileHeat < 0.3f) return;
    
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    

    int sparkCount = (int)(projectileHeat * 15.0f);
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    for (int i = 0; i < sparkCount; ++i) {
        float t = (float)i / sparkCount;
        float angle = t * M_PI * 4.0f + animTime * 0.5f;
        float spread = 0.3f + t * 0.5f;
        
        float x = sin(angle) * spread;
        float y = 1.0f + cos(angle * 1.3f) * spread * 0.5f;
        float z = state.objectZ + t * 2.0f + randFloat(0, 0.5f);
        
        float alpha = (1.0f - t) * projectileHeat;
        glColor4f(1.0f, 0.9f - t * 0.4f, 0.5f - t * 0.4f, alpha);
        glVertex3f(x, y, z);
    }
    glEnd();
    
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawParticles() {
    if (barrierParticles.empty()) return;
    
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    
    glPointSize(4.0f);
    glBegin(GL_POINTS);
    for (const auto& p : barrierParticles) {
        glColor4f(p.r, p.g, p.b, p.a * 0.8f);
        glVertex3f(p.x, p.y, p.z);
    }
    glEnd();
    
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawImpactParticles() {
    if (impactParticles.empty()) return;
    
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    
    for (const auto& p : impactParticles) {
        glPushMatrix();
        glTranslatef(p.x, p.y, p.z);
        glRotatef(p.rotation, 1.0f, 0.5f, 0.3f);
        
        glColor4f(p.r, p.g, p.b, p.a);
        
        float h = p.size;
        glBegin(GL_QUADS);
        glVertex3f(-h, -h, h); glVertex3f(h, -h, h);
        glVertex3f(h, h, h); glVertex3f(-h, h, h);
        glVertex3f(h, -h, -h); glVertex3f(-h, -h, -h);
        glVertex3f(-h, h, -h); glVertex3f(h, h, -h);
        glVertex3f(-h, h, h); glVertex3f(h, h, h);
        glVertex3f(h, h, -h); glVertex3f(-h, h, -h);
        glVertex3f(-h, -h, -h); glVertex3f(h, -h, -h);
        glVertex3f(h, -h, h); glVertex3f(-h, -h, h);
        glVertex3f(h, -h, h); glVertex3f(h, -h, -h);
        glVertex3f(h, h, -h); glVertex3f(h, h, h);
        glVertex3f(-h, -h, -h); glVertex3f(-h, -h, h);
        glVertex3f(-h, h, h); glVertex3f(-h, h, -h);
        glEnd();
        
        glPopMatrix();
    }
    
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawShockwaves() {
    if (shockwaves.empty()) return;
    
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    
    for (const auto& sw : shockwaves) {
        glPushMatrix();
        glTranslatef(0.0f, 1.0f, 1.0f);
        
        float alpha = std::min(sw.alpha, 1.0f);
        
        glLineWidth(std::max(3.0f, sw.thickness * 30.0f));
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 72; ++i) {
            float angle = 2.0f * M_PI * i / 72.0f;
            float x = sw.radius * cos(angle);
            float z = sw.radius * sin(angle);
            
            float pulse = sin(angle * 8.0f + animTime * 0.15f) * 0.2f + 0.8f;
            glColor4f(1.0f, 0.7f * pulse, 0.3f * pulse, alpha * 0.9f);
            glVertex3f(x, 0.0f, z);
        }
        glEnd();
        

        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 72; ++i) {
            float angle = 2.0f * M_PI * i / 72.0f;
            float innerRadius = sw.radius * 0.9f;
            float x = innerRadius * cos(angle);
            float z = innerRadius * sin(angle);
            
            glColor4f(1.0f, 0.95f, 0.8f, alpha * 0.6f);
            glVertex3f(x, 0.0f, z);
        }
        glEnd();
        

        glLineWidth(1.0f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 72; ++i) {
            float angle = 2.0f * M_PI * i / 72.0f;
            float outerRadius = sw.radius * 1.1f;
            float x = outerRadius * cos(angle);
            float z = outerRadius * sin(angle);
            
            glColor4f(1.0f, 0.5f, 0.2f, alpha * 0.3f);
            glVertex3f(x, 0.0f, z);
        }
        glEnd();
        
        glPopMatrix();
    }
    
    glLineWidth(1.0f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawSparks() {
    if (sparks.empty()) return;
    
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    

    glPointSize(4.0f);
    glBegin(GL_POINTS);
    for (const auto& s : sparks) {
        float alpha = std::min(s.life / 40.0f, 1.0f);
        glColor4f(s.r, s.g, s.b, alpha);
        glVertex3f(s.x, s.y, s.z);
    }
    glEnd();
    

    glLineWidth(2.0f);
    glBegin(GL_LINES);
    for (const auto& s : sparks) {
        float alpha = std::min(s.life / 40.0f, 1.0f);
        glColor4f(s.r, s.g, s.b, alpha);
        glVertex3f(s.x, s.y, s.z);
        glColor4f(s.r * 0.5f, s.g * 0.3f, 0.0f, 0.0f);
        glVertex3f(s.x - s.vx * 5.0f, s.y - s.vy * 5.0f, s.z - s.vz * 5.0f);
    }
    glEnd();
    
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawExplosionGlow() {
    if (explosionGlowAlpha <= 0.01f) return;
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDepthMask(GL_FALSE);
    

    float layers[] = {1.0f, 1.8f, 2.8f, 4.0f, 5.0f};
    float alphas[] = {0.7f, 0.5f, 0.3f, 0.15f, 0.05f};
    
    for (int i = 0; i < 5; ++i) {
        float radius = explosionGlowRadius * layers[i];
        float alpha = std::min(explosionGlowAlpha * alphas[i], 1.0f);
        
        float colorProgress = (float)i / 4.0f;
        glColor4f(1.0f, 0.9f - colorProgress * 0.4f, 0.7f - colorProgress * 0.5f, alpha);
        
        glPushMatrix();
        glTranslatef(explosionGlowX, explosionGlowY, explosionGlowZ);
        glutSolidSphere(radius, 20, 20);
        glPopMatrix();
    }
    
    glDepthMask(GL_TRUE);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);
}

void Renderer::drawTrail() {
    if (projectileTrail.size() < 2) return;
    
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    
    glLineWidth(3.0f);
    glBegin(GL_LINE_STRIP);
    for (const auto& tp : projectileTrail) {
        glColor4f(1.0f, 0.5f + tp.alpha * 0.4f, 0.1f, tp.alpha * 0.7f);
        glVertex3f(tp.x, tp.y, tp.z);
    }
    glEnd();
    
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawEnergyRings(const GameState &state) {
    if (!state.isInfinityActive || energyRings.empty()) return;
    
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    
    glLineWidth(2.0f);
    
    for (const auto& ring : energyRings) {
        glPushMatrix();
        glTranslatef(0.0f, 1.0f, state.gojoZ);
        
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 64; ++i) {
            float angle = 2.0f * M_PI * i / 64.0f;
            float x = ring.radius * cos(angle);
            float z = ring.radius * sin(angle);
            
            float pulse = sin(angle * 6.0f + animTime * 0.1f) * 0.3f + 0.7f;
            glColor4f(0.3f * pulse, 0.8f * pulse, 1.0f * pulse, ring.alpha * 0.6f);
            glVertex3f(x, 0.0f, z);
        }
        glEnd();
        
        glPopMatrix();
    }
    
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawGlow(const GameState &state) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDepthMask(GL_FALSE);
    
    float glowLayers[] = {1.3f, 1.6f, 2.0f, 2.4f};
    float alphas[] = {0.15f, 0.1f, 0.06f, 0.03f};
    
    for (int layer = 0; layer < 4; ++layer) {
        glColor4f(0.3f, 0.6f, 1.0f, alphas[layer]);
        
        glPushMatrix();
        glTranslatef(0.0f, 1.0f, state.gojoZ);
        
        float pulse = 1.0f + sin(animTime * 0.08f) * 0.1f;
        float radius = glowLayers[layer] * pulse;
        
        glutSolidSphere(radius, 16, 16);
        glPopMatrix();
    }
    
    glDepthMask(GL_TRUE);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
    glDisable(GL_BLEND);
}

void Renderer::drawAuraRings(const GameState &state) {
    if (!state.isInfinityActive) return;
    
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    
    auraRotation += 0.5f;
    
    for (int ring = 0; ring < 3; ++ring) {
        glPushMatrix();
        glTranslatef(0.0f, 1.0f, state.gojoZ);
        glRotatef(auraRotation * (ring % 2 == 0 ? 1 : -1) + ring * 60, 0.0f, 1.0f, 0.0f);
        glRotatef(30.0f + ring * 20.0f, 1.0f, 0.0f, 0.0f);
        
        float radius = 2.8f + ring * 0.3f;
        float alpha = 0.4f - ring * 0.1f;
        
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 6; ++i) {
            float angle = M_PI / 3.0f * i;
            float x = radius * cos(angle);
            float y = radius * sin(angle);
            
            glColor4f(0.4f, 0.9f, 1.0f, alpha);
            glVertex3f(x, y, 0.0f);
        }
        glEnd();
        
        glPopMatrix();
    }
    
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawImpactFlash() {
    if (impactFlashAlpha <= 0.01f) return;
    
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, windowWidth, 0, windowHeight);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    
    float alpha = std::min(impactFlashAlpha, 1.0f);
    

    glColor4f(impactFlashR, impactFlashG, impactFlashB, alpha * 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0);
    glVertex2f(windowWidth, 0);
    glVertex2f(windowWidth, windowHeight);
    glVertex2f(0, windowHeight);
    glEnd();
    

    float cx = windowWidth / 2.0f;
    float cy = windowHeight / 2.0f;
    float flashSize = std::max(windowWidth, windowHeight) * 1.2f;
    
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 1.0f, 1.0f, alpha);
    glVertex2f(cx, cy);
    glColor4f(impactFlashR, impactFlashG * 0.5f, 0.0f, 0.0f);
    for (int i = 0; i <= 36; ++i) {
        float angle = 2.0f * M_PI * i / 36.0f;
        glVertex2f(cx + flashSize * cos(angle), cy + flashSize * sin(angle));
    }
    glEnd();
    
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void Renderer::setupLights() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_LIGHT2);
    
    GLfloat light0_pos[] = { 5.0f, 12.0f, 8.0f, 0.0f };
    GLfloat light0_diff[] = { 1.0f, 0.98f, 0.95f, 1.0f };
    GLfloat light0_spec[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, light0_pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_diff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0_spec);
    
    GLfloat light1_pos[] = { -8.0f, 6.0f, -5.0f, 0.0f };
    GLfloat light1_diff[] = { 0.3f, 0.4f, 0.6f, 1.0f };
    glLightfv(GL_LIGHT1, GL_POSITION, light1_pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_diff);
    
    GLfloat light2_pos[] = { 0.0f, 3.0f, -10.0f, 0.0f };
    GLfloat light2_diff[] = { 0.4f, 0.5f, 0.7f, 1.0f };
    glLightfv(GL_LIGHT2, GL_POSITION, light2_pos);
    glLightfv(GL_LIGHT2, GL_DIFFUSE, light2_diff);
    
    GLfloat ambient[] = { 0.15f, 0.15f, 0.2f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);
}

void Renderer::resize(int w, int h) {
    windowWidth = w;
    windowHeight = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, (double)w / (double)h, 1.0, 200.0);
    glMatrixMode(GL_MODELVIEW);
}

void Renderer::renderBitmapString(float x, float y, void *font, const char *string) {
    const char *c;
    glRasterPos2f(x, y);
    for (c = string; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }
}

void Renderer::renderHud(const GameState &state) {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, windowWidth, 0, windowHeight);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);

    int startX = 20;
    int startY = 200;
    int lineHeight = 22;
    
    glColor3f(0.7f, 0.7f, 0.8f);
    std::string camModeStr = "Camera: ";
    switch (cameraMode) {
        case CAM_FREE: camModeStr += "FREE [1]"; break;
        case CAM_FOLLOW: camModeStr += "FOLLOW [2]"; break;
        case CAM_AUTO_ORBIT: camModeStr += "AUTO-ORBIT [3]"; break;
    }
    renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, camModeStr.c_str());
    startY -= lineHeight;
    
    std::stringstream ssState;
    ssState << "Infinity Status: " << (state.isInfinityActive ? "[ AKTIF ]" : "[ NON-AKTIF ]");
    if (state.isInfinityActive) glColor3f(0.4f, 1.0f, 0.8f); else glColor3f(0.5f, 0.5f, 0.5f);
    renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, ssState.str().c_str());
    startY -= lineHeight;

    glColor3f(1.0f, 1.0f, 1.0f);
    
    float dist = state.objectZ - state.gojoZ;
    std::stringstream ssDist;
    ssDist << "Jarak Total: " << std::fixed << std::setprecision(5) << dist << " unit";
    renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, ssDist.str().c_str());
    startY -= lineHeight;

    if (state.isInfinityActive) {
        float gap = dist - 3.1f;
        if (gap < 0) gap = 0;
        
        std::stringstream ssGap;
        ssGap << "Sisa Jarak (Limit -> 0): " << std::scientific << std::setprecision(5) << gap;
        renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, ssGap.str().c_str());
        startY -= lineHeight;

        std::stringstream ssVel;
        ssVel << "Kecepatan (v = d/2): " << std::scientific << std::setprecision(5) << state.currentVelocity;
        renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, ssVel.str().c_str());
        startY -= lineHeight;
        
        std::stringstream ssSteps;
        ssSteps << "Iterasi / Steps: " << state.zenoSteps;
        renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, ssSteps.str().c_str());
        startY -= lineHeight;
    }

    if (state.isImpact) {
        float flash = sin(animTime * 0.3f) * 0.3f + 0.7f;
        glColor3f(1.0f * flash, 0.2f * flash, 0.2f * flash);
        renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_18, "!! IMPACT DETECTED !!");
    }
    
    int helpX = windowWidth - 200;
    int helpY = windowHeight - 30;
    glColor3f(0.5f, 0.5f, 0.6f);
    renderBitmapString(helpX, helpY, GLUT_BITMAP_HELVETICA_10, "SPACE: Toggle Infinity");
    helpY -= 15;
    renderBitmapString(helpX, helpY, GLUT_BITMAP_HELVETICA_10, "R: Reset | C: Reset Camera");
    helpY -= 15;
    renderBitmapString(helpX, helpY, GLUT_BITMAP_HELVETICA_10, "1/2/3: Camera Mode");

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void Renderer::drawTexturedSphere(float radius, int slices, int stacks) {
    const float stackInv = 1.0f / stacks;
    const float sliceInv = 1.0f / slices;
    
    for (int i = 0; i < stacks; ++i) {
        const float lat0 = M_PI * (-0.5f + i * stackInv);
        const float lat1 = M_PI * (-0.5f + (i + 1) * stackInv);
        const float y0 = std::sin(lat0), y1 = std::sin(lat1);
        const float r0 = std::cos(lat0), r1 = std::cos(lat1);

        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices; ++j) {
            const float lng = 2.0f * M_PI * j * sliceInv;
            const float x = std::cos(lng), z = std::sin(lng);

            float s = (float)j / slices;
            float t0 = (float)i / stacks;
            float t1 = (float)(i + 1) / stacks;

            glTexCoord2f(s, t1);
            glNormal3f(x * r1, y1, z * r1);
            glVertex3f(radius * x * r1, radius * y1, radius * z * r1);

            glTexCoord2f(s, t0);
            glNormal3f(x * r0, y0, z * r0);
            glVertex3f(radius * x * r0, radius * y0, radius * z * r0);
        }
        glEnd();
    }
}

void Renderer::drawTexturedCube(float size) {
    float h = size / 2.0f;
    
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glNormal3f(0, 0, 1); glVertex3f(-h, -h, h);
    glTexCoord2f(1, 0); glVertex3f(h, -h, h);
    glTexCoord2f(1, 1); glVertex3f(h, h, h);
    glTexCoord2f(0, 1); glVertex3f(-h, h, h);
    
    glTexCoord2f(0, 0); glNormal3f(0, 0, -1); glVertex3f(h, -h, -h);
    glTexCoord2f(1, 0); glVertex3f(-h, -h, -h);
    glTexCoord2f(1, 1); glVertex3f(-h, h, -h);
    glTexCoord2f(0, 1); glVertex3f(h, h, -h);
    
    glTexCoord2f(0, 0); glNormal3f(0, 1, 0); glVertex3f(-h, h, h);
    glTexCoord2f(1, 0); glVertex3f(h, h, h);
    glTexCoord2f(1, 1); glVertex3f(h, h, -h);
    glTexCoord2f(0, 1); glVertex3f(-h, h, -h);
    
    glTexCoord2f(0, 0); glNormal3f(0, -1, 0); glVertex3f(-h, -h, -h);
    glTexCoord2f(1, 0); glVertex3f(h, -h, -h);
    glTexCoord2f(1, 1); glVertex3f(h, -h, h);
    glTexCoord2f(0, 1); glVertex3f(-h, -h, h);
    
    glTexCoord2f(0, 0); glNormal3f(1, 0, 0); glVertex3f(h, -h, h);
    glTexCoord2f(1, 0); glVertex3f(h, -h, -h);
    glTexCoord2f(1, 1); glVertex3f(h, h, -h);
    glTexCoord2f(0, 1); glVertex3f(h, h, h);
    
    glTexCoord2f(0, 0); glNormal3f(-1, 0, 0); glVertex3f(-h, -h, -h);
    glTexCoord2f(1, 0); glVertex3f(-h, -h, h);
    glTexCoord2f(1, 1); glVertex3f(-h, h, h);
    glTexCoord2f(0, 1); glVertex3f(-h, h, -h);
    glEnd();
}

void Renderer::drawGrid() {
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    
    glBegin(GL_LINES);
    for(float i = -20; i <= 20; i += 2.0f) {
        float alpha = 1.0f - std::abs(i) / 25.0f;
        glColor4f(0.15f, 0.18f, 0.25f, alpha);
        glVertex3f(i, 0, -20); glVertex3f(i, 0, 20);
        glVertex3f(-20, 0, i); glVertex3f(20, 0, i);
    }
    glEnd();
    
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glColor3f(0.3f, 0.35f, 0.45f);
    glVertex3f(0, 0, -20); glVertex3f(0, 0, 20);
    glVertex3f(-20, 0, 0); glVertex3f(20, 0, 0);
    glEnd();
    glLineWidth(1.0f);
    
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

void Renderer::drawGojoBody(const GameState &state) {
    glEnable(GL_TEXTURE_2D);
    
    glBindTexture(GL_TEXTURE_2D, textureGojo);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, state.gojoZ);
    
    static float gojoRot = 0;
    gojoRot += 0.5f;
    glRotatef(gojoRot, 0.0f, 1.0f, 0.3f);
    
    drawTexturedSphere(1.0f, 32, 32);
    glPopMatrix();
}

void Renderer::drawBarrier(const GameState &state) {
    if (!state.isInfinityActive) return;

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    glDepthMask(GL_FALSE);
    
    glBindTexture(GL_TEXTURE_2D, textureBarrier);
    
    float pulse = 0.4f + sin(animTime * 0.06f) * 0.1f;
    glColor4f(1.0f, 1.0f, 1.0f, pulse);
    
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, state.gojoZ);
    
    static float barrierRot = 0;
    barrierRot += 0.7f;
    glRotatef(barrierRot, 0.0f, 1.0f, 0.0f);
    
    drawTexturedSphere(2.5f, 48, 48);
    glPopMatrix();
    
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Renderer::drawProjectile(const GameState &state) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureProjectile);
    
    if (state.isImpact) {
        float flash = sin(animTime * 0.4f) * 0.3f + 0.7f;
        glColor3f(1.0f, 0.3f * flash, 0.15f * flash);
    } else if (projectileHeat > 0.1f) {
        float heat = std::min(projectileHeat, 1.0f);
        glColor3f(1.0f, 1.0f - heat * 0.3f, 1.0f - heat * 0.6f);
    } else {
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, state.objectZ);
    
    glScalef(projectileShrink, projectileShrink, projectileShrink);
    
    static float rot = 0;
    rot += 3.0f + projectileHeat * 2.0f;  
    float wobble = sin(animTime * 0.1f) * 5.0f;
    glRotatef(rot, 1.0f, 1.0f + wobble * 0.01f, 1.0f);
    
    drawTexturedCube(0.8f);
    glPopMatrix();
}

void Renderer::draw(const GameState &state) {
    animTime += 1.0f;
    
    updateCamera(state);
    updateParticles(1.0f);
    updateTrail(state);
    updateImpactParticles(1.0f);
    updateShockwaves(1.0f);
    updateSparks(1.0f);
    updateAblation(state);  
    updateHeatWaves(1.0f);
    if (state.isInfinityActive) {
        updateEnergyRings(1.0f);
    }
    
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float shakeX = randFloat(-1.0f, 1.0f) * cameraShakeIntensity;
    float shakeY = randFloat(-1.0f, 1.0f) * cameraShakeIntensity;

    float radX = cameraAngleX * M_PI / 180.0f;
    float radY = cameraAngleY * M_PI / 180.0f;
    
    float offsetX = cameraDistance * cos(radX) * sin(radY);
    float offsetY = cameraDistance * sin(radX);
    float offsetZ = cameraDistance * cos(radX) * cos(radY);
    
    float eyeX = cameraPanX + offsetX + shakeX;
    float eyeY = cameraPanY + offsetY + shakeY;
    float eyeZ = offsetZ;
    
    gluLookAt(eyeX, eyeY, eyeZ,
              cameraPanX + shakeX * 0.5f, cameraPanY + shakeY * 0.5f, 0.0f,
              0.0f, 1.0f, 0.0f);

    drawGrid();
    drawGlow(state);
    drawGojoBody(state);
    

    drawHeatGlow(state);
    drawProjectile(state);
    drawAblationTrail(state);
    drawAblationParticles();
    drawHeatWaves(state);
    drawFrictionSparks(state);
    
    drawTrail();
    drawBarrier(state);
    drawParticles();
    drawEnergyRings(state);
    drawAuraRings(state);
    

    drawExplosionGlow();
    drawImpactParticles();
    drawShockwaves();
    drawSparks();
    

    drawImpactFlash();
    
    renderHud(state);

    glutSwapBuffers();
}