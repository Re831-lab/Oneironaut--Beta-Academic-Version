// ============================================================================
//  ONEIRONAUT v0.7 - shared declarations (constants, structs, externs, prototypes)
// ============================================================================
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <GL/glew.h>
#include <GL/freeglut.h>
#include <GL/glu.h>
#include <IL/il.h>
#include <IL/ilu.h>
#include <IL/ilut.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <utility>

// 0 = emulate key-up inside update() (course-safe, default)
// 1 = use glutKeyboardUpFunc + glutIgnoreKeyRepeat (smoother walking; ask the instructor first)
#define USE_KEYUP 0

const float PI       = 3.14159265f;
const float CELL     = 2.0f;
const float WALL_H   = 4.6f;
const float EYE_H    = 1.3f;
const float PLAYER_R = 0.35f;
const float WALK     = 3.4f;
const float RUN      = 5.2f;
const float SENS     = 0.12f;
const int   NEAR_LIGHTS = 7;      // GL_LIGHT0..6 = nearest lamps, GL_LIGHT7 = player glow

struct LightDef { float x, z; bool gate; };

struct Level {
    const char* name;
    const char* owner;
    const char* fragment;
    const char* thought;
    const char* whisper;
    const char* outro;
    int   w, h; unsigned seed; int loops;
    float sky[3], wallTint[3], floorTint[3], lightCol[3];
    float drain;
    bool  cycleColors;
    bool  storm;
    int   decor;
    const char* wallTex;
    const char* floorTex;
};

enum State { ST_TITLE, ST_INTRO, ST_PLAYING, ST_FADE_OUT, ST_LOST, ST_WON };

struct Mesh { GLuint vbo; int count; std::vector<float> data; Mesh() : vbo(0), count(0) {} };

// ---- globals (defined in game.cpp) ----
extern std::vector<Level> levels;
extern int   curLevel;
extern State state;
extern bool  paused;

extern int W, H;
extern std::vector<char> walls;
extern std::vector<int>  visits;
extern std::vector<char> known;
extern std::vector<LightDef> lights;
extern float gateX, gateZ;

extern float px, pz, vx, vz;
extern float yaw, pitch;
extern float dirX, dirY, dirZ;
extern float bobPhase, speedNow;
extern int   curCX, curCZ;
extern bool  keys[256];
extern int   lastKeyT[256];

extern float breath;
extern float levelTime, totalTime, introT, fadeA;
extern float damageFlash, msgTimer, lightning, lightningTimer;
extern float hintTimer;
extern bool  revealAll;
extern int   revisits;

extern int  winW, winH, centerX, centerY;
extern bool mouseReady, fullscreen;
extern int  savedX, savedY, savedW, savedH;
extern int  lastT;

extern Mesh mFloor, mWall, mCloudCeil, mDecor;
extern Mesh mGate[3];                 // one VBO per gate ring (fixes the 9-ring bug)
extern GLuint texWall, texFloor;
extern unsigned rngState;

// ---- game.cpp : small helpers ----
void  setc(float* a, float r, float g, float b);
float clamp01(float v);
void  colA(float r, float g, float b, float a, float bgR = 0.05f, float bgG = 0.05f, float bgB = 0.10f);
void  hsv2rgb(float h, float s, float v, float* o);
unsigned rnd();
float rndf();
bool  isWall(int cx, int cz);

// ---- levels.cpp ----
std::vector<std::string> genMaze(int w, int h, unsigned seed, int loops);
void initLevels();

// ---- texture.cpp ----
GLuint loadTexture(const char* filename);
void   buildTextures(const Level& L);

// ---- world.cpp ----
void vert(Mesh& m, float x, float y, float z, float nx, float ny, float nz, float u, float v);
void patch(Mesh& m, float ox, float oy, float oz, float ux, float uy, float uz,
           float vx, float vy, float vz, float nx, float ny, float nz, int n);
void puff(Mesh& m, float x, float y, float z, float r, float sx, float sy, float sz);
void makeTorus(Mesh& m, float R, float r, int seg, int ring);
void meshUpload(Mesh& m);
void meshDraw(const Mesh& m, bool textured);
void buildWorld();
void loadLevel(int idx);
bool blocked(float x, float z);
void markKnown(int cx, int cz);

// ---- player.cpp ----
void updateDirection();
void movePlayer(float dt);
void update(float dt);
void toggleFullscreen();
void keyDown(unsigned char k, int, int);
void keyUp(unsigned char k, int, int);
void mouseLook(int x, int y);

// ---- render.cpp ----
void setupLights();
void drawGate();
void box(float sx, float sy, float sz);
void drawArm();
void display();

// ---- hud.cpp ----
void rect(float x, float y, float w, float h);
void text(float x, float y, const char* s, void* font = GLUT_BITMAP_HELVETICA_18);
void textC(float y, const char* s, void* font = GLUT_BITMAP_HELVETICA_18);
void beginHUD();
void endHUD();
void vignette(float a);
void drawMap();
void drawHUD();