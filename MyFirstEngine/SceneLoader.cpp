#include "SceneLoader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <filesystem>

std::unordered_map <std::string, SceneLoader::Scene> SceneLoader::LoadScenes()
{
	std::unordered_map <std::string, SceneLoader::Scene> result;
    for (const auto& entry : std::filesystem::directory_iterator("../Assets/scenes/"))
    {
        Scene scene = LoadScene(entry.path().string());
        result[scene.sceneName] = scene;
        std::cout << "Loaded Scene: " << scene.sceneName << std::endl;
    }
    return result;
}

SceneLoader::Scene SceneLoader::LoadScene(const std::string& filepath)
{
    std::ifstream file(filepath);
    std::string line;
    Scene scene;

    if (!file.is_open())
    {
        std::cerr << "Error: Could not open file " << filepath << "\n";
        return scene;
    }

    while (std::getline(file, line))
    {
        std::stringstream ss(line);
        std::string prefix;
        if (!(ss >> prefix)) continue;

        if (prefix == "sceneName") {
            file >> scene.sceneName;
        }
        else if (prefix == "sceneObject")
        {
            std::ifstream file(filepath);
            if (!file.is_open()) {
                std::cerr << "Failed to open scene file: " << filepath << "\n";
                return scene;
            }

            std::string line;
            Object* currentObj = nullptr;

            while (std::getline(file, line))
            {
                std::istringstream iss(line);
                std::string keyword;
                if (!(iss >> keyword)) continue;

                if (keyword == "sceneName") {
                    iss >> scene.sceneName;
                }
                else if (keyword == "sceneObject") {
                    scene.sceneObjects.emplace_back();
                    currentObj = &scene.sceneObjects.back();
                }
                else if (keyword == "name" && currentObj) {
                    std::getline(iss >> std::ws, currentObj->name);
                }
                else if (keyword == "model" && currentObj) {
                    iss >> currentObj->meshPath;
                }
                else if (keyword == "texture" && currentObj) {
                    iss >> currentObj->texturePath;
                }
                else if (keyword == "position" && currentObj) {
                    iss >> currentObj->position.x >> currentObj->position.y >> currentObj->position.z;
                }
                else if (keyword == "scale" && currentObj) {
                    iss >> currentObj->scale.x >> currentObj->scale.y >> currentObj->scale.z;
                }
                else if (keyword == "rotation" && currentObj) {
                    iss >> currentObj->rotation.x >> currentObj->rotation.y >> currentObj->rotation.z;
                }
                else if (keyword == "playerStart") {
                    glm::vec3 start;
                    iss >> start.x >> start.y >> start.z;
                    scene.playerStarts.push_back(start);
                }
                else if (keyword == "goal") {
                    iss >> scene.goalLocation.x >> scene.goalLocation.y >> scene.goalLocation.z;
                }
            }

            return scene;
        }
    }
}

void SceneLoader::SaveScene(const std::string& filepath, const Scene& scene, Registry& registry)
{
    std::ofstream out(filepath);
    if (!out.is_open()) 
    {
        std::cerr << "Error: Could not open file for saving: " << filepath << "\n";
        return;
    }

    out << "sceneName " << scene.sceneName << "\n\n";

    registry.for_each<Transform>([&](Entity e, Transform& t)
        {
        out << "sceneObject\n";

        if (registry.has_component<Tag>(e)) 
        {
            auto& tag = registry.get_component<Tag>(e);
            if (!tag.name.empty()) out << "name " << tag.name << "\n";
            if (!tag.Tag.empty())  out << "tag " << tag.Tag << "\n";
        }

        if (registry.has_component<MeshRenderer>(e)) 
        {
            auto& mr = registry.get_component<MeshRenderer>(e);
            if (!mr.meshPath.empty())    out << "model " << mr.meshPath << "\n";
            if (!mr.texturePath.empty()) out << "texture " << mr.texturePath << "\n";
        }
        out << "position " << t.position.x << " " << t.position.y << " " << t.position.z << "\n";
        out << "scale " << t.scale.x << " " << t.scale.y << " " << t.scale.z << "\n";
        out << "rotation " << t.rotation.x << " " << t.rotation.y << " " << t.rotation.z << "\n\n";
        });

    for (const auto& start : scene.playerStarts) 
    {
        out << "playerStart " << start.x << " " << start.y << " " << start.z << "\n";
    }
    if (!scene.playerStarts.empty()) out << "\n";

    out << "goal " << scene.goalLocation.x << " "
        << scene.goalLocation.y << " "
        << scene.goalLocation.z << "\n";
}

void SceneLoader::PopulateRegistry(const Scene& scene, Registry& registry)
{
    registry.clear();
    for (const auto& obj : scene.sceneObjects) 
    {
        Entity e = registry.create_entity();
        std::string objName = obj.name.empty()
            ? std::filesystem::path(obj.meshPath).stem().string()
            : obj.name;

        registry.add_component(e, Tag{ objName, "SceneObject" });
        registry.add_component(e, Transform{ obj.position, obj.rotation, obj.scale });
        registry.add_component(e, MeshRenderer{ obj.meshPath, obj.texturePath });
    }
}