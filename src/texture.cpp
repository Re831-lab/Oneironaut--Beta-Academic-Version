// texture.cpp - DevIL texture loading (as in the lecture)
#include "game.h"

GLuint loadTexture(const char* filename) {
    ILuint img = 0; ilGenImages(1, &img); ilBindImage(img);
    if (!ilLoadImage((const ILstring)filename)) { ilDeleteImages(1, &img); return 99999; }
    if (!ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE)) { ilDeleteImages(1, &img); return 99999; }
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

void buildTextures(const Level& L) {
    if (texWall)  glDeleteTextures(1, &texWall);
    if (texFloor) glDeleteTextures(1, &texFloor);
    texWall = loadTexture(L.wallTex);
    if (texWall == 99999)  { std::printf("Error loading %s\n", L.wallTex);  std::exit(0); }
    texFloor = loadTexture(L.floorTex);
    if (texFloor == 99999) { std::printf("Error loading %s\n", L.floorTex); std::exit(0); }
}
