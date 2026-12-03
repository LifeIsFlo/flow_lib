#pragma once
#include "data_registry.h"
#include "render/material.h"
#include "model.h"
#include "render/sprite.h"

namespace flow
{
    class AssetDatabase
    {
        DataRegistry<Model> _models;
        DataRegistry<Sprite> _sprites;
        DataRegistry<Material> _materials;

    public:
        ~AssetDatabase();
        Model* LoadModel(const std::string& assetLocation);
        Material* LoadMaterial(const std::string& assetLocation);
        Sprite* LoadSprite(const std::string& assetLocation);

        bool AssetPathExists(const std::string& assetLocation);

        template <typename T>
        bool AssetLoaded(const std::string& assetLocation)
        {
            return DataRegistry<T>::registry.contains(assetLocation);
        }
    };
}
