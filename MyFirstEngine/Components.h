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


struct Mesh
{
	std::string path;
	unsigned int VAO = 0;
	unsigned int VBO = 0;
	size_t vertexCount = 0;
	std::filesystem::file_time_type lastWriteTime;
};