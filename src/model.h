// model.h
#pragma once
#include "game.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

void loadModelToMeshEntry(MeshEntry& mesh, const char* path);