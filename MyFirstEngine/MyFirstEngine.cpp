#include <iostream>
#include <glad/glad.h>
#include <glfw3.h>
#include <array>
#include "Shader.h"
#include "cubemesh.h"
#include "glm.hpp"
#include "ObjectLoader.h"
#include <unordered_map>
#include "Camera.h"
#include "InputSystem.h"
#include "SceneLoader.h"
#include "Registry.h"

#define PI 3.14159265358979323846f

int width, height;
float aspectRatio;
Shader* myShader;

bool ortho = false;
bool isSplitScreen = false;
int activePlayerCount = 1;

std::unordered_map<std::string, ObjectLoader::Mesh> loadedMeshes;

std::vector<SceneLoader::Object> sceneObjects;

std::unordered_map <std::string, SceneLoader::Scene> loadedScenes;

SceneLoader::Scene activeScene;

Registry reg;

struct Tag
{
	std::string Tag;
};

struct Transform
{
	glm::vec3 position = {0,0,0};
	glm::vec3 rotation = { 0,0,0 };
	glm::vec3 scale = { 1,1,1 };
};

struct Texture
{
	unsigned int textureId;
};

struct Player
{
	Camera* playerCamera;
	InputSystem* playerInput;
	SceneLoader::Object playerModel;
};

std::array<Player*, 2> players;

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

void renderObj(Entity entity, const Transform transform, ObjectLoader::Mesh& mesh)
{
	myShader->SetUniformVec3("offset", transform.position);
	myShader->SetUniformVec3("scale", transform.scale);
	myShader->SetUniformVec3("rotation", transform.rotation);
	if (reg.has_component<Texture>(entity))
	{
		glBindTexture(GL_TEXTURE_2D, reg.get_component<Texture>(entity).textureId);
	}
	else
	{
		glBindTexture(GL_TEXTURE_2D, 1);
	}

	glBindVertexArray(mesh.VAO);
	glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
	glBindVertexArray(0);
}

void renderScene(Shader* shader, Player* player, int playerIndex)
{
	shader->SetUniformMat4("projection", glm::perspective(glm::radians(45.0f), aspectRatio, 0.1f, 100.0f));
	shader->SetUniformMat4("view", player->playerCamera->getViewMatrix());
	shader->SetUniformVec3("lightDirection", glm::vec3(0.0f, -1.0f, -1.0f));


	reg.for_each<Transform, ObjectLoader::Mesh>([](Entity entity, Transform& transform, ObjectLoader::Mesh& mesh)
	{
		renderObj(entity, transform, mesh);
    });;

	//if (isSplitScreen)
	//{
	//	switch (playerIndex)
	//	{
	//	case 0:
	//		renderObj(players[1]->playerModel, shader);
	//		break;
	//	case 1:
	//		renderObj(players[0]->playerModel, shader);
	//		break;
	//	default:
	//		break;
	//	}
	//}
}

void cameraMovement(Player* player)
{
	float moveSpeed = 0.1f;

	glm::vec3 flatForward = { player->playerCamera->getFront().x, 0.0f, player->playerCamera->getFront().z };

	glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
	glm::vec3 flatRight = glm::normalize(glm::cross(flatForward, worldUp));

	glm::vec3 moveDirection(0.0f);

	if (player->playerInput->IsActionHeld(InputSystem::MoveForward)) moveDirection += flatForward;
	if (player->playerInput->IsActionHeld(InputSystem::MoveBack))    moveDirection -= flatForward;
	if (player->playerInput->IsActionHeld(InputSystem::MoveRight))   moveDirection += flatRight;
	if (player->playerInput->IsActionHeld(InputSystem::MoveLeft))    moveDirection -= flatRight;

	player->playerCamera->moveCamera(moveDirection * moveSpeed);

	player->playerCamera->moveLookDirection(player->playerInput->GetMouseDelta());
}

void addSceneEntities()
{
	for (const auto& obj : sceneObjects)
	{
		Entity SceneEnt = reg.create_entity();
		Transform transform;
		transform.position = obj.position;
		transform.rotation = obj.rotation;
		transform.scale = obj.scale;
		reg.add_component(SceneEnt, Tag{ obj.meshName });
		reg.add_component(SceneEnt, Transform(transform));
		reg.add_component(SceneEnt, ObjectLoader::Mesh(loadedMeshes[obj.meshName]));
	}

}

void swapToScene(SceneLoader::Scene scene)
{
	activeScene = scene;
	sceneObjects = activeScene.sceneObjects;
	for (int i = 0; i < activePlayerCount; i++)
	{
		players[i]->playerCamera->setPosition(activeScene.playerStarts[i]);
	}
	reg.clear();
	addSceneEntities();
}




int main()
{
	GLFWwindow* window;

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

	glEnable(GL_CULL_FACE);
	glEnable(GL_DEPTH_TEST);

	myShader = new Shader();
	myShader->Initialize("VertexShader.glsl", "FragmentShader.glsl");

	players[0] = new Player;
	players[0]->playerCamera = new Camera;
	players[0]->playerInput = new InputSystem;

	players[1] = new Player;
	players[1]->playerCamera = new Camera;
	players[1]->playerInput = new InputSystem;

	players[1]->playerInput->BindAction(InputSystem::MoveForward, GLFW_KEY_I);
	players[1]->playerInput->BindAction(InputSystem::MoveBack, GLFW_KEY_K);
	players[1]->playerInput->BindAction(InputSystem::MoveLeft, GLFW_KEY_J);
	players[1]->playerInput->BindAction(InputSystem::MoveRight, GLFW_KEY_L);


	//glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	CheckError();




	unsigned char checkPixels[] = {
		255, 255, 255,   100,   100,   100,  
		  100,   100,   100, 255, 255, 255   
	};

	unsigned int checkTex;
	glGenTextures(1, &checkTex);
	glBindTexture(GL_TEXTURE_2D, checkTex);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 2, 2, 0, GL_RGB, GL_UNSIGNED_BYTE, checkPixels);
	glBindTexture(GL_TEXTURE_2D, 0);



	unsigned int solidColorTex = CreateSolidColorTexture(255, 0, 0);

	loadedMeshes = ObjectLoader().LoadObjects("../Assets/obj/", "MyObjectLoader");
	loadedScenes = SceneLoader().LoadScenes();
	activeScene = loadedScenes["SceneOne"];
	sceneObjects = activeScene.sceneObjects;

	players[0]->playerModel =  SceneLoader::Object( "dork",  players[0]->playerCamera->getPosition(), glm::vec3(1.0f, 1.0f, 1.0f), glm::vec3(0.0f, 90.0f, 0.0f) );
	players[1]->playerModel =  SceneLoader::Object("dork",  players[0]->playerCamera->getPosition(), glm::vec3(1.0f, 1.0f, 1.0f), glm::vec3(0.0f, 90.0f, 0.0f));

	Entity playerOne = reg.create_entity();
	Player player;
	player.playerCamera = new Camera;
	player.playerInput = new InputSystem;
	Transform transform;
	transform.position = activeScene.playerStarts[0];
	reg.add_component(playerOne, player);
	reg.add_component(playerOne, ObjectLoader::Mesh(loadedMeshes["dork"]));
	reg.add_component(playerOne, transform);

	glBindTexture(GL_TEXTURE_2D, checkTex);

	int currentScene = 1;

	addSceneEntities();

	while (!glfwWindowShouldClose(window))
	{
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		myShader->Use();

		float viewPortWidth = width / activePlayerCount;
		aspectRatio = viewPortWidth / height;

		for (int i = 0; i < activePlayerCount; i++)
		{
			glViewport(i * viewPortWidth, 0, viewPortWidth, height);
			reg.get_component<Player>(playerOne).playerInput->ProccesInput(window);

			cameraMovement(&reg.get_component<Player>(playerOne));
			if (players[i]->playerInput->IsActionPressed(InputSystem::Actions::ToggleSplitScreen))
			{
				isSplitScreen = !isSplitScreen;
				activePlayerCount = isSplitScreen ? 2 : 1;
			}
			players[i]->playerModel.position = players[i]->playerCamera->getPosition();
			players[i]->playerModel.position.y = -4.0f;

			glm::vec3 cameraPos = reg.get_component<Player>(playerOne).playerCamera->getPosition();
			reg.get_component<Transform>(playerOne).position = {cameraPos.x, -4, cameraPos.z - 8};

			if (players[0]->playerInput->IsActionPressed(InputSystem::Actions::SwapScene))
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

			renderScene(myShader, &reg.get_component<Player>(playerOne), i);
		}

		glfwSwapBuffers(window);
		
		glfwPollEvents();

		CheckError();
	}

	glfwTerminate();
	return 0;	
}
