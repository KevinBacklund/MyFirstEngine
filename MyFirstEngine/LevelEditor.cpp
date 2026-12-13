#pragma once
#include "LevelEditor.h"
#include "imgui.h"
#include <fstream>
#include <cstdio>
#include <filesystem>

LevelEditor::LevelEditor(Registry& reg, SceneLoader::Scene& scene)
    : registry(reg), activeScene(scene)
{
	ScanAssets();
}

void LevelEditor::ScanAssets()
{
    availableMeshes.clear();
    availableTextures.clear();


    if (std::filesystem::exists("../Assets/scenes"))
    {
        for (const auto& entry : std::filesystem::directory_iterator("../Assets/scenes"))
        {
            if (entry.is_regular_file())
            {
                availableScenes.push_back(entry.path().generic_string());
            }
        }
        if (currentScenePath.empty() && !availableScenes.empty())
        {
            currentScenePath = availableScenes[0];
        }
    }

    if (std::filesystem::exists("../Assets/obj")) 
    {
        for (const auto& entry : std::filesystem::recursive_directory_iterator("../Assets/obj")) {
            if (entry.is_regular_file()) {
                availableMeshes.push_back(entry.path().generic_string());
            }
        }
    }

    if (std::filesystem::exists("../Assets/textures"))
    {
        for (const auto& entry : std::filesystem::recursive_directory_iterator("../Assets/textures"))
        {
            if (entry.is_regular_file()) {
                availableTextures.push_back(entry.path().generic_string());
            }
        }
    }
}

void LevelEditor::Draw()
{
    ImGui::Begin("Level Editor");

    const char* preview = currentScenePath.empty() ? "Select Scene..." : currentScenePath.c_str();
    if (ImGui::BeginCombo("Scene", preview)) 
    {
        for (const auto& path : availableScenes)
        {
            bool isSelected = (currentScenePath == path);
            if (ImGui::Selectable(path.c_str(), isSelected))
            {
                currentScenePath = path;
                Reload(); 
            }
            if (isSelected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }



    if (ImGui::Button("Save")) Save();
    ImGui::SameLine();
    if (ImGui::Button("Reload")) Reload();
    ImGui::SameLine();
    if (ImGui::Button("+ Spawn")) 
    {
        Entity e = registry.create_entity();
        registry.add_component(e, Tag{ "New Object", "Default" });
        registry.add_component(e, Transform{});
        Select(e);
    }

    ImGui::Separator();

    ImGui::Text("Entities:");
    registry.for_each<Transform>([&](Entity e, Transform&) {
        std::string label = "Entity " + std::to_string(e);
        if (registry.has_component<Tag>(e)) {
            label = registry.get_component<Tag>(e).name + "##" + std::to_string(e);
        }
        if (ImGui::Selectable(label.c_str(), selected == (int)e)) {
            Select(e);
        }
        });

    ImGui::Separator();


    if (selected != -1)
    {
        Entity e = (Entity)selected;

        if (ImGui::Button("+ Add Component"))
        {
            ImGui::OpenPopup("AddComponentPopup");
        }
        if (ImGui::BeginPopup("AddComponentPopup"))
        {
            if (!registry.has_component<Tag>(e) && ImGui::MenuItem("Tag"))
            {
                registry.add_component(e, Tag{ "New Object", "SceneObject" });
                Select(e);
            }
            if (!registry.has_component<Transform>(e) && ImGui::MenuItem("Transform"))
            {
                registry.add_component(e, Transform{});
            }
            if (!registry.has_component<MeshRenderer>(e) && ImGui::MenuItem("MeshRenderer")) 
            {
                registry.add_component(e, MeshRenderer{ "../Assets/obj/tree.obj", "" });
                Select(e); 
            }
            if (!registry.has_component<Player>(e) && ImGui::MenuItem("Player"))
            {
                registry.add_component(e, Player());
                Select(e);
            }
            if (!registry.has_component<CameraComponent>(e) && ImGui::MenuItem("Camera"))
            {
                registry.add_component(e, CameraComponent{});
                Select(e);
            }
            ImGui::EndPopup();
        }

        ImGui::SameLine();

        if (ImGui::Button("- Remove Component")) 
        {
			ImGui::OpenPopup("RemoveComponentPopup");
		}
        if (ImGui::BeginPopup("RemoveComponentPopup"))
        {
            if (registry.has_component<MeshRenderer>(e) && ImGui::MenuItem("Remove MeshRenderer"))
            {
                registry.remove_component<MeshRenderer>(e);
            }
            if (registry.has_component<Player>(e) && ImGui::MenuItem("Remove Player"))
            {
                registry.remove_component<Player>(e);
            }
			if (registry.has_component<CameraComponent>(e) && ImGui::MenuItem("Remove Camera"))
			{
				registry.remove_component<CameraComponent>(e);
			}
            ImGui::EndPopup();
        }

        ImGui::Separator();

        if (registry.has_component<Tag>(e) && ImGui::CollapsingHeader("tag", ImGuiTreeNodeFlags_DefaultOpen))
        {
            auto& tag = registry.get_component<Tag>(e);
            if (ImGui::InputText("Name", nameBuf, sizeof(nameBuf))) 
            {
                tag.name = nameBuf;
            }
            if (ImGui::InputText("Tag", tagBuf, sizeof(tagBuf)))
            {
                tag.Tag = tagBuf;
            }
        }

        if (registry.has_component<Transform>(e) && ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
        {
            auto& tr = registry.get_component<Transform>(e);
            ImGui::DragFloat3("Position", &tr.position.x, 0.1f);
            ImGui::DragFloat3("Rotation", &tr.rotation.x, 1.0f);
            ImGui::DragFloat3("Scale", &tr.scale.x, 0.05f);
        }

        if (registry.has_component<MeshRenderer>(e) && ImGui::CollapsingHeader("MeshRenderer", ImGuiTreeNodeFlags_DefaultOpen)) 
        {
            auto& mr = registry.get_component<MeshRenderer>(e);

            if (ImGui::BeginCombo("Mesh", mr.meshPath.c_str())) 
            {
                for (const auto& mesh : availableMeshes) 
                {
                    bool isSelected = (mr.meshPath == mesh);
                    if (ImGui::Selectable(mesh.c_str(), isSelected)) 
                    {
                        mr.meshPath = mesh;
                    }
                    if (isSelected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            const char* currentTex = mr.texturePath.empty() ? "None" : mr.texturePath.c_str();
            if (ImGui::BeginCombo("Texture", currentTex))
            {
                if (ImGui::Selectable("None", mr.texturePath.empty())) 
                {
                    mr.texturePath = "";
                }
                for (const auto& tex : availableTextures) {
                    bool isSelected = (mr.texturePath == tex);
                    if (ImGui::Selectable(tex.c_str(), isSelected)) 
                    {
                        mr.texturePath = tex;
                    }
                    if (isSelected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
        }

		if (registry.has_component<Player>(e) && ImGui::CollapsingHeader("Player", ImGuiTreeNodeFlags_DefaultOpen))
		{
			auto& player = registry.get_component<Player>(e);
			ImGui::DragInt("Player Index", &player.playerIndex, 1, 0, 3);
			ImGui::DragFloat("Move Speed", &player.moveSpeed, 0.01f, 0.01f, 10.0f);
		}

		if (registry.has_component<CameraComponent>(e) && ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen))
		{
			auto& camera = registry.get_component<CameraComponent>(e);
			ImGui::DragFloat3("Offset", &camera.offset.x, 0.1f);
			ImGui::DragFloat3("Front", &camera.front.x, 0.1f);
			ImGui::DragFloat3("Up", &camera.up.x, 0.1f);
		}

        ImGui::Separator();

        if (ImGui::Button("Delete Entity") || ImGui::IsKeyPressed(ImGuiKey_Delete))
        {
            registry.destroy_entity(e);
            selected = -1;
        }
    }
	ImGui::End();
}

void LevelEditor::Select(Entity e) 
{
    selected = (int)e;
    if (registry.has_component<Tag>(e))
    {
        std::snprintf(nameBuf, sizeof(nameBuf), "%s", registry.get_component<Tag>(e).name.c_str());
        std::snprintf(tagBuf, sizeof(tagBuf), "%s", registry.get_component<Tag>(e).Tag.c_str());
    }
    if (registry.has_component<MeshRenderer>(e)) 
    {
        auto& mr = registry.get_component<MeshRenderer>(e);
        std::snprintf(meshBuf, sizeof(meshBuf), "%s", mr.meshPath.c_str());
        std::snprintf(texBuf, sizeof(texBuf), "%s", mr.texturePath.c_str());
    }
}

void LevelEditor::Save() 
{
    SceneLoader::SaveScene(currentScenePath, activeScene, registry);
}

void LevelEditor::Reload() 
{
    selected = -1;
    activeScene = SceneLoader::LoadScene(currentScenePath);
    SceneLoader::PopulateRegistry(activeScene, registry);
}