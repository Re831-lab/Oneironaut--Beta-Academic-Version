// render.cpp - lighting, arm model, gate, 3D scene
#include "game.h"

void setupLights() {
    const Level& L = levels[curLevel];
    float dim = 0.25f + 0.75f * breath;
    // the 7 nearest lamps to the player get a real OpenGL light each frame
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
    // LIGHT7: soft ambient light that follows the player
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

// hierarchical model: three rings, each rotating at its own speed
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

// Arm orientation tweaks (multiples of 90). model.cpp already orients the model
// so the hand points along -Z; change these only if the hand still looks wrong.
static const float ARM_ROLL_DEG  = 0.0f;
static const float ARM_YAW_DEG   = 0.0f;
static const float ARM_PITCH_DEG = 0.0f;

void drawArm() {
    if (mArm.vbo == 0 || mArm.ibo == 0 || mArm.numIndices <= 0) return;
    bool tex = (mArm.textureID != 0 && mArm.textureID != 99999);

    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glClear(GL_DEPTH_BUFFER_BIT);           // arm never clips into walls
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    for (int i = 1; i < 8; i++) glDisable(GL_LIGHT0 + i);

    GLfloat ambient[]  = { 0.35f, 0.30f, 0.28f, 1.0f };
    GLfloat diffuse[]  = { 0.95f, 0.85f, 0.78f, 1.0f };
    GLfloat specular[] = { 0.25f, 0.25f, 0.25f, 1.0f };
    GLfloat lightPos[] = { 0.3f, 0.8f, 0.6f, 0.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);

    // camera space: the arm is attached to the camera
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    float walkAmt = std::min(1.0f, speedNow / WALK);
    float swayX = sinf(bobPhase) * 0.018f * walkAmt;
    float swayY = -fabsf(cosf(bobPhase)) * 0.015f * walkAmt;
    glTranslatef(swayX, -0.42f + swayY, -0.85f);
    glRotatef(ARM_PITCH_DEG, 1, 0, 0);
    glRotatef(ARM_YAW_DEG,   0, 1, 0);
    glRotatef(ARM_ROLL_DEG,  0, 0, 1);
    glScalef(0.55f, 0.55f, 0.55f);

    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    GLfloat matAmbient[]  = { 0.65f, 0.55f, 0.50f, 1.0f };
    GLfloat matDiffuse[]  = { 0.90f, 0.75f, 0.68f, 1.0f };
    GLfloat matSpecular[] = { 0.15f, 0.15f, 0.15f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, matAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, matDiffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpecular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 20.0f);

    if (tex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, mArm.textureID);
        glColor3f(1.0f, 1.0f, 1.0f);
    } else {
        glDisable(GL_TEXTURE_2D);
        glColor3f(0.85f, 0.65f, 0.55f);
    }

    const GLsizei stride = 8 * sizeof(float);
    glBindBuffer(GL_ARRAY_BUFFER, mArm.vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mArm.ibo);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glVertexPointer(3, GL_FLOAT, stride, (void*)0);
    glNormalPointer(GL_FLOAT, stride, (void*)(3 * sizeof(float)));
    if (tex) {
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glTexCoordPointer(2, GL_FLOAT, stride, (void*)(6 * sizeof(float)));
    }

    glDrawElements(GL_TRIANGLES, mArm.numIndices, GL_UNSIGNED_INT, 0);

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glPopMatrix();
    glPopAttrib();
}

void display() {
    const Level& L = levels[curLevel];
    float dim = 0.3f + 0.7f * breath;
    float f = lightning * 0.5f;
    glClearColor(clamp01(L.sky[0] * dim + f), clamp01(L.sky[1] * dim + f), clamp01(L.sky[2] * dim + f), 1);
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

        if (texFloor) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texFloor); }
        else glDisable(GL_TEXTURE_2D);
        glColor3fv(L.floorTint); meshDraw(mFloor, texFloor != 0);

        if (texWall) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texWall); }
        else glDisable(GL_TEXTURE_2D);
        glColor3fv(wc); meshDraw(mWall, texWall != 0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);

        glColor3f(wc[0] * 0.8f, wc[1] * 0.8f, wc[2] * 0.85f); meshDraw(mCloudCeil, false);

        drawGate();
        drawArm();
    }
    drawHUD();
    glutSwapBuffers();
}