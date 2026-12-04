// game.cpp - global state definitions + tiny helpers
#include "game.h"

std::vector<Level> levels;
int   curLevel = 0;
State state = ST_TITLE;
bool  paused = false;

int W = 0, H = 0;
std::vector<char> walls;
std::vector<int>  visits;
std::vector<char> known;
std::vector<LightDef> lights;
float gateX = 0, gateZ = 0;

float px = 0, pz = 0, vx = 0, vz = 0;
float yaw = -90.0f, pitch = 0.0f;
float dirX = 0, dirY = 0, dirZ = -1;
float bobPhase = 0, speedNow = 0;
int   curCX = -1, curCZ = -1;
bool  keys[256] = { false };
int   lastKeyT[256] = { 0 };

float breath = 1.0f;
float levelTime = 0, totalTime = 0, introT = 0, fadeA = 0;
float damageFlash = 0, msgTimer = 0, lightning = 0, lightningTimer = 3.0f;
float hintTimer = 0;
bool  revealAll = false;
int   revisits = 0;

int  winW = 960, winH = 600, centerX = 480, centerY = 300;
bool mouseReady = false, fullscreen = false;
int  savedX = 60, savedY = 40, savedW = 960, savedH = 600;
int  lastT = 0;

Mesh mFloor, mWall, mCloudCeil, mDecor;
Mesh mGate[3];
GLuint texWall = 0, texFloor = 0;
unsigned rngState = 1;

void  setc(float* a, float r, float g, float b) { a[0] = r; a[1] = g; a[2] = b; }
float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

// No blending allowed: composite (r,g,b,a) manually against a fixed background.
void colA(float r, float g, float b, float a, float bgR, float bgG, float bgB) {
    glColor3f(r * a + bgR * (1 - a), g * a + bgG * (1 - a), b * a + bgB * (1 - a));
}

void hsv2rgb(float h, float s, float v, float* o) {
    h -= floorf(h);
    float c = v * s, x = c * (1 - fabsf(fmodf(h * 6, 2) - 1)), m = v - c;
    float r = 0, g = 0, b = 0;
    switch ((int)(h * 6) % 6) {
        case 0: r = c; g = x; break;  case 1: r = x; g = c; break;
        case 2: g = c; b = x; break;  case 3: g = x; b = c; break;
        case 4: r = x; b = c; break;  default: r = c; b = x; break;
    }
    o[0] = r + m; o[1] = g + m; o[2] = b + m;
}

unsigned rnd() { rngState = rngState * 1664525u + 1013904223u; return rngState >> 8; }
float rndf() { return (rnd() % 1000) / 1000.0f; }

bool isWall(int cx, int cz) {
    if (cx < 0 || cz < 0 || cx >= W || cz >= H) return true;
    return walls[cz * W + cx] != 0;
}
