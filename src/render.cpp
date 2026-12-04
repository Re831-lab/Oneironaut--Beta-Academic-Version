// render.cpp - lighting (nearest-lights selection), hierarchical arm, gate, 3D scene
#include "game.h"

// Only 8 lights exist: LIGHT0..6 = the 7 nearest lamps to the player (re-selected
// every frame), LIGHT7 = player glow.  Intensity/attenuation depend on breath.
void setupLights() {
    const Level& L = levels[curLevel];
    float dim = 0.25f + 0.75f * breath;
    std::vector<std::pair<float, int> > d;
    for (size_t i = 0; i < lights.size(); i++) {
        float dx = lights[i].x - px, dz = lights[i].z - pz;
        d.push_back(std::make_pair(dx * dx + dz * dz, (int)i));
    }
    std::sort(d.begin(), d.end());
    for (int k = 0; k < NEAR_LIGHTS; k++) {
        GLenum l = GL_LIGHT0 + k;
        if (k >= (int)d.size()) { glDisable(l); continue; }
        const LightDef& ld = lights[d[k].second];
        float col[3];
        if (ld.gate) setc(col, 1.0f, 0.9f, 0.6f);
        else if (L.cycleColors) hsv2rgb(totalTime * 0.08f + d[k].second * 0.17f, 0.55f, 1.0f, col);
        else setc(col, L.lightCol[0], L.lightCol[1], L.lightCol[2]);
        float boost = 1.0f + (L.storm ? lightning * 1.5f : 0.0f);
        GLfloat dif[4] = { col[0] * dim * boost, col[1] * dim * boost, col[2] * dim * boost, 1 };
        GLfloat spec[4] = { dif[0] * 0.4f, dif[1] * 0.4f, dif[2] * 0.4f, 1 };
        GLfloat amb[4] = { 0, 0, 0, 1 };
        GLfloat pos[4] = { ld.x, 3.0f, ld.z, 1.0f };
        glEnable(l);
        glLightfv(l, GL_POSITION, pos);
        glLightfv(l, GL_AMBIENT, amb); glLightfv(l, GL_DIFFUSE, dif); glLightfv(l, GL_SPECULAR, spec);
        glLightf(l, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(l, GL_LINEAR_ATTENUATION, 0.16f + 0.20f * (1.0f - breath));
        glLightf(l, GL_QUADRATIC_ATTENUATION, 0.05f + 0.10f * (1.0f - breath));
    }
    float a = (0.20f + 0.22f * breath) * (1.0f + lightning * 1.5f);
    float fade = 1.0f - 0.7f * clamp01(lightning);
    GLfloat gamb[4] = { L.sky[0] * a, L.sky[1] * a, L.sky[2] * a, 1 };
    GLfloat gdif[4] = { L.sky[0] * 0.25f * dim, L.sky[1] * 0.25f * dim, L.sky[2] * 0.25f * dim, 1 };
    GLfloat gspc[4] = { 0, 0, 0, 1 };
    GLfloat gpos[4] = { px, 1.8f, pz, 1.0f };
    glEnable(GL_LIGHT7);
    glLightfv(GL_LIGHT7, GL_POSITION, gpos);
    glLightfv(GL_LIGHT7, GL_AMBIENT, gamb); glLightfv(GL_LIGHT7, GL_DIFFUSE, gdif); glLightfv(GL_LIGHT7, GL_SPECULAR, gspc);
    glLightf(GL_LIGHT7, GL_CONSTANT_ATTENUATION, 1.0f);
    glLightf(GL_LIGHT7, GL_LINEAR_ATTENUATION, (0.10f + 0.12f * (1.0f - breath)) * fade);
    glLightf(GL_LIGHT7, GL_QUADRATIC_ATTENUATION, (0.03f + 0.05f * (1.0f - breath)) * fade);
}

// Three rotating rings, each from its OWN VBO (3 rings total, not 9).
void drawGate() {
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D);
    float pulse = 0.8f + 0.2f * sinf(totalTime * 2.5f);
    for (int i = 0; i < 3; i++) {
        glPushMatrix();
        glTranslatef(gateX, 0.7f + 1.1f * i, gateZ);
        glRotatef(totalTime * (50.0f + 30.0f * i) * (i % 2 ? -1.0f : 1.0f), 0, 1, 0);
        if (i % 2) glColor3f(0.8f * pulse, 0.9f * pulse, pulse);
        else       glColor3f(pulse, 0.9f * pulse, 0.6f * pulse);
        meshDraw(mGate[i], false);
        glPopMatrix();
    }
    glEnable(GL_LIGHTING);
}

void box(float sx, float sy, float sz) {
    glPushMatrix(); glScalef(sx, sy, sz); glutSolidCube(1.0); glPopMatrix();
}

// Hierarchical model: upper arm -> forearm (+ device) -> wrist -> palm -> fingers/thumb.
// Each child is positioned relative to its parent using glPushMatrix/glPopMatrix.
void drawArm() {
    glClear(GL_DEPTH_BUFFER_BIT);
    glDisable(GL_TEXTURE_2D);
    for (int i = 0; i < 7; i++) glDisable(GL_LIGHT0 + i);   // keep LIGHT7 (player glow) alone
    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0);

    float sp = std::min(1.0f, speedNow / WALK);
    float bob = sinf(bobPhase) * sp;

    glPushMatrix();
    glLoadIdentity();
    float e = 0.4f + 0.6f * breath;
    GLfloat lp[4] = { 0.3f, 0.8f, 0.6f, 0.0f };
    GLfloat ld[4] = { 0.9f * e, 0.85f * e, 0.8f * e, 1 };
    GLfloat la[4] = { 0.25f, 0.25f, 0.25f, 1 };
    glLightfv(GL_LIGHT0, GL_POSITION, lp); glLightfv(GL_LIGHT0, GL_DIFFUSE, ld); glLightfv(GL_LIGHT0, GL_AMBIENT, la);

    // shoulder / upper arm
    glTranslatef(0.34f, -0.30f + 0.015f * bob, -0.55f);
    glRotatef(-8.0f, 1, 0, 0); glRotatef(10.0f, 0, 1, 0); glRotatef(6.0f * bob, 1, 0, 0);
    glColor3f(0.35f, 0.28f, 0.55f);
    glPushMatrix(); glTranslatef(0, 0, -0.2f); box(0.09f, 0.09f, 0.4f); glPopMatrix();

    // elbow -> forearm
    glTranslatef(0, 0, -0.4f);
    glRotatef(-12.0f + 10.0f * bob, 1, 0, 0); glRotatef(-8.0f, 0, 1, 0);
    glPushMatrix();
        glTranslatef(0, 0, -0.18f); glColor3f(0.4f, 0.32f, 0.6f); box(0.075f, 0.075f, 0.36f);
        glPushMatrix();   // the recording device on the forearm
            glTranslatef(0, 0.055f, 0); glColor3f(0.12f, 0.12f, 0.15f); box(0.10f, 0.025f, 0.20f);
            glDisable(GL_LIGHTING);
            float pulse = hintTimer > 0 ? 0.5f + 0.5f * sinf(totalTime * 12.0f) : 1.0f;
            glColor3f((1.0f - breath) * pulse, (0.3f + 0.7f * breath) * pulse, 0.8f * pulse);
            glTranslatef(0, 0.015f, 0); box(0.08f, 0.005f, 0.15f);
            glEnable(GL_LIGHTING);
        glPopMatrix();
    glPopMatrix();

    // wrist -> palm -> fingers + thumb
    glTranslatef(0, 0, -0.36f);
    glRotatef(5.0f * bob, 0, 0, 1);
    glColor3f(0.30f, 0.24f, 0.48f); box(0.09f, 0.085f, 0.04f);
    glColor3f(0.9f, 0.75f, 0.65f);
    glPushMatrix(); glTranslatef(0, 0, -0.07f); box(0.08f, 0.035f, 0.10f); glPopMatrix();
    for (int i = 0; i < 4; i++) {
        float len = (i == 1 || i == 2) ? 0.07f : 0.06f;
        glPushMatrix(); glTranslatef(-0.03f + 0.02f * i, 0, -0.14f - (len - 0.06f) * 0.5f); box(0.016f, 0.02f, len); glPopMatrix();
    }
    glPushMatrix(); glTranslatef(0.05f, 0, -0.08f); glRotatef(35, 0, 1, 0); box(0.016f, 0.02f, 0.06f); glPopMatrix();
    glPopMatrix();
}

void display() {
    const Level& L = levels[curLevel];
    float dim = 0.3f + 0.7f * breath;
    float f = lightning * 0.5f;
    GLfloat sky[4] = { clamp01(L.sky[0] * dim + f), clamp01(L.sky[1] * dim + f), clamp01(L.sky[2] * dim + f), 1 };
    glClearColor(sky[0], sky[1], sky[2], 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (state != ST_TITLE) {
        glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);

        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        float eyeY = EYE_H + 0.035f * sinf(bobPhase * 2.0f) * std::min(1.0f, speedNow / WALK);
        gluLookAt(px, eyeY, pz, px + dirX, eyeY + dirY, pz + dirZ, 0, 1, 0);

        setupLights();

        float wc[3];
        if (L.cycleColors) hsv2rgb(totalTime * 0.05f, 0.45f, 1.0f, wc);
        else setc(wc, L.wallTint[0], L.wallTint[1], L.wallTint[2]);

        glEnable(GL_TEXTURE_2D);

        // floor (textured, tinted by the dream color)
        glBindTexture(GL_TEXTURE_2D, texFloor);
        glColor3fv(L.floorTint); meshDraw(mFloor, true);

        // walls (textured again, tinted by the dream color)
        glBindTexture(GL_TEXTURE_2D, texWall);
        glColor3fv(wc); meshDraw(mWall, true);

        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);

        // mammatus ceiling (untextured)
        glColor3f(wc[0] * 0.8f, wc[1] * 0.8f, wc[2] * 0.85f); meshDraw(mCloudCeil, false);

        drawGate();
        drawArm();
    }
    drawHUD();
    glutSwapBuffers();
}