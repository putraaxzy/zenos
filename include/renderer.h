#ifndef RENDERER_H
#define RENDERER_H

#include "physics.h" // butuh GameState
#include <GL/gl.h>

class Renderer {
public:
    void init();
    void draw(const GameState &state);
    void resize(int w, int h);
    
    // kontrol kamera
    void zoom(float delta);
    void rotate(float dx, float dy);
    void pan(float dx, float dy);
    void resetCamera();
    
private:
    void setupLights();
    void generateTextures();
    void drawGrid();
    void drawGojoBody(const GameState &state);
    void drawBarrier(const GameState &state);
    void drawProjectile(const GameState &state);
    
    // hud
    void renderHud(const GameState &state);
    void renderBitmapString(float x, float y, void *font, const char *string);
    
    int windowWidth = 1024;
    int windowHeight = 768;
    void drawTexturedSphere(float radius, int slices, int stacks);
    void drawTexturedCube(float size);
    
    // state kamera
    float cameraDistance = 20.0f;
    float cameraAngleX = 30.0f;
    float cameraAngleY = 45.0f;
    float cameraPanX = 0.0f;
    float cameraPanY = 0.0f;
    
    // textures
    GLuint textureGojo;
    GLuint textureBarrier;
    GLuint textureProjectile;
};

#endif