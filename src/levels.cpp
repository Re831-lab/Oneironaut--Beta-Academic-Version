// levels.cpp - procedural maze generator + data-driven level definitions
#include "game.h"

// Recursive-backtracker maze, extra loops, BFS to place the gate at the farthest cell,
// lamps placed at junctions / dead ends.  '#'=wall 'S'=start 'G'=gate 'L'=lamp '.'=floor
std::vector<std::string> genMaze(int w, int h, unsigned seed, int loops) {
    rngState = seed;
    std::vector<std::string> g(h, std::string(w, '#'));
    std::vector<std::pair<int, int> > st;
    g[1][1] = '.'; st.push_back(std::make_pair(1, 1));
    const int dx[4] = { 2, -2, 0, 0 }, dy[4] = { 0, 0, 2, -2 };
    while (!st.empty()) {
        int x = st.back().first, y = st.back().second, opts[4], n = 0;
        for (int k = 0; k < 4; k++) {
            int nx = x + dx[k], ny = y + dy[k];
            if (nx > 0 && ny > 0 && nx < w - 1 && ny < h - 1 && g[ny][nx] == '#') opts[n++] = k;
        }
        if (!n) { st.pop_back(); continue; }
        int k = opts[rnd() % n];
        g[y + dy[k] / 2][x + dx[k] / 2] = '.'; g[y + dy[k]][x + dx[k]] = '.';
        st.push_back(std::make_pair(x + dx[k], y + dy[k]));
    }
    for (int tries = 0; loops > 0 && tries < 4000; tries++) {
        int x = 1 + rnd() % (w - 2), y = 1 + rnd() % (h - 2);
        if (g[y][x] != '#') continue;
        bool hor = (x % 2 == 0 && y % 2 == 1), ver = (x % 2 == 1 && y % 2 == 0);
        if (!hor && !ver) continue;
        g[y][x] = '.'; loops--;
    }
    std::vector<int> dist(w * h, -1);
    std::vector<std::pair<int, int> > q; q.push_back(std::make_pair(1, 1)); dist[1 * w + 1] = 0;
    int fx = 1, fy = 1;
    for (size_t i = 0; i < q.size(); i++) {
        int x = q[i].first, y = q[i].second;
        if (dist[y * w + x] > dist[fy * w + fx]) { fx = x; fy = y; }
        const int ax[4] = { 1, -1, 0, 0 }, ay[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) {
            int nx = x + ax[k], ny = y + ay[k];
            if (g[ny][nx] != '#' && dist[ny * w + nx] < 0) { dist[ny * w + nx] = dist[y * w + x] + 1; q.push_back(std::make_pair(nx, ny)); }
        }
    }
    g[1][1] = 'S'; g[fy][fx] = 'G';
    std::vector<std::pair<int, int> > ls;
    for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) {
        if (g[y][x] != '.') continue;
        int open = (g[y][x + 1] != '#') + (g[y][x - 1] != '#') + (g[y + 1][x] != '#') + (g[y - 1][x] != '#');
        if (open == 2) continue;
        bool tooClose = false;
        for (size_t i = 0; i < ls.size(); i++)
            if (abs(ls[i].first - x) < 4 && abs(ls[i].second - y) < 4) { tooClose = true; break; }
        if (!tooClose) { ls.push_back(std::make_pair(x, y)); g[y][x] = 'L'; }
    }
    return g;
}

void initLevels() {
    Level a;
    a.name = "THE CALM"; a.owner = "an old man who never said goodbye";
    a.fragment = "He kept walking the same road, hoping it would end differently.";
    a.thought = "I know I'm dreaming. So why can't I wake up?";
    a.whisper = "This place remembers you."; a.outro = "He never reached the end of the road. She did.";
    a.w = 17; a.h = 13; a.seed = 7; a.loops = 8;
    setc(a.sky, 0.98f, 0.78f, 0.60f); setc(a.wallTint, 0.95f, 0.85f, 0.75f);
    setc(a.floorTint, 0.85f, 0.75f, 0.65f); setc(a.lightCol, 1.0f, 0.85f, 0.60f);
    a.drain = 0.10f; a.cycleColors = false; a.storm = false; a.decor = 0;
    a.wallTex = "media/calm_wall.jpg"; a.floorTex = "media/calm_floor.jpg";
    levels.push_back(a);

    Level b = a;
    b.name = "THE COLORS"; b.owner = "a painter afraid to forget";
    b.fragment = "Colors drift when no one is looking. She stopped looking.";
    b.thought = "Another dream. Not mine. Why do I keep arriving in other people's?";
    b.whisper = "The colors are leaving."; b.outro = "Colors never vanish. People simply stop looking.";
    b.w = 21; b.h = 15; b.seed = 23; b.loops = 10;
    setc(b.sky, 0.55f, 0.50f, 0.82f); setc(b.wallTint, 0.75f, 0.70f, 0.90f);
    setc(b.floorTint, 0.65f, 0.70f, 0.85f); setc(b.lightCol, 1, 1, 1);
    b.drain = 0.13f; b.cycleColors = true; b.decor = 1;
    b.wallTex = "media/colors_wall.jpg"; b.floorTex = "media/colors_floor.jpg";
    levels.push_back(b);

    Level c = a;
    c.name = "THE STORM"; c.owner = "a boy who never spoke of the storm";
    c.fragment = "Whatever you run back to... will be waiting.";
    c.thought = "Every dream I leave, I take something with me. What is it?";
    c.whisper = "It is waiting here."; c.outro = "Running back only feeds the storm.";
    c.w = 25; c.h = 17; c.seed = 91; c.loops = 12;
    setc(c.sky, 0.12f, 0.14f, 0.21f); setc(c.wallTint, 0.35f, 0.40f, 0.50f);
    setc(c.floorTint, 0.25f, 0.28f, 0.35f); setc(c.lightCol, 0.70f, 0.80f, 1.0f);
    c.drain = 0.16f; c.cycleColors = false; c.storm = true; c.decor = 2;
    c.wallTex = "media/storm_wall.jpg"; c.floorTex = "media/storm_floor.jpg";
    levels.push_back(c);
}