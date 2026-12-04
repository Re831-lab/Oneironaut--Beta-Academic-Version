// player.cpp - camera direction, movement + sliding collision, path tracking,
//              breath logic, game-state update, keyboard / mouse input
#include "game.h"

void updateDirection() {
    float ry = yaw * PI / 180.0f, rp = pitch * PI / 180.0f;
    dirX = cosf(ry) * cosf(rp); dirY = sinf(rp); dirZ = sinf(ry) * cosf(rp);
}

void movePlayer(float dt) {
    float ry = yaw * PI / 180.0f;
    float mx = cosf(ry), mz = sinf(ry), rx = -mz, rz = mx;
    float wx = 0, wz = 0;
    if (keys['w']) { wx += mx; wz += mz; }
    if (keys['s']) { wx -= mx; wz -= mz; }
    if (keys['d']) { wx += rx; wz += rz; }
    if (keys['a']) { wx -= rx; wz -= rz; }
    float len = sqrtf(wx * wx + wz * wz);
    if (len > 0) { wx /= len; wz /= len; }
    float target = keys[' '] ? RUN : WALK;
    float k = std::min(1.0f, 10.0f * dt);
    vx += (wx * target - vx) * k; vz += (wz * target - vz) * k;

    // axis-separated movement = sliding along walls
    float nx = px + vx * dt;
    if (!blocked(nx, pz)) px = nx; else vx = 0;
    float nz = pz + vz * dt;
    if (!blocked(px, nz)) pz = nz; else vz = 0;

    speedNow = sqrtf(vx * vx + vz * vz);
    bobPhase += speedNow * dt * 2.4f;

    // path tracking: count a visit only when well inside a new cell
    int cx = (int)floorf(px / CELL), cz = (int)floorf(pz / CELL);
    if (cx != curCX || cz != curCZ) {
        float fx = px / CELL - cx, fz = pz / CELL - cz;
        if (fx > 0.12f && fx < 0.88f && fz > 0.12f && fz < 0.88f) {
            curCX = cx; curCZ = cz;
            int& v = visits[cz * W + cx];
            v++;
            markKnown(cx, cz);
            if (v == 1) breath = std::min(1.0f, breath + 0.012f);
            else {
                revisits++;
                breath -= levels[curLevel].drain * (v - 1);
                damageFlash = 1.0f; msgTimer = 2.0f;
                if (breath <= 0) { breath = 0; state = ST_LOST; }
            }
        }
    }
    float gx = px - gateX, gz = pz - gateZ;
    if (state == ST_PLAYING && gx * gx + gz * gz < 0.8f * 0.8f) { state = ST_FADE_OUT; fadeA = 0; }
}

void update(float dt) {
    totalTime += dt;
    damageFlash = std::max(0.0f, damageFlash - dt * 1.5f);
    msgTimer = std::max(0.0f, msgTimer - dt);
    hintTimer = std::max(0.0f, hintTimer - dt);
    lightning = std::max(0.0f, lightning - dt * 2.5f);
    if (levels[curLevel].storm && state != ST_LOST && state != ST_TITLE) {
        lightningTimer -= dt;
        if (lightningTimer < 0) { lightning = 1.0f; lightningTimer = 2.0f + (rand() % 60) / 10.0f; }
    }

#if !USE_KEYUP
    // emulate key release: a key that stopped repeating for 180 ms is released
    int now = glutGet(GLUT_ELAPSED_TIME);
    for (int k = 0; k < 256; k++)
        if (keys[k] && now - lastKeyT[k] > 180) keys[k] = false;
#endif

    switch (state) {
        case ST_INTRO:   introT += dt; if (introT >= 4.5f) state = ST_PLAYING; break;
        case ST_PLAYING: movePlayer(dt); levelTime += dt; break;
        case ST_FADE_OUT:
            fadeA += dt * 0.55f; speedNow = 0;
            if (fadeA >= 1.0f) {
                if (curLevel + 1 >= (int)levels.size()) state = ST_WON;
                else { loadLevel(curLevel + 1); state = ST_INTRO; introT = 0; }
            }
            break;
        default: break;
    }
    updateDirection();
}

void toggleFullscreen() {
    if (!fullscreen) {
        savedX = glutGet(GLUT_WINDOW_X); savedY = glutGet(GLUT_WINDOW_Y);
        savedW = glutGet(GLUT_WINDOW_WIDTH); savedH = glutGet(GLUT_WINDOW_HEIGHT);
        glutFullScreen(); fullscreen = true;
    } else { glutReshapeWindow(savedW, savedH); glutPositionWindow(savedX, savedY); fullscreen = false; }
}

void keyDown(unsigned char k, int, int) {
    if (k >= 'A' && k <= 'Z') k = k - 'A' + 'a';
    bool first = !keys[k];
    keys[k] = true;
    lastKeyT[k] = glutGet(GLUT_ELAPSED_TIME);
    if (!first) return;
    if (k == 27) glutLeaveMainLoop();
    if (state == ST_TITLE) {
        if (k == 13) { totalTime = 0; loadLevel(0); state = ST_INTRO; introT = 0; }
        return;
    }
    if (k == 'p' && state == ST_PLAYING) paused = !paused;
    if (k == 'f') toggleFullscreen();
    if (k == 'r') { paused = false; loadLevel(curLevel); state = ST_INTRO; introT = 2.5f; }
    if (k == 'm') revealAll = !revealAll;
    if (k == 'n' && curLevel + 1 < (int)levels.size()) { loadLevel(curLevel + 1); state = ST_INTRO; introT = 0; }
    if (k == 'h' && state == ST_PLAYING && breath > 0.15f && hintTimer <= 0) { breath -= 0.08f; hintTimer = 4.0f; }
}

// only registered when USE_KEYUP == 1
void keyUp(unsigned char k, int, int) {
    if (k >= 'A' && k <= 'Z') k = k - 'A' + 'a';
    keys[k] = false;
}

void mouseLook(int x, int y) {
    if (!mouseReady) { glutWarpPointer(centerX, centerY); mouseReady = true; return; }
    int dx = x - centerX, dy = y - centerY;
    if (dx == 0 && dy == 0) return;
    if (!paused) { yaw += dx * SENS; pitch -= dy * SENS; }
    if (pitch > 85) pitch = 85;
    if (pitch < -85) pitch = -85;
    glutWarpPointer(centerX, centerY);
}
