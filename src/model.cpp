// model.cpp - loads the arm model with Assimp into a VBO + IBO
#include "model.h"

void loadModelToMeshEntry(MeshEntry& mesh, const char* path) {
    Assimp::Importer importer;

    const aiScene* scene = importer.ReadFile(
        path,
        aiProcess_Triangulate |
        aiProcess_FlipUVs |
        aiProcess_GenSmoothNormals |
        aiProcess_PreTransformVertices |
        aiProcess_JoinIdenticalVertices
    );

    if (!scene || !scene->mRootNode || scene->mNumMeshes == 0) {
        std::printf("Assimp error: %s\n", importer.GetErrorString());
        return;
    }

    if (mesh.vbo) glDeleteBuffers(1, &mesh.vbo);
    if (mesh.ibo) glDeleteBuffers(1, &mesh.ibo);
    if (mesh.textureID != 0 && mesh.textureID != 99999) glDeleteTextures(1, &mesh.textureID);
    mesh.vbo = 0; mesh.ibo = 0; mesh.numIndices = 0; mesh.textureID = 0;

    std::vector<float> vertexData;
    std::vector<unsigned int> indices;

    // Auto-orientation: the longest axis of the model becomes "forward" (-Z) and the
    // end with more vertices (the fingers) is treated as the hand end.
    float rmin[3] = {  999999.0f,  999999.0f,  999999.0f };
    float rmax[3] = { -999999.0f, -999999.0f, -999999.0f };
    for (unsigned int m = 0; m < scene->mNumMeshes; m++) {
        aiMesh* part = scene->mMeshes[m];
        for (unsigned int i = 0; i < part->mNumVertices; i++) {
            float p[3] = { part->mVertices[i].x, part->mVertices[i].y, part->mVertices[i].z };
            for (int a = 0; a < 3; a++) {
                rmin[a] = std::min(rmin[a], p[a]);
                rmax[a] = std::max(rmax[a], p[a]);
            }
        }
    }
    float ext[3] = { rmax[0] - rmin[0], rmax[1] - rmin[1], rmax[2] - rmin[2] };

    int order[3] = { 0, 1, 2 };
    std::sort(order, order + 3, [&](int a, int b) { return ext[a] > ext[b]; });
    int axLen = order[0];   // arm length -> forward
    int axUp  = order[2];   // thickness  -> up

    int lowCount = 0, highCount = 0;
    float lowLimit  = rmin[axLen] + ext[axLen] * 0.25f;
    float highLimit = rmax[axLen] - ext[axLen] * 0.25f;
    for (unsigned int m = 0; m < scene->mNumMeshes; m++) {
        aiMesh* part = scene->mMeshes[m];
        for (unsigned int i = 0; i < part->mNumVertices; i++) {
            const aiVector3D& v = part->mVertices[i];
            float c = (axLen == 0) ? v.x : (axLen == 1 ? v.y : v.z);
            if (c <= lowLimit)  lowCount++;
            if (c >= highLimit) highCount++;
        }
    }

    float f[3] = { 0, 0, 0 }, u[3] = { 0, 0, 0 };
    f[axLen] = (highCount >= lowCount) ? 1.0f : -1.0f;
    u[axUp]  = 1.0f;
    float r[3] = {                       // r = f x u  (proper rotation, no mirroring)
        f[1] * u[2] - f[2] * u[1],
        f[2] * u[0] - f[0] * u[2],
        f[0] * u[1] - f[1] * u[0]
    };

    auto orient = [&](float a, float b, float c, float& ox, float& oy, float& oz) {
        ox =  a * r[0] + b * r[1] + c * r[2];
        oy =  a * u[0] + b * u[1] + c * u[2];
        oz = -(a * f[0] + b * f[1] + c * f[2]);
    };

    float mn[3] = {  999999.0f,  999999.0f,  999999.0f };
    float mx[3] = { -999999.0f, -999999.0f, -999999.0f };
    for (unsigned int m = 0; m < scene->mNumMeshes; m++) {
        aiMesh* part = scene->mMeshes[m];
        for (unsigned int i = 0; i < part->mNumVertices; i++) {
            float o[3];
            orient(part->mVertices[i].x, part->mVertices[i].y, part->mVertices[i].z, o[0], o[1], o[2]);
            for (int a = 0; a < 3; a++) { mn[a] = std::min(mn[a], o[a]); mx[a] = std::max(mx[a], o[a]); }
        }
    }

    float maxDimension = std::max(mx[0] - mn[0], std::max(mx[1] - mn[1], mx[2] - mn[2]));
    if (maxDimension < 0.0001f) { std::printf("Error: Invalid model dimensions!\n"); return; }

    float modelScale = 1.0f / maxDimension;     // normalise to a unit-size model
    float mid[3] = { (mn[0] + mx[0]) * 0.5f, (mn[1] + mx[1]) * 0.5f, (mn[2] + mx[2]) * 0.5f };

    for (unsigned int m = 0; m < scene->mNumMeshes; m++) {
        aiMesh* part = scene->mMeshes[m];
        unsigned int vertexOffset = (unsigned int)(vertexData.size() / 8);

        for (unsigned int i = 0; i < part->mNumVertices; i++) {
            float x, y, z;
            orient(part->mVertices[i].x, part->mVertices[i].y, part->mVertices[i].z, x, y, z);
            vertexData.push_back((x - mid[0]) * modelScale);
            vertexData.push_back((y - mid[1]) * modelScale);
            vertexData.push_back((z - mid[2]) * modelScale);

            if (part->mNormals) {
                float nx, ny, nz;
                orient(part->mNormals[i].x, part->mNormals[i].y, part->mNormals[i].z, nx, ny, nz);
                float len = sqrtf(nx * nx + ny * ny + nz * nz);
                if (len > 0.0001f) { nx /= len; ny /= len; nz /= len; }
                vertexData.push_back(nx); vertexData.push_back(ny); vertexData.push_back(nz);
            } else {
                vertexData.push_back(0.0f); vertexData.push_back(1.0f); vertexData.push_back(0.0f);
            }

            if (part->mTextureCoords[0]) {
                vertexData.push_back(part->mTextureCoords[0][i].x);
                vertexData.push_back(part->mTextureCoords[0][i].y);
            } else {
                vertexData.push_back(0.0f); vertexData.push_back(0.0f);
            }
        }

        for (unsigned int i = 0; i < part->mNumFaces; i++) {
            const aiFace& face = part->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(vertexOffset + face.mIndices[j]);
        }
    }

    mesh.numIndices = (int)indices.size();

    glGenBuffers(1, &mesh.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, vertexData.size() * sizeof(float), vertexData.data(), GL_STATIC_DRAW);

    glGenBuffers(1, &mesh.ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    mesh.textureID = loadTexture("models/Hands_Left_AlbedoTransparency.png");
    if (mesh.textureID == 99999) {
        std::printf("Warning: arm texture not found. Using default colour.\n");
        mesh.textureID = 0;
    }

    std::printf("Arm model: %u meshes, %zu vertices, %d indices\n",
                scene->mNumMeshes, vertexData.size() / 8, mesh.numIndices);
}