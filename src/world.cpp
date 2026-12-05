// world.cpp - VBO meshes, world building, level loading, grid collision
#include "game.h"

void vert(Mesh& m, float x, float y, float z, float nx, float ny, float nz, float u, float v) {
    float d[8] = { x, y, z, nx, ny, nz, u, v };
    m.data.insert(m.data.end(), d, d + 8);
}

void patch(Mesh& m, float ox, float oy, float oz, float ux, float uy, float uz, float vx, float vy, float vz, float nx, float ny, float nz, int n) {
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            float a0 = (float)i / n, a1 = (float)(i + 1) / n, b0 = (float)j / n, b1 = (float)(j + 1) / n;
            float A[4] = { a0, a1, a1, a0 }, B[4] = { b0, b0, b1, b1 };
            for (int k = 0; k < 4; k++)
                vert(m, ox + ux * A[k] + vx * B[k], oy + uy * A[k] + vy * B[k], oz + uz * A[k] + vz * B[k],
                     nx, ny, nz, A[k], B[k]);
        }
}

void makeTorus(Mesh& m, float R, float r, int seg, int ring) {
    for (int i = 0; i < ring; i++)
        for (int j = 0; j < seg; j++) {
            float u0 = 2 * PI * i / ring, u1 = 2 * PI * (i + 1) / ring;
            float v0 = 2 * PI * j / seg,  v1 = 2 * PI * (j + 1) / seg;
            float uu[4] = { u0, u1, u1, u0 }, vv[4] = { v0, v0, v1, v1 };
            for (int k = 0; k < 4; k++) {
                float x = (R + r * cosf(vv[k])) * cosf(uu[k]);
                float y = r * sinf(vv[k]);
                float z = (R + r * cosf(vv[k])) * sinf(uu[k]);
                float nx = cosf(vv[k]) * cosf(uu[k]), ny = sinf(vv[k]), nz = cosf(vv[k]) * sinf(uu[k]);
                vert(m, x, y, z, nx, ny, nz, 0, 0);
            }
        }
}

void meshUpload(Mesh& m) {
    if (!m.vbo) glGenBuffers(1, &m.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, m.data.size() * sizeof(float), m.data.empty() ? NULL : &m.data[0], GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    m.count = (int)(m.data.size() / 8);
    m.data.clear();
}

void meshDraw(const Mesh& m, bool textured) {
    if (!m.count) return;
    const GLsizei stride = 8 * sizeof(float);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glVertexPointer(3, GL_FLOAT, stride, (void*)0);
    glNormalPointer(GL_FLOAT, stride, (void*)(3 * sizeof(float)));
    if (textured) {
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glTexCoordPointer(2, GL_FLOAT, stride, (void*)(6 * sizeof(float)));
    }
    glDrawArrays(GL_QUADS, 0, m.count);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    if (textured) glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

static float mamDepth(float x, float z, unsigned seed, float lenMin, float lenVar) {
    float ph = (seed % 100) * 0.1f;
    float a = sinf(x * 5.0f + ph) * sinf(z * 5.0f + ph * 1.7f);
    float b = sinf(x * 4.3f + 2.1f) * sinf(z * 4.7f + 0.9f);
    float t = std::max(0.0f, std::max(a, b));
    float len = lenMin + lenVar * (0.5f + 0.5f * sinf(x * 0.9f + z * 0.7f));
    return len * sqrtf(t);
}

static void buildClouds(const Level& L) {
    float lenMin = (L.decor == 2) ? 0.40f : 0.20f;
    float lenVar = (L.decor == 2) ? 0.50f : 0.30f;
    unsigned seed = L.seed * 31u + 5u;
    const int N = 8;
    const float e = 0.04f;

    for (int cz = 0; cz < H; cz++) for (int cx = 0; cx < W; cx++)
        for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) {
            float A[4] = { (float)i / N, (float)(i + 1) / N, (float)(i + 1) / N, (float)i / N };
            float B[4] = { (float)j / N, (float)j / N, (float)(j + 1) / N, (float)(j + 1) / N };
            for (int k = 0; k < 4; k++) {
                float x = (cx + A[k]) * CELL, z = (cz + B[k]) * CELL;
                float d = mamDepth(x, z, seed, lenMin, lenVar);
                float fx = -(mamDepth(x + e, z, seed, lenMin, lenVar) - mamDepth(x - e, z, seed, lenMin, lenVar)) / (2 * e);
                float fz = -(mamDepth(x, z + e, seed, lenMin, lenVar) - mamDepth(x, z - e, seed, lenMin, lenVar)) / (2 * e);
                float nl = sqrtf(fx * fx + 1.0f + fz * fz);
                vert(mCloudCeil, x, WALL_H - 0.08f - d, z, fx / nl, -1.0f / nl, fz / nl, 0, 0);
            }
        }
}

void buildWorld() {
    const Level& L = levels[curLevel];

    mFloor.data.clear(); mWall.data.clear(); mCloudCeil.data.clear();
    for (int i = 0; i < 3; i++) mGate[i].data.clear();

    for (int cz = 0; cz < H; cz++) for (int cx = 0; cx < W; cx++)
        if (!isWall(cx, cz))
            patch(mFloor, cx * CELL, 0, cz * CELL, CELL, 0, 0, 0, 0, CELL, 0, 1, 0, 4);

    for (int cz = 0; cz < H; cz++) for (int cx = 0; cx < W; cx++) {
        if (!isWall(cx, cz)) continue;
        float x0 = cx * CELL, z0 = cz * CELL, x1 = x0 + CELL, z1 = z0 + CELL;
        if (!isWall(cx, cz - 1)) patch(mWall, x0, 0, z0, CELL, 0, 0, 0, WALL_H, 0, 0, 0, -1, 4);
        if (!isWall(cx, cz + 1)) patch(mWall, x0, 0, z1, CELL, 0, 0, 0, WALL_H, 0, 0, 0, 1, 4);
        if (!isWall(cx - 1, cz)) patch(mWall, x0, 0, z0, 0, 0, CELL, 0, WALL_H, 0, -1, 0, 0, 4);
        if (!isWall(cx + 1, cz)) patch(mWall, x1, 0, z0, 0, 0, CELL, 0, WALL_H, 0, 1, 0, 0, 4);
    }

    buildClouds(L);

    for (int i = 0; i < 3; i++) makeTorus(mGate[i], 0.75f - 0.12f * i, 0.06f, 28, 12);

    meshUpload(mFloor); meshUpload(mWall); meshUpload(mCloudCeil);
    for (int i = 0; i < 3; i++) meshUpload(mGate[i]);
}

void loadLevel(int idx) {
    curLevel = idx;
    const Level& L = levels[idx];
    std::vector<std::string> rows = genMaze(L.w, L.h, L.seed, L.loops);
    H = (int)rows.size(); W = (int)rows[0].size();
    walls.assign(W * H, 0); visits.assign(W * H, 0); known.assign(W * H, 0);
    lights.clear();
    int sx = 1, sz = 1;
    for (int z = 0; z < H; z++) for (int x = 0; x < W; x++) {
        char c = rows[z][x];
        float cxw = (x + 0.5f) * CELL, czw = (z + 0.5f) * CELL;
        if (c == '#') walls[z * W + x] = 1;
        else if (c == 'S') { sx = x; sz = z; }
        else if (c == 'G') { gateX = cxw; gateZ = czw; LightDef g = { cxw, czw, true }; lights.push_back(g); }
        else if (c == 'L') { LightDef l = { cxw, czw, false }; lights.push_back(l); }
    }
    px = (sx + 0.5f) * CELL; pz = (sz + 0.5f) * CELL; vx = vz = 0;
    pitch = 0.0f;
    yaw = !isWall(sx + 1, sz) ? 0.0f : 90.0f;
    curCX = sx; curCZ = sz;
    visits[sz * W + sx] = 1;
    markKnown(sx, sz);
    breath = 1.0f; levelTime = 0; damageFlash = 0; msgTimer = 0; revisits = 0;
    lightning = 0; lightningTimer = 3.0f;
    buildTextures(L);
    buildWorld();
}

bool blocked(float x, float z) {
    for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2)
        if (isWall((int)floorf((x + sx * PLAYER_R) / CELL), (int)floorf((z + sz * PLAYER_R) / CELL))) return true;
    return false;
}

void markKnown(int cx, int cz) {
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        int a = cx + dx, b = cz + dz;
        if (a >= 0 && b >= 0 && a < W && b < H) known[b * W + a] = 1;
    }
}