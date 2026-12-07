#pragma once
#include "Registry.h"
#include "SceneLoader.h"
#include "Components.h"
#include <string>

class LevelEditor {
    Registry& registry;
	SceneLoader::Scene& activeScene;

    int selected = -1;
    std::string currentScenePath = "";
    char meshBuf[128] = "";
    char texBuf[128] = "";
    char nameBuf[128] = "";
    char tagBuf[128] = "";

    std::vector<std::string> availableScenes;
    std::vector<std::string> availableMeshes;
    std::vector<std::string> availableTextures;

    void ScanAssets();
    void Select(Entity e);
    void Save();

public:
    LevelEditor(Registry& reg, SceneLoader::Scene& scene);
    void Draw();
    void Reload();

};
