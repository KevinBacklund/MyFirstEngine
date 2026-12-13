#pragma once
#pragma once
#include "Registry.h"
#include "Components.h" 
#include <unordered_map>
#include <glm.hpp>
#include <string>
#include <vector>
#include <optional>
#include <filesystem>
#include <chrono>

class SceneLoader
{
public:
    struct Object
    {
        std::optional<Tag> tag;
        std::optional<Transform> transform;
        std::optional<MeshRenderer> meshRenderer;
        std::optional<Player> player;
		std::optional<CameraComponent> camera;  
    };

    struct Scene
    {
        std::string sceneName = "Untitled";
		std::string filePath;
        std::vector<Object> sceneObjects;
        glm::vec3 goalLocation{ 0.0f };
        std::vector<glm::vec3> playerStarts;
		std::filesystem::file_time_type lastWriteTime;
    };

    static std::unordered_map<std::string, Scene> LoadScenes();
    static Scene LoadScene(const std::string& filepath);
    static void SaveScene(const std::string& filepath, const Scene& scene, Registry& registry);
    static void PopulateRegistry(const Scene& scene, Registry& registry);
};

