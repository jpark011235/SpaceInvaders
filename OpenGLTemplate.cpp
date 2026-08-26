#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "shaderinit.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <algorithm>
#include <windows.h>
#include <cstdlib>
#include <ctime>

// window settings
const unsigned int SCR_WIDTH = 1800;
const unsigned int SCR_HEIGHT = 1200;

// callback
void framebuffer_size_callback(GLFWwindow* window, int width, int height);

// helpers
bool checkAABBCollision(float ax, float ay, float ahw, float ahh, float bx, float by, float bhw, float bhh);
float randomRange(float minValue, float maxValue);

// cannon
unsigned int cannonVAO, cannonVBO;
float cannonX = SCR_WIDTH / 2.0f;
float cannonY = 100.0f;
const float cannonSpeed = 600.0f;
bool cannonActive = true;

// cannon vertices
float cannonVertices[] = {
	// bottom base
	-45.0f, -10.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	 45.0f, -10.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	 45.0f,  20.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	-45.0f,  20.0f, 0.0f,   0.0f, 1.0f, 0.0f,

	// second block
	-30.0f,  20.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	 30.0f,  20.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	 30.0f,  30.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	-30.0f,  30.0f, 0.0f,   0.0f, 1.0f, 0.0f,

	// shooting part
	-12.0f,  30.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	 12.0f,  30.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	 12.0f,  48.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	-12.0f,  48.0f, 0.0f,   0.0f, 1.0f, 0.0f,

	// top tip
	 -5.0f,  48.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	  5.0f,  48.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	  5.0f,  56.0f, 0.0f,   0.0f, 1.0f, 0.0f,
	 -5.0f,  56.0f, 0.0f,   0.0f, 1.0f, 0.0f
};

// bullet
struct Bullet {
	float x, y;
	float vx = 0.0f;
	float vy = 0.0f;
	bool active = true;
	bool isPlayerBullet = true;
};

std::vector<Bullet> bullets;
const float bulletSpeed = 800.0f;
const float bulletWidth = 10.0f;
const float bulletHeight = 30.0f;
float lastShotTime = 0.0f;
const float shootCooldown = 1.5f;

unsigned int bulletVAO, bulletVBO;
unsigned int enemyBulletVAO, enemyBulletVBO;

// obstacle
const int OBS_COLS = 13;
const int OBS_ROWS = 8;
const float BLOCK_SIZE = 10.0f;

struct Obstacle {
	float x, y;
	bool blocks[OBS_COLS][OBS_ROWS];
};

std::vector<Obstacle> obstacles;
unsigned int obstacleVAO, obstacleVBO;

// aliens
struct Alien {
	float x, y;
	int type;
	bool active = true;
};

std::vector<Alien> aliens;
unsigned int alienYellowVAO, alienYellowVBO;
unsigned int alienRedVAO, alienRedVBO;
unsigned int alienBlueVAO, alienBlueVBO;

float alienDirectionX = 1.0f;
float alienDirectionY = -1.0f;
const float alienMoveSpeedX = 80.0f;
const float alienMoveSpeedY = 30.0f;
float nextAlienShotTime = 0.0f;

// alien mothership
struct Mothership {
	float x, y;
	bool active = false;
};

Mothership mothership;
unsigned int mothershipVAO, mothershipVBO;
float lastMothershipSpawn = 0.0f;
const float mothershipSpawnInterval = 15.0f;
const float mothershipSpeed = 250.0f;
float lastMothershipShot = 0.0f;
const float mothershipShootInterval = 2.5f;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// play shooting sound
void playShootSound()
{
	Beep(900, 120);
}

// game state
int score = 0;
int lives = 3;

void playAlienHitSound() { Beep(400, 50); }
void playMothershipHitSound() { Beep(200, 150); }
void playObstacleHitSound() { Beep(400, 50); }
void playPlayerHitSound() { Beep(150, 200); }

// text rendering
unsigned int textVAO = 0, textVBO = 0;
void drawText(Shader& shader, std::string text, float x, float y, float scale) {
	if (textVAO == 0) {
		glGenVertexArrays(1, &textVAO);
		glGenBuffers(1, &textVBO);
		glBindVertexArray(textVAO);
		glBindBuffer(GL_ARRAY_BUFFER, textVBO);
		glBufferData(GL_ARRAY_BUFFER, 4000 * sizeof(float), NULL, GL_DYNAMIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
		glBindVertexArray(0);
	}

	std::vector<float> lines;
	auto addL = [&](float x1, float y1, float x2, float y2) {
		lines.insert(lines.end(), { x1, y1, 0.0f, 1.0f, 1.0f, 1.0f, x2, y2, 0.0f, 1.0f, 1.0f, 1.0f });
	};

	float cursor = x;
	for (char c : text) {
		if (c == ' ') { cursor += 40.0f * scale; continue; }
		
		bool segs[7] = {0};
		float w = 20.0f * scale, h = 40.0f * scale;
		
		if (c=='0') { segs[0]=1; segs[1]=1; segs[2]=1; segs[4]=1; segs[5]=1; segs[6]=1; }
		else if (c=='1') { segs[2]=1; segs[5]=1; }
		else if (c=='2') { segs[0]=1; segs[2]=1; segs[3]=1; segs[4]=1; segs[6]=1; }
		else if (c=='3') { segs[0]=1; segs[2]=1; segs[3]=1; segs[5]=1; segs[6]=1; }
		else if (c=='4') { segs[1]=1; segs[2]=1; segs[3]=1; segs[5]=1; }
		else if (c=='5') { segs[0]=1; segs[1]=1; segs[3]=1; segs[5]=1; segs[6]=1; }
		else if (c=='6') { segs[0]=1; segs[1]=1; segs[3]=1; segs[4]=1; segs[5]=1; segs[6]=1; }
		else if (c=='7') { segs[0]=1; segs[2]=1; segs[5]=1; }
		else if (c=='8') { segs[0]=1; segs[1]=1; segs[2]=1; segs[3]=1; segs[4]=1; segs[5]=1; segs[6]=1; }
		else if (c=='9') { segs[0]=1; segs[1]=1; segs[2]=1; segs[3]=1; segs[5]=1; segs[6]=1; }
		else if (c=='S') { segs[0]=1; segs[1]=1; segs[3]=1; segs[5]=1; segs[6]=1; }
		else if (c=='C') { segs[0]=1; segs[1]=1; segs[4]=1; segs[6]=1; }
		else if (c=='O') { segs[0]=1; segs[1]=1; segs[2]=1; segs[4]=1; segs[5]=1; segs[6]=1; }
		else if (c=='R') { segs[0]=1; segs[1]=1; segs[2]=1; segs[3]=1; segs[4]=1; segs[5] = 1; }
		else if (c=='E') { segs[0]=1; segs[1]=1; segs[3]=1; segs[4]=1; segs[6]=1; }
		else if (c=='L') { segs[1]=1; segs[4]=1; segs[6]=1; }
		else if (c=='I') { segs[2]=1; segs[5]=1; }
		else if (c=='V') { segs[1]=1; segs[4]=1; segs[6]=1; segs[5]=1; }
		else if (c==':') { 
			addL(cursor+w/2, y+h*0.25f, cursor+w/2, y+h*0.25f+1.0f);
			addL(cursor+w/2, y+h*0.75f, cursor+w/2, y+h*0.75f+1.0f);
			cursor += 30.0f * scale; continue; 
		}
		
		if (segs[0]) addL(cursor, y+h, cursor+w, y+h);
		if (segs[1]) addL(cursor, y+h/2, cursor, y+h);
		if (segs[2]) addL(cursor+w, y+h/2, cursor+w, y+h);
		if (segs[3]) addL(cursor, y+h/2, cursor+w, y+h/2);
		if (segs[4]) addL(cursor, y, cursor, y+h/2);
		if (segs[5]) addL(cursor+w, y, cursor+w, y+h/2);
		if (segs[6]) addL(cursor, y, cursor+w, y);
		
		cursor += 30.0f * scale;
	}

	glBindVertexArray(textVAO);
	glBindBuffer(GL_ARRAY_BUFFER, textVBO);
	glBufferSubData(GL_ARRAY_BUFFER, 0, lines.size() * sizeof(float), lines.data());
	
	glm::mat4 model = glm::mat4(1.0f);
	shader.setMat4("model", model);
	glDrawArrays(GL_LINES, 0, lines.size() / 6);
}

int main()
{
	std::srand((unsigned int)std::time(nullptr));

	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Space Invaders - Final", NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "Failed to initialize GLAD" << std::endl;
		return -1;
	}

	Shader shader("shader.vs", "shader.fs");

	glm::mat4 projection = glm::ortho(0.0f, (float)SCR_WIDTH, 0.0f, (float)SCR_HEIGHT, -1.0f, 1.0f);

	// cannon setup
	glGenVertexArrays(1, &cannonVAO);
	glGenBuffers(1, &cannonVBO);
	glBindVertexArray(cannonVAO);
	glBindBuffer(GL_ARRAY_BUFFER, cannonVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(cannonVertices), cannonVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glBindVertexArray(0);

	// bullet setup
	float bulletVertices[] = {
		-bulletWidth / 2, -bulletHeight / 2, 0.0f,  0.0f, 1.0f, 0.0f,
		 bulletWidth / 2, -bulletHeight / 2, 0.0f,  0.0f, 1.0f, 0.0f,
		 bulletWidth / 2,  bulletHeight / 2, 0.0f,  0.0f, 1.0f, 0.0f,
		-bulletWidth / 2,  bulletHeight / 2, 0.0f,  0.0f, 1.0f, 0.0f
	};

	glGenVertexArrays(1, &bulletVAO);
	glGenBuffers(1, &bulletVBO);
	glBindVertexArray(bulletVAO);
	glBindBuffer(GL_ARRAY_BUFFER, bulletVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(bulletVertices), bulletVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glBindVertexArray(0);

	// enemy bullet setup
	float enemyBulletVertices[] = {
		-bulletWidth / 2, -bulletHeight / 2, 0.0f,  1.0f, 0.3f, 0.3f,
		 bulletWidth / 2, -bulletHeight / 2, 0.0f,  1.0f, 0.3f, 0.3f,
		 bulletWidth / 2,  bulletHeight / 2, 0.0f,  1.0f, 0.3f, 0.3f,
		-bulletWidth / 2,  bulletHeight / 2, 0.0f,  1.0f, 0.3f, 0.3f
	};

	glGenVertexArrays(1, &enemyBulletVAO);
	glGenBuffers(1, &enemyBulletVBO);
	glBindVertexArray(enemyBulletVAO);
	glBindBuffer(GL_ARRAY_BUFFER, enemyBulletVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(enemyBulletVertices), enemyBulletVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glBindVertexArray(0);

	// obstacles positions
	Obstacle o1, o2, o3, o4;
	o1.x = 280.0f; o1.y = 380.0f; obstacles.push_back(o1);
	o2.x = 680.0f; o2.y = 380.0f; obstacles.push_back(o2);
	o3.x = 1080.0f; o3.y = 380.0f; obstacles.push_back(o3);
	o4.x = 1480.0f; o4.y = 380.0f; obstacles.push_back(o4);

	for (auto& obs : obstacles) {
		for (int c = 0; c < OBS_COLS; c++) {
			for (int r = 0; r < OBS_ROWS; r++) {
				obs.blocks[c][r] = true;
				// arch cutout (bottom middle)
				if (c >= 4 && c <= 8 && r < 4) obs.blocks[c][r] = false;
				// top left slant cutout
				if (c == 0 && r >= 6) obs.blocks[c][r] = false;
				if (c == 1 && r == 7) obs.blocks[c][r] = false;
				// top right slant cutout
				if (c == 12 && r >= 6) obs.blocks[c][r] = false;
				if (c == 11 && r == 7) obs.blocks[c][r] = false;
			}
		}
	}

	float obsVertices[] = {
		-BLOCK_SIZE / 2, -BLOCK_SIZE / 2, 0.0f,  1.0f, 0.0f, 0.0f,
		 BLOCK_SIZE / 2, -BLOCK_SIZE / 2, 0.0f,  1.0f, 0.0f, 0.0f,
		 BLOCK_SIZE / 2,  BLOCK_SIZE / 2, 0.0f,  1.0f, 0.0f, 0.0f,
		-BLOCK_SIZE / 2,  BLOCK_SIZE / 2, 0.0f,  1.0f, 0.0f, 0.0f
	};

	glGenVertexArrays(1, &obstacleVAO);
	glGenBuffers(1, &obstacleVBO);
	glBindVertexArray(obstacleVAO);
	glBindBuffer(GL_ARRAY_BUFFER, obstacleVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(obsVertices), obsVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glBindVertexArray(0);

	// initialize aliens in 5 rows with different types
	for (int row = 0; row < 5; row++) {
		for (int col = 0; col < 15; col++) {
			Alien a;
			a.x = 200.0f + col * 100.0f;
			a.y = 450.0f + row * 80.0f;
			if (row == 4) a.y += 20.0f; // add extra vertical distance between red & blue

			if (row < 2) a.type = 0;
			else if (row < 4) a.type = 1;
			else a.type = 2;
			aliens.push_back(a);
		}
	}

	// yellow alien setup
	float yellowAlienVertices[] = {
		// body
		-35.0f,  0.0f, 0.0f,   1.0f, 0.8f, 0.0f,
		 35.0f,  0.0f, 0.0f,   1.0f, 0.8f, 0.0f,
		 35.0f, 55.0f, 0.0f,   1.0f, 0.8f, 0.0f,
		-35.0f, 55.0f, 0.0f,   1.0f, 0.8f, 0.0f,

		// left ear
		-60.0f, 55.0f, 0.0f,   1.0f, 0.8f, 0.0f,
		-30.0f, 55.0f, 0.0f,   1.0f, 0.8f, 0.0f,
		-30.0f, 95.0f, 0.0f,   1.0f, 0.8f, 0.0f,
		-60.0f, 95.0f, 0.0f,   1.0f, 0.8f, 0.0f,

		// right ear
		 30.0f, 55.0f, 0.0f,   1.0f, 0.8f, 0.0f,
		 60.0f, 55.0f, 0.0f,   1.0f, 0.8f, 0.0f,
		 60.0f, 95.0f, 0.0f,   1.0f, 0.8f, 0.0f,
		 30.0f, 95.0f, 0.0f,   1.0f, 0.8f, 0.0f,

		 // left eye
		 -15.0f, 20.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		  -2.0f, 20.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		  -2.0f, 37.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		 -15.0f, 37.0f, 0.0f,   0.0f, 0.0f, 0.0f,

		 // right eye
		   2.0f, 20.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		  15.0f, 20.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		  15.0f, 37.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		   2.0f, 37.0f, 0.0f,   0.0f, 0.0f, 0.0f,

		   // left outer leg (arm)
		   -52.0f, -22.0f, 0.0f,  1.0f, 0.8f, 0.0f,
		   -40.0f, -22.0f, 0.0f,  1.0f, 0.8f, 0.0f,
		   -40.0f, -10.0f, 0.0f,  1.0f, 0.8f, 0.0f,
		   -52.0f, -10.0f, 0.0f,  1.0f, 0.8f, 0.0f,

		   // left inner leg
		   -15.0f, -40.0f, 0.0f,  1.0f, 0.8f, 0.0f,
			-3.0f, -40.0f, 0.0f,  1.0f, 0.8f, 0.0f,
			-3.0f, -10.0f, 0.0f,  1.0f, 0.8f, 0.0f,
		   -15.0f, -10.0f, 0.0f,  1.0f, 0.8f, 0.0f,

		   // right inner leg
			 3.0f, -40.0f, 0.0f,  1.0f, 0.8f, 0.0f,
			15.0f, -40.0f, 0.0f,  1.0f, 0.8f, 0.0f,
			15.0f, -10.0f, 0.0f,  1.0f, 0.8f, 0.0f,
			 3.0f, -10.0f, 0.0f,  1.0f, 0.8f, 0.0f,

			 // right outer leg (arm)
			  40.0f, -22.0f, 0.0f,  1.0f, 0.8f, 0.0f,
			  52.0f, -22.0f, 0.0f,  1.0f, 0.8f, 0.0f,
			  52.0f, -10.0f, 0.0f,  1.0f, 0.8f, 0.0f,
			  40.0f, -10.0f, 0.0f,  1.0f, 0.8f, 0.0f
	};

	glGenVertexArrays(1, &alienYellowVAO);
	glGenBuffers(1, &alienYellowVBO);
	glBindVertexArray(alienYellowVAO);
	glBindBuffer(GL_ARRAY_BUFFER, alienYellowVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(yellowAlienVertices), yellowAlienVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glBindVertexArray(0);

	// red alien setup
	float redAlienVertices[] = {
		// body
		-45.0f,  0.0f, 0.0f,   1.0f, 0.1f, 0.1f,
		 45.0f,  0.0f, 0.0f,   1.0f, 0.1f, 0.1f,
		 45.0f, 60.0f, 0.0f,   1.0f, 0.1f, 0.1f,
		-45.0f, 60.0f, 0.0f,   1.0f, 0.1f, 0.1f,

		// left antenna
		-40.0f, 60.0f, 0.0f,   1.0f, 0.1f, 0.1f,
		-18.0f, 60.0f, 0.0f,   1.0f, 0.1f, 0.1f,
		-18.0f, 95.0f, 0.0f,   1.0f, 0.1f, 0.1f,
		-40.0f, 95.0f, 0.0f,   1.0f, 0.1f, 0.1f,

		// right antenna
		 18.0f, 60.0f, 0.0f,   1.0f, 0.1f, 0.1f,
		 40.0f, 60.0f, 0.0f,   1.0f, 0.1f, 0.1f,
		 40.0f, 95.0f, 0.0f,   1.0f, 0.1f, 0.1f,
		 18.0f, 95.0f, 0.0f,   1.0f, 0.1f, 0.1f,

		 // left eye
		 -22.0f, 23.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		  -5.0f, 23.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		  -5.0f, 45.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		 -22.0f, 45.0f, 0.0f,   0.0f, 0.0f, 0.0f,

		 // right eye
		   5.0f, 23.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		  22.0f, 23.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		  22.0f, 45.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		   5.0f, 45.0f, 0.0f,   0.0f, 0.0f, 0.0f,

		   // mouth
			-8.0f,  0.0f, 0.0f,   0.0f, 0.0f, 0.0f,
			 8.0f,  0.0f, 0.0f,   0.0f, 0.0f, 0.0f,
			 8.0f, 28.0f, 0.0f,   0.0f, 0.0f, 0.0f,
			-8.0f, 28.0f, 0.0f,   0.0f, 0.0f, 0.0f,

			// left whisker top
			-78.0f, 34.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			-45.0f, 34.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			-45.0f, 40.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			-78.0f, 40.0f, 0.0f,   1.0f, 0.1f, 0.1f,

			// left whisker bottom
			-78.0f, 20.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			-45.0f, 20.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			-45.0f, 26.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			-78.0f, 26.0f, 0.0f,   1.0f, 0.1f, 0.1f,

			// right whisker top
			 45.0f, 34.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			 78.0f, 34.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			 78.0f, 40.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			 45.0f, 40.0f, 0.0f,   1.0f, 0.1f, 0.1f,

			 // right whisker bottom
			  45.0f, 20.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			  78.0f, 20.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			  78.0f, 26.0f, 0.0f,   1.0f, 0.1f, 0.1f,
			  45.0f, 26.0f, 0.0f,   1.0f, 0.1f, 0.1f
	};

	glGenVertexArrays(1, &alienRedVAO);
	glGenBuffers(1, &alienRedVBO);
	glBindVertexArray(alienRedVAO);
	glBindBuffer(GL_ARRAY_BUFFER, alienRedVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(redAlienVertices), redAlienVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glBindVertexArray(0);

	// blue alien setup
	float blueAlienVertices[] = {
		// body
		-45.0f,  0.0f, 0.0f,   0.1f, 0.65f, 1.0f,
		 45.0f,  0.0f, 0.0f,   0.1f, 0.65f, 1.0f,
		 45.0f, 60.0f, 0.0f,   0.1f, 0.65f, 1.0f,
		-45.0f, 60.0f, 0.0f,   0.1f, 0.65f, 1.0f,

		// left eye
		-22.0f, 22.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		 -5.0f, 22.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		 -5.0f, 44.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		-22.0f, 44.0f, 0.0f,   0.0f, 0.0f, 0.0f,

		// right eye
		  5.0f, 22.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		 22.0f, 22.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		 22.0f, 44.0f, 0.0f,   0.0f, 0.0f, 0.0f,
		  5.0f, 44.0f, 0.0f,   0.0f, 0.0f, 0.0f,

		  // left ear
		  -45.0f, 60.0f, 0.0f,   0.1f, 0.65f, 1.0f,
			0.0f, 60.0f, 0.0f,   0.1f, 0.65f, 1.0f,
		  -45.0f, 95.0f, 0.0f,  0.1f, 0.65f, 1.0f,
		  -45.0f, 95.0f, 0.0f,  0.1f, 0.65f, 1.0f,

		  // right ear
			0.0f, 60.0f, 0.0f,   0.1f, 0.65f, 1.0f,
		   45.0f, 60.0f, 0.0f,   0.1f, 0.65f, 1.0f,
		   45.0f, 95.0f, 0.0f,  0.1f, 0.65f, 1.0f,
		   45.0f, 95.0f, 0.0f,  0.1f, 0.65f, 1.0f,

		   // left arm
		   -65.0f, -45.0f, 0.0f,  0.1f, 0.65f, 1.0f,
		   -45.0f, -45.0f, 0.0f,  0.1f, 0.65f, 1.0f,
		   -45.0f, 30.0f, 0.0f,   0.1f, 0.65f, 1.0f,
		   -65.0f, 30.0f, 0.0f,   0.1f, 0.65f, 1.0f,

		   // right arm
			45.0f, -45.0f, 0.0f,  0.1f, 0.65f, 1.0f,
			65.0f, -45.0f, 0.0f,  0.1f, 0.65f, 1.0f,
			65.0f, 30.0f, 0.0f,   0.1f, 0.65f, 1.0f,
			45.0f, 30.0f, 0.0f,   0.1f, 0.65f, 1.0f,

			// left inner leg
			-25.0f, -35.0f, 0.0f,  0.1f, 0.65f, 1.0f,
			-10.0f, -35.0f, 0.0f,  0.1f, 0.65f, 1.0f,
			-10.0f,  0.0f, 0.0f,   0.1f, 0.65f, 1.0f,
			-25.0f,  0.0f, 0.0f,   0.1f, 0.65f, 1.0f,

			// right inner leg
			 10.0f, -35.0f, 0.0f,  0.1f, 0.65f, 1.0f,
			 25.0f, -35.0f, 0.0f,  0.1f, 0.65f, 1.0f,
			 25.0f,  0.0f, 0.0f,   0.1f, 0.65f, 1.0f,
			 10.0f,  0.0f, 0.0f,   0.1f, 0.65f, 1.0f
	};

	glGenVertexArrays(1, &alienBlueVAO);
	glGenBuffers(1, &alienBlueVBO);
	glBindVertexArray(alienBlueVAO);
	glBindBuffer(GL_ARRAY_BUFFER, alienBlueVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(blueAlienVertices), blueAlienVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glBindVertexArray(0);

	// mothership setup
	float mothershipVertices[] = {
		// main body
		-80.0f, -20.0f, 0.0f,  0.6f, 0.3f, 1.0f,
		 80.0f, -20.0f, 0.0f,  0.6f, 0.3f, 1.0f,
		 80.0f,  20.0f, 0.0f,  0.6f, 0.3f, 1.0f,
		-80.0f,  20.0f, 0.0f,  0.6f, 0.3f, 1.0f,

		// top center
		-35.0f,  20.0f, 0.0f,  0.8f, 0.5f, 1.0f,
		 35.0f,  20.0f, 0.0f,  0.8f, 0.5f, 1.0f,
		 35.0f,  48.0f, 0.0f,  0.8f, 0.5f, 1.0f,
		-35.0f,  48.0f, 0.0f,  0.8f, 0.5f, 1.0f,

		// left wing
		-110.0f, -10.0f, 0.0f, 0.5f, 0.2f, 0.9f,
		 -80.0f, -10.0f, 0.0f, 0.5f, 0.2f, 0.9f,
		 -80.0f,  15.0f, 0.0f, 0.5f, 0.2f, 0.9f,
		-110.0f,  15.0f, 0.0f, 0.5f, 0.2f, 0.9f,

		// right wing
		  80.0f, -10.0f, 0.0f, 0.5f, 0.2f, 0.9f,
		 110.0f, -10.0f, 0.0f, 0.5f, 0.2f, 0.9f,
		 110.0f,  15.0f, 0.0f, 0.5f, 0.2f, 0.9f,
		  80.0f,  15.0f, 0.0f, 0.5f, 0.2f, 0.9f,

		  // center window
		  -15.0f,  -5.0f, 0.0f,  1.0f, 1.0f, 0.4f,
		   15.0f,  -5.0f, 0.0f,  1.0f, 1.0f, 0.4f,
		   15.0f,  10.0f, 0.0f,  1.0f, 1.0f, 0.4f,
		  -15.0f,  10.0f, 0.0f,  1.0f, 1.0f, 0.4f
	};

	glGenVertexArrays(1, &mothershipVAO);
	glGenBuffers(1, &mothershipVBO);
	glBindVertexArray(mothershipVAO);
	glBindBuffer(GL_ARRAY_BUFFER, mothershipVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(mothershipVertices), mothershipVertices, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
	glBindVertexArray(0);

	nextAlienShotTime = randomRange(1.5f, 3.5f);

	while (!glfwWindowShouldClose(window))
	{
		float currentFrame = glfwGetTime();
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;

		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
			glfwSetWindowShouldClose(window, true);

		if (cannonActive)
		{
			if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
				cannonX -= cannonSpeed * deltaTime;
			if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
				cannonX += cannonSpeed * deltaTime;
			if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
				cannonY += cannonSpeed * deltaTime;
			if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
				cannonY -= cannonSpeed * deltaTime;

			if (cannonX < 80.0f) cannonX = 80.0f;
			if (cannonX > SCR_WIDTH - 80.0f) cannonX = SCR_WIDTH - 80.0f;
			if (cannonY < 50.0f) cannonY = 50.0f;
			if (cannonY > 320.0f) cannonY = 320.0f;

			if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
			{
				if (currentFrame - lastShotTime >= shootCooldown)
				{
					bullets.push_back({ cannonX, cannonY + 70.0f, 0.0f, bulletSpeed, true, true });
					lastShotTime = currentFrame;
					playShootSound();
				}
			}
		}

		// update alien group movement
		float minAlienX = 99999.0f;
		float maxAlienX = -99999.0f;
		float minAlienY = 99999.0f;
		float maxAlienY = -99999.0f;
		bool hasActiveAliens = false;

		for (auto& a : aliens)
		{
			if (!a.active) continue;

			hasActiveAliens = true;
			a.x += alienDirectionX * alienMoveSpeedX * deltaTime;
			a.y += alienDirectionY * alienMoveSpeedY * deltaTime;

			if (a.x - 35.0f < minAlienX) minAlienX = a.x - 35.0f;
			if (a.x + 35.0f > maxAlienX) maxAlienX = a.x + 35.0f;
			if (a.y - 30.0f < minAlienY) minAlienY = a.y - 30.0f;
			if (a.y + 65.0f > maxAlienY) maxAlienY = a.y + 65.0f;
		}

		if (hasActiveAliens)
		{
			if (minAlienX <= 60.0f) alienDirectionX = 1.0f;
			else if (maxAlienX >= SCR_WIDTH - 60.0f) alienDirectionX = -1.0f;

			if (minAlienY <= 420.0f) alienDirectionY = 1.0f;
			else if (maxAlienY >= 1000.0f) alienDirectionY = -1.0f;
		}

		// alien sporadic shooting
		if (hasActiveAliens && currentFrame >= nextAlienShotTime)
		{
			std::vector<int> activeAlienIndices;
			for (int i = 0; i < (int)aliens.size(); i++)
			{
				if (aliens[i].active)
					activeAlienIndices.push_back(i);
			}

			if (!activeAlienIndices.empty())
			{
				int randomIndex = activeAlienIndices[std::rand() % activeAlienIndices.size()];
				bullets.push_back({ aliens[randomIndex].x, aliens[randomIndex].y - 40.0f, 0.0f, -bulletSpeed, true, false });
				playShootSound();
			}

			nextAlienShotTime = currentFrame + randomRange(1.5f, 3.5f);
		}

		// mothership spawn
		if (!mothership.active && currentFrame - lastMothershipSpawn >= mothershipSpawnInterval)
		{
			mothership.active = true;
			mothership.x = SCR_WIDTH + 140.0f;
			mothership.y = SCR_HEIGHT - 120.0f;
			lastMothershipSpawn = currentFrame;
			lastMothershipShot = currentFrame;
		}

		// mothership update
		if (mothership.active)
		{
			mothership.x -= mothershipSpeed * deltaTime;

			if (currentFrame - lastMothershipShot >= mothershipShootInterval)
			{
				bullets.push_back({ mothership.x, mothership.y - 40.0f, 0.0f, -bulletSpeed, true, false });
				lastMothershipShot = currentFrame;
				playShootSound();
			}

			if (mothership.x < -160.0f)
				mothership.active = false;
		}

		// update bullets
		for (auto& b : bullets)
		{
			if (!b.active) continue;
			b.x += b.vx * deltaTime;
			b.y += b.vy * deltaTime;
		}

		// bullet collisions
		for (auto& b : bullets)
		{
			if (!b.active) continue;

			// player bullets
			if (b.isPlayerBullet)
			{
				// player bullet vs aliens
				for (auto& a : aliens)
				{
					if (!a.active) continue;

					if (checkAABBCollision(b.x, b.y, 5.0f, 15.0f, a.x, a.y + 15.0f, 35.0f, 45.0f))
					{
						a.active = false;
						b.active = false;
						score += 10;
						playAlienHitSound();
						break;
					}
				}

				if (!b.active) continue;

				// player bullet vs mothership
				if (mothership.active && checkAABBCollision(b.x, b.y, 5.0f, 15.0f, mothership.x, mothership.y + 7.0f, 77.0f, 28.0f))
				{
					mothership.active = false;
					b.active = false;
					score += 50;
					playMothershipHitSound();
				}

				if (!b.active) continue;

				// player bullet vs obstacles
				for (auto& obs : obstacles)
				{
					bool hit = false;
					for (int c = 0; c < OBS_COLS && !hit; c++) {
						for (int r = 0; r < OBS_ROWS && !hit; r++) {
							if (obs.blocks[c][r]) {
								float bx = obs.x - (OBS_COLS * BLOCK_SIZE) / 2.0f + c * BLOCK_SIZE + BLOCK_SIZE / 2.0f;
								float by = obs.y - 120.0f + r * BLOCK_SIZE + BLOCK_SIZE / 2.0f;
								if (checkAABBCollision(b.x, b.y, 5.0f, 15.0f, bx, by, BLOCK_SIZE / 2.0f, BLOCK_SIZE / 2.0f)) {
									playObstacleHitSound();
									// blast 3x3 radius
									for (int dc = -1; dc <= 1; dc++) {
										for (int dr = -1; dr <= 1; dr++) {
											int nc = c + dc;
											int nr = r + dr;
											if (nc >= 0 && nc < OBS_COLS && nr >= 0 && nr < OBS_ROWS) {
												obs.blocks[nc][nr] = false;
											}
										}
									}
									hit = true;
								}
							}
						}
					}
					if (hit)
					{
						b.active = false;
						break;
					}
				}
			}
			else
			{
				// enemy bullet vs ship
				if (cannonActive && checkAABBCollision(b.x, b.y, 5.0f, 15.0f, cannonX, cannonY + 23.0f, 45.0f, 33.0f))
				{
					lives--;
					playPlayerHitSound();
					b.active = false;
					if (lives <= 0) cannonActive = false;
				}

				if (!b.active) continue;

				// enemy bullet vs obstacles
				for (auto& obs : obstacles)
				{
					bool hit = false;
					for (int c = 0; c < OBS_COLS && !hit; c++) {
						for (int r = 0; r < OBS_ROWS && !hit; r++) {
							if (obs.blocks[c][r]) {
								float bx = obs.x - (OBS_COLS * BLOCK_SIZE) / 2.0f + c * BLOCK_SIZE + BLOCK_SIZE / 2.0f;
								float by = obs.y - 120.0f + r * BLOCK_SIZE + BLOCK_SIZE / 2.0f;
								if (checkAABBCollision(b.x, b.y, 5.0f, 15.0f, bx, by, BLOCK_SIZE / 2.0f, BLOCK_SIZE / 2.0f)) {
									// blast 3x3 radius
									for (int dc = -1; dc <= 1; dc++) {
										for (int dr = -1; dr <= 1; dr++) {
											int nc = c + dc;
											int nr = r + dr;
											if (nc >= 0 && nc < OBS_COLS && nr >= 0 && nr < OBS_ROWS) {
												obs.blocks[nc][nr] = false;
											}
										}
									}
									hit = true;
								}
							}
						}
					}
					if (hit)
					{
						b.active = false;
						break;
					}
				}
			}
		}

		// remove inactive bullets and bullets off screen
		bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
			[](const Bullet& b)
			{
				return !b.active || b.y > SCR_HEIGHT + 50.0f || b.y < -50.0f || b.x < -50.0f || b.x > SCR_WIDTH + 50.0f;
			}),
			bullets.end());

		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		shader.use();
		shader.setMat4("projection", projection);

		// draw cannon
		if (cannonActive)
		{
			glm::mat4 model = glm::mat4(1.0f);
			model = glm::translate(model, glm::vec3(cannonX, cannonY, 0.0f));
			shader.setMat4("model", model);
			glBindVertexArray(cannonVAO);
			glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
			glDrawArrays(GL_TRIANGLE_FAN, 4, 4);
			glDrawArrays(GL_TRIANGLE_FAN, 8, 4);
			glDrawArrays(GL_TRIANGLE_FAN, 12, 4);
		}

		// draw bullets
		for (const auto& b : bullets)
		{
			if (!b.active) continue;

			glm::mat4 model = glm::mat4(1.0f);
			model = glm::translate(model, glm::vec3(b.x, b.y, 0.0f));
			shader.setMat4("model", model);

			if (b.isPlayerBullet)
				glBindVertexArray(bulletVAO);
			else
				glBindVertexArray(enemyBulletVAO);

			glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
		}

		// draw obstacles
		glBindVertexArray(obstacleVAO);
		for (const auto& obs : obstacles)
		{
			for (int c = 0; c < OBS_COLS; c++) {
				for (int r = 0; r < OBS_ROWS; r++) {
					if (obs.blocks[c][r]) {
						glm::mat4 model = glm::mat4(1.0f);
						float bx = obs.x - (OBS_COLS * BLOCK_SIZE) / 2.0f + c * BLOCK_SIZE + BLOCK_SIZE / 2.0f;
						float by = obs.y - 120.0f + r * BLOCK_SIZE + BLOCK_SIZE / 2.0f;
						model = glm::translate(model, glm::vec3(bx, by, 0.0f));
						shader.setMat4("model", model);
						glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
					}
				}
			}
		}

		// draw aliens
		for (const auto& a : aliens)
		{
			if (!a.active) continue;

			glm::mat4 model = glm::mat4(1.0f);
			model = glm::translate(model, glm::vec3(a.x, a.y, 0.0f));
			model = glm::scale(model, glm::vec3(0.5f, 0.5f, 1.0f));
			shader.setMat4("model", model);

			if (a.type == 0)
			{
				glBindVertexArray(alienYellowVAO);
				for (int i = 0; i < 9; i++)
					glDrawArrays(GL_TRIANGLE_FAN, i * 4, 4);
			}
			else if (a.type == 1)
			{
				glBindVertexArray(alienRedVAO);
				for (int i = 0; i < 10; i++)
					glDrawArrays(GL_TRIANGLE_FAN, i * 4, 4);
			}
			else
			{
				glBindVertexArray(alienBlueVAO);
				for (int i = 0; i < 9; i++)
					glDrawArrays(GL_TRIANGLE_FAN, i * 4, 4);
			}
		}

		// draw mothership
		if (mothership.active)
		{
			glm::mat4 model = glm::mat4(1.0f);
			model = glm::translate(model, glm::vec3(mothership.x, mothership.y, 0.0f));
			model = glm::scale(model, glm::vec3(0.7f, 0.7f, 1.0f));
			shader.setMat4("model", model);
			glBindVertexArray(mothershipVAO);
			for (int i = 0; i < 5; i++)
				glDrawArrays(GL_TRIANGLE_FAN, i * 4, 4);
		}

		drawText(shader, "SCORE: " + std::to_string(score), 40.0f, SCR_HEIGHT - 60.0f, 1.0f);
		drawText(shader, "LIVES: " + std::to_string(lives), 40.0f, SCR_HEIGHT - 120.0f, 1.0f);

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteVertexArrays(1, &cannonVAO);
	glDeleteBuffers(1, &cannonVBO);
	glDeleteVertexArrays(1, &bulletVAO);
	glDeleteBuffers(1, &bulletVBO);
	glDeleteVertexArrays(1, &enemyBulletVAO);
	glDeleteBuffers(1, &enemyBulletVBO);
	glDeleteVertexArrays(1, &obstacleVAO);
	glDeleteBuffers(1, &obstacleVBO);
	glDeleteVertexArrays(1, &alienYellowVAO);
	glDeleteBuffers(1, &alienYellowVBO);
	glDeleteVertexArrays(1, &alienRedVAO);
	glDeleteBuffers(1, &alienRedVBO);
	glDeleteVertexArrays(1, &alienBlueVAO);
	glDeleteBuffers(1, &alienBlueVBO);
	glDeleteVertexArrays(1, &mothershipVAO);
	glDeleteBuffers(1, &mothershipVBO);

	glfwTerminate();
	return 0;
}

bool checkAABBCollision(float ax, float ay, float ahw, float ahh, float bx, float by, float bhw, float bhh)
{
	return (ax - ahw <= bx + bhw &&
		ax + ahw >= bx - bhw &&
		ay - ahh <= by + bhh &&
		ay + ahh >= by - bhh);
}

float randomRange(float minValue, float maxValue)
{
	return minValue + ((float)std::rand() / (float)RAND_MAX) * (maxValue - minValue);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
}