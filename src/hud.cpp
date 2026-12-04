// hud.cpp - 2D overlay with gluOrtho2D: live map, breath bar, timer, screens
#include "game.h"

void rect(float x, float y, float w, float h) {
    glBegin(GL_QUADS); glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h); glEnd();
}
void text(float x, float y, const char* s, void* font) {
    glRasterPos2f(x, y);
    for (const char* c = s; *c; ++c) glutBitmapCharacter(font, *c);
}
void textC(float y, const char* s, void* font) {
    float per = 9.0f;
    if (font == GLUT_BITMAP_HELVETICA_12) per = 6.5f;
    else if (font == GLUT_BITMAP_TIMES_ROMAN_24) per = 11.0f;
    float w = per * (float)std::strlen(s);
    text((winW - w) * 0.5f, y, s, font);
}

void beginHUD() {
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW);  glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_TEXTURE_2D);
}
void endHUD() {
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_MODELVIEW);  glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// opaque dark border that grows as breath drops
void vignette(float a) {
    if (a <= 0.01f) return;
    float t = 40.0f + 130.0f * a;
    glColor3f(0, 0, 0);
    rect(0, 0, (float)winW, t);
    rect(0, (float)winH - t, (float)winW, t);
    rect(0, 0, t, (float)winH);
    rect((float)winW - t, 0, t, (float)winH);
}

// Live map: colour of each cell comes straight from its visit counter.
void drawMap() {
    float cp = std::floor(std::min(250.0f / W, 210.0f / H)); if (cp < 7) cp = 7;
    float ox = winW - W * cp - 16, oy = winH - 16;
    colA(0, 0, 0, 0.45f); rect(ox - 6, oy - H * cp - 6, W * cp + 12, H * cp + 12);
    for (int z = 0; z < H; z++) for (int x = 0; x < W; x++) {
        int i = z * W + x;
        if (!known[i] && !revealAll) continue;
        float rx = ox + x * cp, ry = oy - (z + 1) * cp;
        if (walls[i]) colA(0.28f, 0.28f, 0.36f, 0.9f);
        else {
            int v = visits[i];
            if (v == 0) colA(0.12f, 0.12f, 0.18f, 0.7f);
            else if (v == 1) colA(0.3f, 0.8f, 0.9f, 0.95f);
            else if (v == 2) colA(0.95f, 0.7f, 0.2f, 0.95f);
            else colA(0.9f, 0.2f, 0.2f, 0.95f);
        }
        rect(rx, ry, cp - 1, cp - 1);
    }
    float mx = ox + px / CELL * cp, my = oy - pz / CELL * cp;
    if (revealAll) { colA(1, 0.9f, 0.4f, 1); rect(ox + (gateX / CELL - 0.5f) * cp, oy - (gateZ / CELL + 0.5f) * cp, cp - 1, cp - 1); }
    if (hintTimer > 0) {
        float ang = atan2f(gateZ - pz, gateX - px);
        float a = clamp01(hintTimer);
        float ca = cosf(ang), sa = -sinf(ang);
        float nx = -sa * 1.5f, ny = ca * 1.5f;
        float ex = mx + ca * 42, ey = my + sa * 42;
        colA(1, 0.9f, 0.3f, a);
        glBegin(GL_QUADS);
        glVertex2f(mx + nx, my + ny); glVertex2f(ex + nx, ey + ny); glVertex2f(ex - nx, ey - ny); glVertex2f(mx - nx, my - ny);
        glEnd();
    }
    float dx = cosf(yaw * PI / 180.0f), dy = -sinf(yaw * PI / 180.0f), ex = -dy, ey = dx;
    glColor3f(1, 1, 1);
    glBegin(GL_TRIANGLES);
    glVertex2f(mx + dx * 7, my + dy * 7);
    glVertex2f(mx - dx * 4 + ex * 4, my - dy * 4 + ey * 4);
    glVertex2f(mx - dx * 4 - ex * 4, my - dy * 4 - ey * 4);
    glEnd();
}

void drawHUD() {
    const Level& L = levels[curLevel];
    char buf[160];
    beginHUD();

    if (state == ST_TITLE) {
        glColor3f(0.02f, 0.02f, 0.08f); rect(0, 0, (float)winW, (float)winH);
        glColor3f(1, 1, 1);            textC(winH * 0.68f, "O N E I R O N A U T", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(0.75f, 0.8f, 0.95f); textC(winH * 0.61f, "Noira knows she is dreaming. She cannot wake up.");
        glColor3f(0.7f, 0.72f, 0.85f);
        textC(winH * 0.50f, "Never walk the same place twice - every revisit costs breath.", GLUT_BITMAP_HELVETICA_12);
        textC(winH * 0.45f, "Find the golden gate to leave each dream.", GLUT_BITMAP_HELVETICA_12);
        textC(winH * 0.37f, "WASD move   |   SPACE run   |   Mouse look   |   H scan (costs breath)", GLUT_BITMAP_HELVETICA_12);
        textC(winH * 0.33f, "P pause   |   R restart dream   |   F fullscreen   |   ESC quit", GLUT_BITMAP_HELVETICA_12);
        glColor3f(1, 1, 1);
        textC(winH * 0.20f, "Press ENTER");
        endHUD(); return;
    }

    vignette((1.0f - breath) * 0.75f);
    if (state == ST_PLAYING || state == ST_FADE_OUT || state == ST_LOST) drawMap();

    float bw = 320, bx = (winW - bw) * 0.5f, by = 24;
    colA(0, 0, 0, 0.5f); rect(bx - 3, by - 3, bw + 6, 20);
    glColor3f(1.0f - breath, 0.35f + 0.65f * breath, 0.85f); rect(bx, by, bw * breath, 14);
    glColor3f(1, 1, 1); text(bx, by + 24, "BREATH", GLUT_BITMAP_HELVETICA_12);

    glColor3f(1, 1, 1);
    std::snprintf(buf, sizeof(buf), "Dream %d/%d - %s", curLevel + 1, (int)levels.size(), L.name);
    text(16, winH - 28, buf);
    int sec = (int)levelTime;
    std::snprintf(buf, sizeof(buf), "%02d:%02d    revisits: %d", sec / 60, sec % 60, revisits);
    text(16, winH - 52, buf, GLUT_BITMAP_HELVETICA_12);

    if (msgTimer > 0) { glColor3f(1, 0.8f, 0.8f); textC(winH * 0.25f, L.whisper); }
    if (damageFlash > 0) { colA(0.8f, 0.1f, 0.1f, damageFlash * 0.35f); rect(0, 0, (float)winW, (float)winH); }

    if (state == ST_INTRO) {
        float a = introT < 3.3f ? 1.0f : clamp01(1.0f - (introT - 3.3f) / 1.2f);
        glColor3f(L.sky[0] * a, L.sky[1] * a, L.sky[2] * a);
        rect(0, 0, (float)winW, (float)winH);
        float ta = clamp01(std::min(introT / 0.6f, a));
        std::snprintf(buf, sizeof(buf), "DREAM %d / %d", curLevel + 1, (int)levels.size());
        colA(0.7f, 0.7f, 0.8f, ta, L.sky[0], L.sky[1], L.sky[2]); textC(winH * 0.66f, buf, GLUT_BITMAP_HELVETICA_12);
        glColor3f(1, 1, 1);          textC(winH * 0.59f, L.name, GLUT_BITMAP_TIMES_ROMAN_24);
        std::snprintf(buf, sizeof(buf), "You are inside the dream of %s.", L.owner);
        colA(0.85f, 0.85f, 0.95f, ta, L.sky[0], L.sky[1], L.sky[2]); textC(winH * 0.51f, buf);
        colA(0.7f, 0.75f, 0.9f, ta, L.sky[0], L.sky[1], L.sky[2]);   textC(winH * 0.45f, L.fragment, GLUT_BITMAP_HELVETICA_12);
        colA(0.95f, 0.8f, 0.9f, ta, L.sky[0], L.sky[1], L.sky[2]);   textC(winH * 0.35f, L.thought, GLUT_BITMAP_HELVETICA_12);
    } else if (state == ST_FADE_OUT) {
        glColor3f(clamp01(fadeA), clamp01(fadeA), clamp01(fadeA)); rect(0, 0, (float)winW, (float)winH);
        colA(0.25f, 0.25f, 0.35f, clamp01((fadeA - 0.35f) * 3.0f), 1, 1, 1); textC(winH * 0.5f, L.outro);
    } else if (state == ST_LOST) {
        glColor3f(0.05f, 0, 0.02f); rect(0, 0, (float)winW, (float)winH);
        glColor3f(1, 0.8f, 0.8f); textC(winH * 0.55f, "The dream swallowed you.", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(0.8f, 0.7f, 0.7f); textC(winH * 0.45f, "Press R to try this dream again.", GLUT_BITMAP_HELVETICA_12);
    } else if (state == ST_WON) {
        glColor3f(0, 0, 0); rect(0, 0, (float)winW, (float)winH);
        glColor3f(1, 1, 1); textC(winH * 0.56f, "Noira wakes up.", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(0.75f, 0.75f, 0.9f); textC(winH * 0.46f, "On her wrist, the device is still drawing.", GLUT_BITMAP_HELVETICA_12);
        int s = (int)totalTime;
        std::snprintf(buf, sizeof(buf), "Total time %02d:%02d   -   ESC to quit", s / 60, s % 60);
        textC(winH * 0.38f, buf, GLUT_BITMAP_HELVETICA_12);
    }
    if (paused) {
        glColor3f(0, 0, 0); rect(0, 0, (float)winW, (float)winH);
        glColor3f(1, 1, 1); textC(winH * 0.5f, "PAUSED - press P", GLUT_BITMAP_TIMES_ROMAN_24);
    }
    endHUD();
}
