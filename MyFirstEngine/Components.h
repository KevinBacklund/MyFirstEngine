#pragma once
#include <glm.hpp>
#include <string>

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

struct Texture
{
	unsigned int textureId;
};

struct Mesh
{
	std::string name;
	unsigned int VAO = 0;
	unsigned int VBO = 0;
	size_t vertexCount = 0;
};