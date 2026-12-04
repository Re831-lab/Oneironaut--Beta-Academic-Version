// world.cpp - VBO meshes, world building, level loading, grid collision
#include "game.h"

// ---- mesh helpers: interleaved x y z nx ny nz u v ----
void vert(Mesh& m, float x, float y, float z, float nx, float ny, float nz, float u, float v) {
    float d[8] = { x, y, z, nx, ny, nz, u, v };
    m.data.insert(m.data.end(), d, d + 8);
}

void patch(Mesh& m, float ox, float oy, float oz, float ux, float uy, float uz,
           float vx, float vy, float vz, float nx, float ny, float nz, int n) {
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            float a0 = (float)i / n, a1 = (float)(i + 1) / n, b0 = (float)j / n, b1 = (float)(j + 1) / n;
            float A[4] = { a0, a1, a1, a0 }, B[4] = { b0, b0, b1, b1 };
            for (int k = 0; k < 4; k++)
                vert(m, ox + ux * A[k] + vx * B[k], oy + uy * A[k] + vy * B[k], oz + uz * A[k] + vz * B[k],
                     nx, ny, nz, A[k], B[k]);
        }
}

// full ellipsoid (kept for other uses; not used by the mammatus ceiling)
void puff(Mesh& m, float x, float y, float z, float r, float sx, float sy, float sz) {
    const int SL = 10, ST = 8;
    for (int i = 0; i < ST; i++)
        for (int j = 0; j < SL; j++) {
            int ii[4] = { i, i, i + 1, i + 1 }, jj[4] = { j, j + 1, j + 1, j };
            for (int k = 0; k < 4; k++) {
                float lat = PI * ii[k] / ST - PI / 2, lon = 2 * PI * jj[k] / SL;
                float cx = cosf(lat) * cosf(lon), cy = sinf(lat), cz = cosf(lat) * sinf(lon);
                float nx = cx / sx, ny = cy / sy, nz = cz / sz, nl = sqrtf(nx * nx + ny * ny + nz * nz);
                vert(m, x + r * sx * cx, y + r * sy * cy, z + r * sz * cz, nx / nl, ny / nl, nz / nl, 0, 0);
            }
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

// ---------- Mammatus ceiling ----------
// One continuous lumpy surface (no flat base, no separate spheres).
// Height = WALL_H - depth(x,z); depth is a field of overlapping rounded lobes
// on a jittered grid, so pouches merge with soft creases between them.
static unsigned hash2(int i, int j, unsigned seed) {
    unsigned h = (unsigned)(i * 374761393 + j * 668265263) ^ (seed * 2246822519u);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
static float h01(unsigned h) { return (h & 0xFFFF) / 65535.0f; }

static float mamDepth(float x, float z, unsigned seed, float lenMin, float lenVar) {
    const float S = 0.9f;     // lobe grid spacing
    const float R = 0.80f;    // lobe radius > S/2  -> lobes overlap, no flat gaps
    int gi = (int)floorf(x / S), gj = (int)floorf(z / S);
    float best = 0.0f;
    for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) {
        int i = gi + di, j = gj + dj;
        float cx = (i + 0.2f + 0.6f * h01(hash2(i, j, seed))) * S;
        float cz = (j + 0.2f + 0.6f * h01(hash2(i + 57, j + 91, seed))) * S;
        unsigned hl = hash2(i + 13, j + 7, seed ^ 77u);
        float r = R * (0.85f + 0.3f * h01(hl));
        float len = lenMin + lenVar * h01(hash2(i + 5, j + 3, seed ^ 191u));
        float t = 1.0f - ((x - cx) * (x - cx) + (z - cz) * (z - cz)) / (r * r);
        if (t > 0.0f) best = std::max(best, len * sqrtf(t));   // rounded pouch profile
    }
    return best;
}

static void buildClouds(const Level& L) {
    // storm = longer, heavier pouches; calm/colors = shorter and softer
    float lenMin = (L.decor == 2) ? 0.40f : 0.20f;
    float lenVar = (L.decor == 2) ? 0.50f : 0.30f;
    unsigned seed = L.seed * 31u + 5u;
    const int N = 8;           // subdivisions per cell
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

// ---- build all static geometry of the current dream ----
void buildWorld() {
    const Level& L = levels[curLevel];

    mFloor.data.clear(); mWall.data.clear(); mCloudCeil.data.clear(); mDecor.data.clear();
    for (int i = 0; i < 3; i++) mGate[i].data.clear();

    // floor (textured)
    for (int cz = 0; cz < H; cz++) for (int cx = 0; cx < W; cx++)
        if (!isWall(cx, cz))
            patch(mFloor, cx * CELL, 0, cz * CELL, CELL, 0, 0, 0, 0, CELL, 0, 1, 0, 4);

    // walls: only faces that touch a free cell (textured, UV 0..1 per face)
    for (int cz = 0; cz < H; cz++) for (int cx = 0; cx < W; cx++) {
        if (!isWall(cx, cz)) continue;
        float x0 = cx * CELL, z0 = cz * CELL, x1 = x0 + CELL, z1 = z0 + CELL;
        if (!isWall(cx, cz - 1)) patch(mWall, x0, 0, z0, CELL, 0, 0, 0, WALL_H, 0, 0, 0, -1, 4);
        if (!isWall(cx, cz + 1)) patch(mWall, x0, 0, z1, CELL, 0, 0, 0, WALL_H, 0, 0, 0, 1, 4);
        if (!isWall(cx - 1, cz)) patch(mWall, x0, 0, z0, 0, 0, CELL, 0, WALL_H, 0, -1, 0, 0, 4);
        if (!isWall(cx + 1, cz)) patch(mWall, x1, 0, z0, 0, 0, CELL, 0, WALL_H, 0, 1, 0, 0, 4);
    }

    // ceiling: continuous mammatus surface over every cell
    buildClouds(L);

    // gate: three separate ring meshes (ring i has radius 0.75 - 0.12*i)
    for (int i = 0; i < 3; i++) makeTorus(mGate[i], 0.75f - 0.12f * i, 0.06f, 28, 12);

    meshUpload(mFloor); meshUpload(mWall); meshUpload(mCloudCeil); meshUpload(mDecor);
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
    yaw = 0.0f; pitch = 0.0f;
    if (!isWall(sx + 1, sz)) yaw = 0.0f; else yaw = 90.0f;
    curCX = sx; curCZ = sz;
    visits[sz * W + sx] = 1;
    markKnown(sx, sz);
    breath = 1.0f; levelTime = 0; damageFlash = 0; msgTimer = 0; hintTimer = 0; revisits = 0;
    lightning = 0; lightningTimer = 3.0f;
    buildTextures(L);
    buildWorld();
}

// ---- grid collision: test the 4 corners of the player's square ----
bool blocked(float x, float z) {
    for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2)
        if (isWall((int)floorf((x + sx * PLAYER_R) / CELL), (int)floorf((z + sz * PLAYER_R) / CELL))) return true;
    return false;
}

// reveal the 3x3 neighbourhood on the live map
void markKnown(int cx, int cz) {
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        int a = cx + dx, b = cz + dz;
        if (a >= 0 && b >= 0 && a < W && b < H) known[b * W + a] = 1;
    }
}