// Convert a copy of the original model for Blender versions without COLLADA import.
#include <assimp/Exporter.hpp>
#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <filesystem>
#include <iostream>
int main(int argc, char **argv) {
    if (argc != 3) {
        std::cerr << "dsp-convert-model model.DAE original.glb\n";
        return 2;
    }
    Assimp::Importer importer;
    auto *scene = importer.ReadFile(argv[1], aiProcess_Triangulate | aiProcess_LimitBoneWeights);
    if (!scene) {
        std::cerr << importer.GetErrorString();
        return 1;
    }
    const auto directory = std::filesystem::absolute(argv[1]).parent_path();
    for (unsigned i = 0; i < scene->mNumMaterials; ++i) {
        auto *material = scene->mMaterials[i];
        for (auto type : {aiTextureType_DIFFUSE, aiTextureType_BASE_COLOR}) {
            aiString original;
            if (material->GetTexture(type, 0, &original) == AI_SUCCESS) {
                auto file = directory / std::filesystem::path(original.C_Str()).filename();
                if (std::filesystem::is_regular_file(file)) {
                    aiString resolved(file.string());
                    material->AddProperty(&resolved, AI_MATKEY_TEXTURE(type, 0));
                }
            }
        }
    }
    Assimp::Exporter exporter;
    if (exporter.Export(scene, "glb2", argv[2]) != AI_SUCCESS) {
        std::cerr << exporter.GetErrorString();
        return 1;
    }
    std::cout << "Converted " << scene->mNumMeshes << " meshes; original preserved\n";
}
