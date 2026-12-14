#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <iostream>
#include <glad/glad.h>
#include <glfw3.h>
#include <array>
#include "Shader.h"
#include "glm.hpp"
#include "ObjectLoader.h"
#include <unordered_map>
#include "Camera.h"
#include "InputSystem.h"
#include "SceneLoader.h"
#include "Registry.h"
#include "Components.h"
#include "LevelEditor.h"
#include <filesystem>
#include <Windows.h>

#define STB_IMAGE_IMPLEMENTATION
#include "TextureCache.h"

int width, height;
float aspectRatio;
Shader* myShader;
GLFWwindow* window;
InputSystem* activeInput;
InputSystem* editorInput = new InputSystem();

std::chrono::high_resolution_clock::time_point lastFrameTime = std::chrono::high_resolution_clock::now();
float deltaTime = 0.0f;

std::vector <std::array<bool, InputSystem::Actions::Count>> recordedInputs;
bool isRecording = false;
bool isReplaying = false;
int replayIndex = 0;

bool ortho = false;
bool isSplitScreen = false;
bool isEditorMode = true;
int activePlayerCount = 1;
int currentScene = 1;

CameraComponent* playerCamera;
CameraComponent* activeCamera;
Transform* activeCameraTransform;
Entity playerOne;

std::unordered_map<std::string, Mesh> loadedMeshes;
std::unordered_map <std::string, SceneLoader::Scene> loadedScenes;

SceneLoader::Scene activeScene;

Registry reg;
Registry savedState;
bool hasSavedState = false;

LevelEditor editor(reg, activeScene);

const char* dllName = "../bin/x64/Debug/Logic.dll";
const char* tempDllName = "../bin/x64/Debug/logic_temp.dll";

typedef void(*LogicFunction)();

struct  GameCode
{
	HMODULE dll = nullptr;
	std::filesystem::file_time_type lastWriteTime;
	LogicFunction codeHotReloadTest = nullptr;
};

GameCode gameCode;


void loadGameCode(GameCode& gameCode, const char* sourceDLL, const char* tempDLL)
{
	if (gameCode.dll)
	{
		FreeLibrary(gameCode.dll);
		gameCode.dll = nullptr;
		gameCode.codeHotReloadTest = nullptr;
	}
	CopyFileA(sourceDLL, tempDLL, FALSE);
	gameCode.dll = LoadLibraryA(tempDLL);
	if (gameCode.dll)
	{
		gameCode.codeHotReloadTest = (LogicFunction)GetProcAddress(gameCode.dll, "codeHotReloadTest");

		std::error_code ec;
		for (int i = 0; i < 25; ++i)
		{
			auto writeTime = std::filesystem::last_write_time(sourceDLL, ec);
			if (!ec)
			{
				gameCode.lastWriteTime = writeTime;
				break;
			}
		}

		if (ec)
		{
			gameCode.lastWriteTime = std::filesystem::last_write_time(tempDLL, ec);
		}
	}
	else
	{
		std::cerr << "Failed to load DLL: " << GetLastError() << std::endl;
	}
}

GLenum CheckError()
{
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR)
	{
		std::string error;
		switch (errorCode)
		{
		case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
		case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
		case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
		case GL_STACK_OVERFLOW:                error = "STACK_OVERFLOW"; break;
		case GL_STACK_UNDERFLOW:               error = "STACK_UNDERFLOW"; break;
		case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
		case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
		}
		std::cerr << error << std::endl;
	}
	return errorCode;
}

void saveState()
{
	savedState = reg;
	hasSavedState = true;
}

void loadState()
{ 
	if (hasSavedState)
	{
		reg = savedState;
		if (auto playerOpt = reg.find_entity<Player>())
		{
			playerOne = *playerOpt;
			if (!reg.has_component<CameraComponent>(playerOne))
			{
				reg.add_component(playerOne, CameraComponent{ glm::vec3(0.0f, 5.0f, 10.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f) });
			}
			playerCamera = &reg.get_component<CameraComponent>(playerOne);
		}
		activeCamera = &reg.get_component<CameraComponent>(playerOne);
		activeCameraTransform = &reg.get_component<Transform>(playerOne);
	}
}


void updateDeltaTime()
{
	auto currentFrameTime = std::chrono::high_resolution_clock::now();
	deltaTime = std::chrono::duration<float>(currentFrameTime - lastFrameTime).count();
	lastFrameTime = currentFrameTime;
}

unsigned int CreateSolidColorTexture(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255)
{
	unsigned int textureID;
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);

	unsigned char pixelData[4] = { r, g, b, a };

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixelData);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glBindTexture(GL_TEXTURE_2D, 0); 
	return textureID;
}

void renderObj(Entity entity, const Transform transform, MeshRenderer& mr)
{

	Mesh& mesh = loadedMeshes[mr.meshPath];

	myShader->SetUniformVec3("offset", transform.position);
	myShader->SetUniformVec3("scale", transform.scale);
	myShader->SetUniformVec3("rotation", glm::radians(transform.rotation));

	GLuint texID = TextureCache::GetTexture(mr.texturePath);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texID);

	glBindVertexArray(mesh.VAO);
	glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
	glBindVertexArray(0);
}

void renderScene(Shader* shader)
{
	shader->SetUniformMat4("projection", glm::perspective(glm::radians(45.0f), aspectRatio, 0.1f, 100.0f));
	shader->SetUniformMat4("view", Camera::getViewMatrix(*activeCamera, *activeCameraTransform));
	shader->SetUniformVec3("lightDirection", glm::vec3(0.0f, -1.0f, -1.0f));


	reg.for_each<Transform, MeshRenderer>([](Entity entity, Transform& transform, MeshRenderer& mr)
	{
		renderObj(entity, transform, mr);
    });;

}

void cameraMovement()
{
	float moveSpeed = 0.1f;

	if (!isEditorMode) moveSpeed = reg.get_component<Player>(playerOne).moveSpeed;

	glm::vec3 flatForward = { activeCamera->front.x, 0.0f, activeCamera->front.z };

	glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
	glm::vec3 flatRight = glm::normalize(glm::cross(flatForward, worldUp));

	glm::vec3 moveDirection(0.0f);

	if (activeInput->IsActionHeld(InputSystem::MoveForward)) moveDirection += flatForward;
	if (activeInput->IsActionHeld(InputSystem::MoveBack))    moveDirection -= flatForward;
	if (activeInput->IsActionHeld(InputSystem::MoveRight))   moveDirection += flatRight;
	if (activeInput->IsActionHeld(InputSystem::MoveLeft))    moveDirection -= flatRight;
	if (activeInput->IsActionHeld(InputSystem::MoveUp))      moveDirection += worldUp;
	if (activeInput->IsActionHeld(InputSystem::MoveDown))    moveDirection -= worldUp;

	activeCameraTransform->position += moveDirection * moveSpeed;


	//activeCamera->moveLookDirection(activeInput->GetMouseDelta());

}

void playerMovement(Entity player)
{
	glm::vec3 flatForward = { reg.get_component<CameraComponent>(player).front.x, 0.0f, reg.get_component<CameraComponent>(player).front.z };

	glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
	glm::vec3 flatRight = glm::normalize(glm::cross(flatForward, worldUp));

	glm::vec3 moveDirection(0.0f);

	if (activeInput->IsActionHeld(InputSystem::MoveForward)) moveDirection += flatForward;
	if (activeInput->IsActionHeld(InputSystem::MoveBack))    moveDirection -= flatForward;
	if (activeInput->IsActionHeld(InputSystem::MoveRight))   moveDirection += flatRight;
	if (activeInput->IsActionHeld(InputSystem::MoveLeft))    moveDirection -= flatRight;

	reg.get_component<Transform>(player).position += moveDirection * reg.get_component<Player>(player).moveSpeed;

}

void swapToScene(SceneLoader::Scene scene)
{
	activeScene = scene;

	reg.clear();
	SceneLoader::PopulateRegistry(activeScene, reg);
}

void startRecording()
{
	if (isRecording)
	{
		isRecording = false;
		return;
	}
	recordedInputs.clear();
	isRecording = true;
	isReplaying = false;
	replayIndex = 0;
	saveState();
}

void startReplaying()
{
	if (!recordedInputs.empty())
	{
		isReplaying = true;
		isRecording = false;
		replayIndex = 0;
		loadState();
	}
	else
	{
		std::cout << "No recorded inputs to replay." << std::endl;
	}
}

void executeInputActions()
{
	playerMovement(playerOne);

	if (activeInput->IsActionPressed(InputSystem::Actions::ToggleSplitScreen))
	{
		isSplitScreen = !isSplitScreen;
		activePlayerCount = isSplitScreen ? 2 : 1;
	}

	if (activeInput->IsActionPressed(InputSystem::Actions::SwapScene))
	{
		switch (currentScene)
		{
		case 1:
			swapToScene(loadedScenes["SceneTwo"]);
			currentScene = 2;
			break;
		case 2:
			swapToScene(loadedScenes["SceneThree"]);
			currentScene = 3;
			break;
		case 3:
			swapToScene(loadedScenes["SceneOne"]);
			currentScene = 1;
			break;
		default:
			break;
		}
	}
	if (activeInput->IsActionPressed(InputSystem::Actions::SaveState))
	{
		saveState();
	}
	if (activeInput->IsActionPressed(InputSystem::Actions::LoadState))
	{
		loadState();
	}
	if (!isReplaying && activeInput->IsActionPressed(InputSystem::Actions::RecordInput))
	{
		startRecording();
	}
	if (!isReplaying && activeInput->IsActionPressed(InputSystem::Actions::ReplayInput))
	{
		startReplaying();
	}
}

void gameUpdate()
{
	float viewPortWidth = width / activePlayerCount;
	aspectRatio = viewPortWidth / height;

	for (int i = 0; i < activePlayerCount; i++)
	{
		glViewport(i * viewPortWidth, 0, viewPortWidth, height);

		executeInputActions();

		//glm::vec3 cameraPos = activeCamera.position;
		//reg.get_component<Transform>(playerOne).position = { cameraPos.x, -4, cameraPos.z - 8 };

	}
}

void editorUpdate()
{
	cameraMovement();

}

void hotReload()
{
	for (auto& [path, mesh] : loadedMeshes)
	{
		auto currentWriteTime = std::filesystem::last_write_time(path);
		if (currentWriteTime > mesh.lastWriteTime)
		{
			std::cout << "Reloading mesh: " << path << std::endl;
			loadedMeshes[path] = ObjectLoader().MyLoadObject(path);
		}
	}
	for (auto& [sceneName, scene] : loadedScenes)
	{
		auto currentWriteTime = std::filesystem::last_write_time(scene.filePath);
		if (currentWriteTime > scene.lastWriteTime)
		{
			std::cout << "Reloading scene: " << sceneName << std::endl;
			loadedScenes[sceneName] = SceneLoader::LoadScene(scene.filePath);
			editor.Reload();
		}
	}
	for (auto& [path, texID] : TextureCache::cache)
	{
		auto currentWriteTime = std::filesystem::last_write_time(path);
		if (currentWriteTime > TextureCache::lastWriteTimes[path])
		{
			std::cout << "Reloading texture: " << path << std::endl;
			TextureCache::cache.erase(path);
			TextureCache::lastWriteTimes.erase(path);
		}
	}

	if (std::filesystem::last_write_time(myShader->vertexPath) > myShader->vertexLastWriteTime 
		|| std::filesystem::last_write_time(myShader->fragmentPath) > myShader->fragmentLastWriteTime)
	{
		std::cout << "Reloading shaders..." << std::endl;
		myShader->isDirty = true;
	}

	std::error_code ec;
	if (std::filesystem::last_write_time(dllName, ec) > gameCode.lastWriteTime)
	{
		std::cout << "Hot reloading game code..." << std::endl;
		loadGameCode(gameCode, dllName, tempDllName);

		if (gameCode.codeHotReloadTest)
		{
			gameCode.codeHotReloadTest();
		}
	}
	if (ec)
	{
		std::cerr << "Error checking DLL write time: " << ec.message() << std::endl;
	}

}



int main()
{
	std::cout << "Looking in: " << std::filesystem::current_path() << "\n";
	loadGameCode(gameCode, dllName, tempDllName);

	if (!glfwInit())
		return -1;

	width = 800;
	height = 600;
	aspectRatio = width / height;

	std::array<float, 4> roofColor = { 1.0f, 1.0f, 1.0f, 1.0f };

	window = glfwCreateWindow(width, height, "My First Engine", NULL, NULL);
	if (!window)
	{
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	gladLoadGL();

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; 

	ImGui::StyleColorsDark();


	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330");

	glEnable(GL_CULL_FACE);
	glEnable(GL_DEPTH_TEST);

	myShader = new Shader();
	myShader->Initialize("VertexShader.glsl", "FragmentShader.glsl");
	myShader->Use();

	//glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	CheckError();

	unsigned int solidColorTex = CreateSolidColorTexture(255, 0, 0);

	loadedMeshes = ObjectLoader().LoadObjects("../Assets/obj/", "MyObjectLoader");
	loadedScenes = SceneLoader().LoadScenes();
	activeScene = loadedScenes["SceneOne"];

	InputSystem* playerInput = new InputSystem;

	activeInput = playerInput;

	editorInput->BindAction(InputSystem::Actions::MoveUp, GLFW_KEY_SPACE);
	editorInput->BindAction(InputSystem::Actions::MoveDown, GLFW_KEY_LEFT_SHIFT);
	CameraComponent* editorCamera;
	editorCamera = new CameraComponent{ glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f) };
	activeCamera = editorCamera;
	Transform* editorCameraTransform = new Transform{ glm::vec3(0.0f, 5.0f, 10.0f), glm::vec3(0.0f), glm::vec3(1.0f) };	
	activeCameraTransform = editorCameraTransform;

	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);

	SceneLoader::PopulateRegistry(activeScene, reg);

	if (auto playerOpt = reg.find_entity<Player>())
	{
		playerOne = *playerOpt;
		if (!reg.has_component<CameraComponent>(playerOne))
		{
			reg.add_component(playerOne, CameraComponent{ glm::vec3(0.0f, 5.0f, 10.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f) });
		}
		playerCamera = &reg.get_component<CameraComponent>(playerOne);
	}

	float timeSinceLastHotReload = 0.0f;

	while (!glfwWindowShouldClose(window))
	{
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


		timeSinceLastHotReload += deltaTime;

		if (timeSinceLastHotReload >= 1.0f)
		{
			hotReload();
			timeSinceLastHotReload = 0.0f;
		}

		myShader->UpdateIfDirty();

		if (isReplaying)
		{
			if (replayIndex < recordedInputs.size())
			{
				activeInput->actionsCurrent = recordedInputs[replayIndex];
				if (replayIndex > 0)
				{
					activeInput->actionsPrevious = recordedInputs[replayIndex - 1];
				}
				replayIndex++;
			}
			else
			{
				isReplaying = false;
				replayIndex = 0;
			}
		}
		else
		{
			activeInput->ProccesInput(window);
		}

		if (isRecording)
		{
			recordedInputs.push_back(activeInput->actionsCurrent);
		}

		if (!isRecording && !isReplaying && activeInput->IsActionPressed(InputSystem::Actions::ToggleEditorMode))
		{
			if (isEditorMode)
			{
				isEditorMode = false;
				if (auto playerOpt = reg.find_entity<Player>())
				{
					playerOne = *playerOpt;
					if (!reg.has_component<CameraComponent>(playerOne))
					{
						reg.add_component(playerOne, CameraComponent{ glm::vec3(0.0f, 5.0f, 10.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f) });
					}
					playerCamera = &reg.get_component<CameraComponent>(playerOne);
				}
				activeCamera = &reg.get_component<CameraComponent>(playerOne);
				activeCameraTransform = &reg.get_component<Transform>(playerOne);
				activeInput = playerInput;
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
			}
			else
			{
				isEditorMode = true;
				editor.Reload();
				activeCamera = editorCamera;
				activeCameraTransform = editorCameraTransform;
				activeInput = editorInput;
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
			}
		}

		if (isEditorMode)
		{
			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();

			editor.Draw();

			editorUpdate();

			renderScene(myShader);

			ImGui::Render();
			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());


		}
		else
		{
			gameUpdate();
			renderScene(myShader);
		}

		glfwSwapBuffers(window);
		
		glfwPollEvents();

		updateDeltaTime();

		CheckError();
	}

	ImGui_ImplOpenGL3_Shutdown();   
	ImGui_ImplGlfw_Shutdown();   
	ImGui::DestroyContext();

	glfwTerminate();
	return 0;	
}

