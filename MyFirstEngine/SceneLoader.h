#pragma once
#pragma once
#include "Registry.h"
#include "Components.h" 
#include <unordered_map>
#include <glm.hpp>
#include <string>
#include <vector>

class SceneLoader
{
public:
    struct Object
    {
        std::string name;
        std::string meshPath;
        std::string texturePath;
        glm::vec3 position{ 0.0f };
        glm::vec3 scale{ 1.0f };
        glm::vec3 rotation{ 0.0f };
    };

    struct Scene
    {
        std::string sceneName = "Untitled";
        std::vector<Object> sceneObjects;
        glm::vec3 goalLocation{ 0.0f };
        std::vector<glm::vec3> playerStarts;
    };

    static std::unordered_map<std::string, Scene> LoadScenes();
    static Scene LoadScene(const std::string& filepath);
    static void SaveScene(const std::string& filepath, const Scene& scene, Registry& registry);
    static void PopulateRegistry(const Scene& scene, Registry& registry);
};

