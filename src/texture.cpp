// texture.cpp - DevIL texture loading (as in the lecture)
// The real file format is detected from the first bytes of the file, so a PNG
// that is named ".jpg" (like storm_floor.jpg) still loads correctly.
#include "game.h"

static ILenum sniffType(const char* filename) {
    FILE* fp = std::fopen(filename, "rb");
    if (!fp) return IL_TYPE_UNKNOWN;
    unsigned char h[8] = { 0 };
    std::fread(h, 1, 8, fp);
    std::fclose(fp);
    if (h[0] == 0x89 && h[1] == 'P' && h[2] == 'N' && h[3] == 'G') return IL_PNG;
    if (h[0] == 0xFF && h[1] == 0xD8) return IL_JPG;
    if (h[0] == 'B' && h[1] == 'M') return IL_BMP;
    return IL_TYPE_UNKNOWN;   // let DevIL decide (e.g. TGA)
}

GLuint loadTexture(const char* filename) {
    ILuint img = 0; ilGenImages(1, &img); ilBindImage(img);

    ILenum type = sniffType(filename);
    bool ok = (type != IL_TYPE_UNKNOWN) ? (ilLoad(type, (const ILstring)filename) != 0)
                                        : (ilLoadImage((const ILstring)filename) != 0);
    if (!ok || !ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE)) { ilDeleteImages(1, &img); return 99999; }

    GLuint id = ilutGLBindTexImage();
    if (id == 0) { ilDeleteImages(1, &img); return 99999; }

    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    ilDeleteImages(1, &img);
    glBindTexture(GL_TEXTURE_2D, 0);
    return id;
}

// Never exits: on failure the texture id becomes 0 and the tint colour is used.
void buildTextures(const Level& L) {
    if (texWall)  { glDeleteTextures(1, &texWall);  texWall = 0; }
    if (texFloor) { glDeleteTextures(1, &texFloor); texFloor = 0; }
    texWall = loadTexture(L.wallTex);
    if (texWall == 99999)  { std::printf("Error loading %s (using plain colour)\n", L.wallTex);  texWall = 0; }
    texFloor = loadTexture(L.floorTex);
    if (texFloor == 99999) { std::printf("Error loading %s (using plain colour)\n", L.floorTex); texFloor = 0; }
}