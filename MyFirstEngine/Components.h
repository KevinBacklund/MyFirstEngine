#pragma once
#include <glm.hpp>
#include <string>
#include <filesystem>

struct Tag
{
	std::string name;
	std::string Tag;
};

struct Transform
{
	glm::vec3 position = { 0,0,0 };
	glm::vec3 rotation = { 0,0,0 };
	glm::vec3 scale = { 1,1,1 };
};

struct MeshRenderer
{
	std::string meshPath;
	std::string texturePath;
};

struct Player
{
	int playerIndex = 0;
	float moveSpeed = 0.1f;

};

struct CameraComponent
{
	glm::vec3 offset = { 0,0,0 };
	glm::vec3 front = { 0,0,-1 };
	glm::vec3 up = { 0,1,0 };
};

struct Mesh
{
	std::string path;
	unsigned int VAO = 0;
	unsigned int VBO = 0;
	size_t vertexCount = 0;
	std::filesystem::file_time_type lastWriteTime;
};