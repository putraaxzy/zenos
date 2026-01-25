#include "renderer.h"
#include <GL/glut.h>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void Renderer::init() {
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_TEXTURE_2D);
    setupLights();
    generateTextures();
    resetCamera();
}

// bikin texture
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
            
            // wave effect
            float wave = sin(dist * 20.0f) * 0.5f + 0.5f;
            float glow = exp(-dist * 2.0f);
            
            texData[idx + 0] = (unsigned char)(30 + wave * 50 * glow);
            texData[idx + 1] = (unsigned char)(100 + wave * 100 * glow);
            texData[idx + 2] = (unsigned char)(200 + wave * 55 * glow);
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
            
            // ripple pattern
            float ripple = sin(dist * 30.0f) * 0.5f + 0.5f;
            float hex = sin(fx * 15.0f) * sin(fy * 15.0f) * 0.3f + 0.7f;
            float intensity = ripple * hex;
            
            texData[idx + 0] = (unsigned char)(50 * intensity);
            texData[idx + 1] = (unsigned char)(220 * intensity);
            texData[idx + 2] = (unsigned char)(255 * intensity);
            texData[idx + 3] = (unsigned char)(180 * intensity);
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
            const float noise = (std::rand() % 100) * 0.003f;
            const float fx = x * TEX_SIZE_INV;
            const float fy = y * TEX_SIZE_INV;
            const float fire = std::sin(fx * 10.0f + fy * 8.0f) * 0.5f + 0.5f;
            const float intensity = std::fmin(fire + noise, 1.0f);
            
            texData[idx + 0] = (unsigned char)(255 * intensity);
            texData[idx + 1] = (unsigned char)(80 * intensity + 50);
            texData[idx + 2] = (unsigned char)(20 * intensity);
            texData[idx + 3] = 255;
        }
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, TEX_SIZE, TEX_SIZE, 0, GL_RGBA, GL_UNSIGNED_BYTE, texData);
    
    delete[] texData;
}

void Renderer::zoom(float delta) {
    cameraDistance = std::clamp(cameraDistance - delta * 2.0f, 1.0f, 1000.0f);
}

void Renderer::rotate(float dx, float dy) {
    cameraAngleY += dx * 0.5f;
    cameraAngleX = std::clamp(cameraAngleX + dy * 0.5f, -89.0f, 89.0f);
}

void Renderer::pan(float dx, float dy) {
    cameraPanX -= dx * 0.05f;
    cameraPanY += dy * 0.05f;
}

void Renderer::resetCamera() {
    cameraDistance = 20.0f;
    cameraAngleX = 30.0f;
    cameraAngleY = 45.0f;
    cameraPanX = 0.0f;
    cameraPanY = 0.0f;
}

void Renderer::setupLights() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    
    // main light
    GLfloat light0_pos[] = { 5.0f, 10.0f, 5.0f, 0.0f };
    GLfloat light0_diff[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, light0_pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_diff);
    
    // fill light
    GLfloat light1_pos[] = { -5.0f, 5.0f, -5.0f, 0.0f };
    GLfloat light1_diff[] = { 0.3f, 0.4f, 0.6f, 1.0f };
    glLightfv(GL_LIGHT1, GL_POSITION, light1_pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_diff);
    
    // ambient
    GLfloat ambient[] = { 0.2f, 0.2f, 0.3f, 1.0f };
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

// render text
void Renderer::renderBitmapString(float x, float y, void *font, const char *string) {
    const char *c;
    glRasterPos2f(x, y);
    for (c = string; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }
}

// hud 2d
void Renderer::renderHud(const GameState &state) {
    // switch ke ortho 2d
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

    // status monitor di kiri bawah
    int startX = 20;
    int startY = 160;
    int lineHeight = 20;
    
    glColor3f(1.0f, 1.0f, 1.0f); // White Text
    
    // infinity status
    std::stringstream ssState;
    ssState << "Infinity Status: " << (state.isInfinityActive ? "[ AKTIF ]" : "[ NON-AKTIF ]");
    if (state.isInfinityActive) glColor3f(0.5f, 1.0f, 0.5f); else glColor3f(0.5f, 0.5f, 0.5f);
    renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, ssState.str().c_str());
    startY -= lineHeight;

    glColor3f(1.0f, 1.0f, 1.0f);
    
    // jarak total
    float dist = state.objectZ - state.gojoZ;
    std::stringstream ssDist;
    ssDist << "Jarak Total: " << std::fixed << std::setprecision(5) << dist << " unit";
    renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_12, ssDist.str().c_str());
    startY -= lineHeight;

    if (state.isInfinityActive) {
        // info zeno
        float gap = dist - 3.1f; // Estimasi visual barrier + radius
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
        glColor3f(1.0f, 0.3f, 0.3f);
        renderBitmapString(startX, startY, GLUT_BITMAP_HELVETICA_18, "IMPACT DETECTED!");
    }

    // restore
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

// sphere manual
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

// cube manual
void Renderer::drawTexturedCube(float size) {
    float h = size / 2.0f;
    
    glBegin(GL_QUADS);
    // Front
    glTexCoord2f(0, 0); glNormal3f(0, 0, 1); glVertex3f(-h, -h, h);
    glTexCoord2f(1, 0); glVertex3f(h, -h, h);
    glTexCoord2f(1, 1); glVertex3f(h, h, h);
    glTexCoord2f(0, 1); glVertex3f(-h, h, h);
    // Back
    glTexCoord2f(0, 0); glNormal3f(0, 0, -1); glVertex3f(h, -h, -h);
    glTexCoord2f(1, 0); glVertex3f(-h, -h, -h);
    glTexCoord2f(1, 1); glVertex3f(-h, h, -h);
    glTexCoord2f(0, 1); glVertex3f(h, h, -h);
    // Top
    glTexCoord2f(0, 0); glNormal3f(0, 1, 0); glVertex3f(-h, h, h);
    glTexCoord2f(1, 0); glVertex3f(h, h, h);
    glTexCoord2f(1, 1); glVertex3f(h, h, -h);
    glTexCoord2f(0, 1); glVertex3f(-h, h, -h);
    // Bottom
    glTexCoord2f(0, 0); glNormal3f(0, -1, 0); glVertex3f(-h, -h, -h);
    glTexCoord2f(1, 0); glVertex3f(h, -h, -h);
    glTexCoord2f(1, 1); glVertex3f(h, -h, h);
    glTexCoord2f(0, 1); glVertex3f(-h, -h, h);
    // Right
    glTexCoord2f(0, 0); glNormal3f(1, 0, 0); glVertex3f(h, -h, h);
    glTexCoord2f(1, 0); glVertex3f(h, -h, -h);
    glTexCoord2f(1, 1); glVertex3f(h, h, -h);
    glTexCoord2f(0, 1); glVertex3f(h, h, h);
    // Left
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
    glColor3f(0.2f, 0.25f, 0.3f);
    for(float i = -20; i <= 20; i+=2.0f) {
        glVertex3f(i, 0, -20); glVertex3f(i, 0, 20);
        glVertex3f(-20, 0, i); glVertex3f(20, 0, i);
    }
    glEnd();
    glEnable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
}

// gojo body (opaque)
void Renderer::drawGojoBody(const GameState &state) {
    glEnable(GL_TEXTURE_2D);
    
    // body textured
    glBindTexture(GL_TEXTURE_2D, textureGojo);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, state.gojoZ);
    
    // rotasi biar keliatan
    static float gojoRot = 0;
    gojoRot += 0.3f;
    glRotatef(gojoRot, 0.0f, 1.0f, 0.3f);
    
    drawTexturedSphere(1.0f, 32, 32);
    glPopMatrix();
}

// barrier (transparent, render last)
void Renderer::drawBarrier(const GameState &state) {
    if (!state.isInfinityActive) return;

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // matiin depth write biar transparan bener
    glDepthMask(GL_FALSE);
    
    glBindTexture(GL_TEXTURE_2D, textureBarrier);
    glColor4f(1.0f, 1.0f, 1.0f, 0.4f);
    
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, state.gojoZ);
    
    // rotasi
    static float barrierRot = 0;
    barrierRot += 0.5f;
    glRotatef(barrierRot, 0.0f, 1.0f, 0.0f);
    
    drawTexturedSphere(2.5f, 40, 40);
    glPopMatrix();
    
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// projectile cube
void Renderer::drawProjectile(const GameState &state) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, textureProjectile);
    
    if (state.isImpact) {
        glColor3f(1.0f, 0.3f, 0.3f); // merah
    } else {
        glColor3f(1.0f, 1.0f, 1.0f);
    }
    
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, state.objectZ);
    
    // spin
    static float rot = 0;
    rot += 2.0f;
    glRotatef(rot, 1.0f, 1.0f, 1.0f);
    
    drawTexturedCube(0.8f);
    glPopMatrix();
}

void Renderer::draw(const GameState &state) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // hitung posisi kamera (spherical coords)
    float radX = cameraAngleX * M_PI / 180.0f;
    float radY = cameraAngleY * M_PI / 180.0f;
    
    // offset dari pivot
    float offsetX = cameraDistance * cos(radX) * sin(radY);
    float offsetY = cameraDistance * sin(radX);
    float offsetZ = cameraDistance * cos(radX) * cos(radY);
    
    float eyeX = cameraPanX + offsetX;
    float eyeY = cameraPanY + offsetY;
    float eyeZ = offsetZ;
    
    // set kamera
    gluLookAt(eyeX, eyeY, eyeZ,
              cameraPanX, cameraPanY, 0.0f,
              0.0f, 1.0f, 0.0f);

    drawGrid();
    
    // opaque dulu
    drawGojoBody(state);
    drawProjectile(state);
    
    // transparent terakhir
    drawBarrier(state);

    // hud
    renderHud(state);



    glutSwapBuffers();
}