#pragma once
#include <string>
#include <array>
#include <fstream>
#include <sstream>
#include <glad/glad.h>
#include <iostream>
#include <glm.hpp>
#include <filesystem>

class Shader
{
private:
	std::string LoadShader(const char* aPath);
	unsigned int LoadVertexShader(const char* aPath);
	unsigned int LoadFragmentShader(const char* aPath);

public:
	unsigned int myShaderProgram;
	unsigned int oldShaderProgram;
	bool isDirty = false;
	const char* vertexPath;
	const char* fragmentPath;
	std::filesystem::file_time_type vertexLastWriteTime;
	std::filesystem::file_time_type fragmentLastWriteTime;
	void UpdateIfDirty();
	void Initialize(const char* aVertexPath, const char* aFragmentPath);
	void Use();
	void SetUniformVec3(const char* aName, std::array<float, 3> vec);
	void SetUniformVec3(const char* aName, glm::vec3 vec);
	void SetUniformVec4(const char* aName, std::array<float, 4> vec);
	void SetUniformVec4(const char* aName, glm::vec4 vec);
	void SetUniformMat4(const char* aName, glm::mat4 matrix);
	void SetUniformInt(const char* aName, int value);
};

