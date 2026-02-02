#include <GL/glut.h>
#include "physics.h"
#include "renderer.h"

// global
Physics physicsEngine;
Renderer renderer;
GameState currentState;

// untuk trigger impact effects
bool prevImpactState = false;

// mouse
int lastMouseX = 0, lastMouseY = 0;
bool isLeftButtonDown = false;
bool isRightButtonDown = false;

// update loop ~60fps
void updateCallback(int value) {
    physicsEngine.update(currentState);
    
    // Check for impact transition to trigger effects
    if (currentState.isImpact && !prevImpactState) {
        // Trigger all impact effects
        renderer.triggerImpactFlash();
        renderer.triggerCameraShake(3.0f);
        renderer.triggerExplosion(0.0f, 1.0f, currentState.objectZ);
        renderer.triggerShockwave(0.0f, 1.0f, currentState.objectZ);
    }
    prevImpactState = currentState.isImpact;
    
    glutPostRedisplay();
    glutTimerFunc(16, updateCallback, 0);
}

// render
void displayCallback() {
    renderer.draw(currentState);
}

void resizeCallback(int w, int h) {
    renderer.resize(w, h);
}

// keyboard input
void keyboardCallback(unsigned char key, int x, int y) {
    switch(key) {
        case 32: // SPACE
            currentState.isInfinityActive = !currentState.isInfinityActive;
            break;
        case 'r':
        case 'R':
            physicsEngine.reset(currentState);
            prevImpactState = false;
            break;
        case 'c':
        case 'C':
            renderer.resetCamera();
            break;
        case '1':
            renderer.setCameraMode(CAM_FREE);
            break;
        case '2':
            renderer.setCameraMode(CAM_FOLLOW);
            break;
        case '3':
            renderer.setCameraMode(CAM_AUTO_ORBIT);
            break;
        case 'p':
        case 'P':
            currentState.isPaused = !currentState.isPaused;
            break;
        case 27: // ESC
            exit(0);
            break;
    }
}

// arrow keys
void specialKeyboardCallback(int key, int x, int y) {
    constexpr float PAN_SPEED = 10.0f;
    switch(key) {
        case GLUT_KEY_LEFT:  renderer.pan(PAN_SPEED, 0.0f); break;
        case GLUT_KEY_RIGHT: renderer.pan(-PAN_SPEED, 0.0f); break;
        case GLUT_KEY_UP:    renderer.pan(0.0f, -PAN_SPEED); break;
        case GLUT_KEY_DOWN:  renderer.pan(0.0f, PAN_SPEED); break;
        default: return;
    }
    glutPostRedisplay();
}

void mouseButtonCallback(int button, int state, int x, int y) {
    lastMouseX = x;
    lastMouseY = y;
    
    if (button == GLUT_LEFT_BUTTON) {
        isLeftButtonDown = (state == GLUT_DOWN);
    }
    if (button == GLUT_RIGHT_BUTTON) {
        isRightButtonDown = (state == GLUT_DOWN);
    }
    
    // scroll = zoom
    if (button == 3 && state == GLUT_DOWN) {
        renderer.zoom(1.0f);
        glutPostRedisplay();
    }
    if (button == 4 && state == GLUT_DOWN) {
        renderer.zoom(-1.0f);
        glutPostRedisplay();
    }
}

void mouseMotionCallback(int x, int y) {
    int dx = x - lastMouseX;
    int dy = y - lastMouseY;
    
    if (isLeftButtonDown) {
        // kiri = rotasi
        renderer.rotate((float)dx, (float)dy);
    }
    if (isRightButtonDown) {
        // kanan = pan
        renderer.pan((float)dx, (float)dy);
    }
    
    lastMouseX = x;
    lastMouseY = y;
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    // setup window
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_ALPHA);
    glutInitWindowSize(1280, 720);
    glutCreateWindow("Zeno's Paradox - Infinity Visualization");

    // init opengl
    renderer.init();

    // callbacks
    glutDisplayFunc(displayCallback);
    glutReshapeFunc(resizeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutSpecialFunc(specialKeyboardCallback);
    glutMouseFunc(mouseButtonCallback);
    glutMotionFunc(mouseMotionCallback);
    glutTimerFunc(16, updateCallback, 0);

    // go
    physicsEngine.reset(currentState);
    glutMainLoop();
    return 0;
}