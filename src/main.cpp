// main.cpp - window setup, GLUT callbacks, main loop
//   Controls: W A S D move | SPACE run | Mouse look
//             P pause | R restart dream | F fullscreen | ESC quit
#include "game.h"
#include "model.h"

static void reshape(int w, int h) {
    if (h == 0) h = 1;
    winW = w; winH = h; centerX = w / 2; centerY = h / 2;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(70.0, (double)w / h, 0.08, 80.0);
    glMatrixMode(GL_MODELVIEW);
    mouseReady = false;
}

static void tick(int) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - lastT) / 1000.0f; lastT = now;
    if (dt > 0.05f) dt = 0.05f;
    if (!paused) update(dt);
    glutPostRedisplay();
    glutTimerFunc(16, tick, 0);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(winW, winH);
    glutInitWindowPosition(savedX, savedY);
    glutCreateWindow("Oneironaut");

    GLenum err = glewInit();
    if (GLEW_OK != err) { std::fprintf(stderr, "Error: %s\n", glewGetErrorString(err)); return -1; }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    ilInit(); iluInit(); ilutInit(); ilutRenderer(ILUT_OPENGL);
    loadModelToMeshEntry(mArm, "models/Hands.obj");
    initLevels();
    loadLevel(0);
    state = ST_TITLE;

    glutSetCursor(GLUT_CURSOR_NONE);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyDown);
    glutIgnoreKeyRepeat(1);
    glutKeyboardUpFunc(keyUp);
    glutPassiveMotionFunc(mouseLook);
    glutMotionFunc(mouseLook);
    lastT = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, tick, 0);
    glutMainLoop();
    return 0;
}