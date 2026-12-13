#include "SceneLoader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <filesystem>
#include <string>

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

			scene.filePath = filepath;  
			scene.lastWriteTime = std::filesystem::last_write_time(filepath);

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
                    if (!currentObj->tag) currentObj->tag = Tag{};
                    std::getline(iss >> std::ws, currentObj->tag.value().name);
                }
				else if (keyword == "tag" && currentObj) {
					if (!currentObj->tag) currentObj->tag = Tag{};
					std::getline(iss >> std::ws, currentObj->tag.value().Tag);
				}
                else if (keyword == "model" && currentObj) {
                    if (!currentObj->meshRenderer) currentObj->meshRenderer = MeshRenderer{};
                    iss >> currentObj->meshRenderer.value().meshPath;
                }
                else if (keyword == "texture" && currentObj) {
                    iss >> currentObj->meshRenderer.value().texturePath;
                }
                else if (keyword == "playerIndex") {
                    if (!currentObj->player) currentObj->player = Player{};
                    iss >> currentObj->player.value().playerIndex;
                }
                else if (keyword == "moveSpeed") {
                    iss >> currentObj->player.value().moveSpeed;
                }
                else if (keyword == "position" && currentObj) {
                    if (!currentObj->transform) currentObj->transform = Transform{};
                    iss >> currentObj->transform.value().position.x >> currentObj->transform.value().position.y >> currentObj->transform.value().position.z;
                }
                else if (keyword == "scale" && currentObj) {
                    iss >> currentObj->transform.value().scale.x >> currentObj->transform.value().scale.y >> currentObj->transform.value().scale.z;
                }
                else if (keyword == "rotation" && currentObj) {
                    iss >> currentObj->transform.value().rotation.x >> currentObj->transform.value().rotation.y >> currentObj->transform.value().rotation.z;
                }
                else if (keyword == "cameraOffset" && currentObj) {
					if (!currentObj->camera) currentObj->camera = CameraComponent{};
                    iss >> currentObj->camera.value().offset.x >> currentObj->camera.value().offset.y >> currentObj->camera.value().offset.z;
                }
                else if (keyword == "cameraFront" && currentObj) {
                    iss >> currentObj->camera.value().front.x >> currentObj->camera.value().front.y >> currentObj->camera.value().front.z;
                }
                else if (keyword == "cameraUp" && currentObj) {
                    iss >> currentObj->camera.value().up.x >> currentObj->camera.value().up.y >> currentObj->camera.value().up.z;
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

        if (registry.has_component<Player>(e)) 
        {
            auto& player = registry.get_component<Player>(e);
            out << "playerIndex " << player.playerIndex << "\n";
            out << "moveSpeed " << player.moveSpeed << "\n";
        }

        if (registry.has_component<CameraComponent>(e))
        {
            auto& camera = registry.get_component<CameraComponent>(e);
            out << "cameraOffset " << camera.offset.x << " " << camera.offset.y << " " << camera.offset.z << "\n";
            out << "cameraFront " << camera.front.x << " " << camera.front.y << " " << camera.front.z << "\n";
            out << "cameraUp " << camera.up.x << " " << camera.up.y << " " << camera.up.z << "\n";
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
        if (obj.tag)          registry.add_component(e, *obj.tag);
        if (obj.transform)    registry.add_component(e, *obj.transform);
        if (obj.meshRenderer) registry.add_component(e, *obj.meshRenderer);
        if (obj.player)       registry.add_component(e, *obj.player);
    }
}