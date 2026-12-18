// clang-format off
#include <glm/detail/qualifier.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <glm/ext/quaternion_geometric.hpp>
#include <glm/ext/quaternion_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/geometric.hpp>
#include <iostream>
#include "../glad/include/glad/glad.h"
#include <GLFW/glfw3.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <filesystem>
// clang-format on
using namespace std;

class Camera
{
public:
  glm::vec3 eye;
  glm::vec3 looking_at;
  glm::vec3 up;
  glm::vec3 front;
  glm::vec3 right;

  float yaw = -90.0f;
  float pitch = 0.0f;
  Camera(glm::vec3 eye, glm::vec3 looking_at, glm::vec3 up)
  {
    this->eye = eye;
    this->looking_at = looking_at;
    this->up = glm::normalize(up);

    front = glm::normalize(looking_at - eye);

    right = glm::normalize(glm::cross(front, this->up));
    pitch = glm::degrees(asin(front.y));
    yaw = glm::degrees(atan2(front.z, front.x));
  }

  void moveCameraInDirection(float frontspeed, float rightspeed, float upspeed,
                             float deltaTime)
  {
    eye += 100.0f * deltaTime * frontspeed *
           normalize(glm::vec3(front.x, 0, front.z));
    eye += 100.0f * deltaTime * rightspeed *
           normalize(glm::vec3(right.x, 0, right.z));
    eye += 100.0f * deltaTime * upspeed * up;
    looking_at = eye + front;
  }

  void rotate(float yawDelta, float pitchDelta)
  {
    yaw += yawDelta;
    pitch += pitchDelta;

    if (pitch > 89.0f)
      pitch = 89.0f;
    if (pitch < -89.0f)
      pitch = -89.0f;

    glm::vec3 newFront;
    newFront.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    newFront.y = sin(glm::radians(pitch));
    newFront.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    front = glm::normalize(newFront);

    right = glm::normalize(glm::cross(front, up));
    looking_at = eye + front;
  }
};

class Scene
{
public:
  // particle system
  glm::vec3 position;
  glm::vec3 expulsionDirection;
  float spread;
  float gravity;
  float TTL;
  Camera *camera;
  vector<float> x;
  vector<float> y;
  vector<float> z;
  vector<float> vx;
  vector<float> vy;
  vector<float> vz;
  vector<float> time;
  Scene(Camera *camera, glm::vec3 position, glm::vec3 expulsionDirection, float spread, float gravity, float TTL)
  {
    this->camera = camera;
    this->position = position;
    this->expulsionDirection = expulsionDirection;
    this->spread = spread;
    this->gravity = gravity;
    this->TTL = TTL;
  }
  void createParticle()
  {
    x.push_back(position.x);
    y.push_back(position.y);
    z.push_back(position.z);

    vx.push_back(expulsionDirection.x + ((rand() % 100) / 100.0f - 0.5f) * spread);
    vy.push_back(expulsionDirection.y + ((rand() % 100) / 100.0f - 0.5f) * spread);
    vz.push_back(expulsionDirection.z + ((rand() % 100) / 100.0f - 0.5f) * spread);
    time.push_back(0.0f);
  }
  void updateScene(float deltaTime)
  {
    for (int i = 0; i < x.size(); i++)
    {
      vy[i] -= gravity * deltaTime;
      x[i] += vx[i] * deltaTime;
      y[i] += vy[i] * deltaTime;
      z[i] += vz[i] * deltaTime;
      time[i] += deltaTime;
    }
    for (int i = (int)x.size() - 1; i >= 0; i--)
    {
      if (time[i] > TTL)
      {
        x.erase(x.begin() + i);
        y.erase(y.begin() + i);
        z.erase(z.begin() + i);
        vx.erase(vx.begin() + i);
        vy.erase(vy.begin() + i);
        vz.erase(vz.begin() + i);
        time.erase(time.begin() + i);
      }
    }
  }
};

// loadaj shader
unsigned int make_module(const std::string &filepath,
                         unsigned int module_type)

{

  std::ifstream file;
  std::stringstream bufferedLines;
  std::string line;
  file.open(filepath);
  while (std::getline(file, line))
  {
    bufferedLines << line << "\n";
  }
  std::string shaderSource = bufferedLines.str();
  const char *shaderSrc = shaderSource.c_str();
  bufferedLines.str("");
  file.close();

  unsigned int shaderModule = glCreateShader(module_type);
  glShaderSource(shaderModule, 1, &shaderSrc, NULL);
  glCompileShader(shaderModule);

  GLint success;
  glGetShaderiv(shaderModule, GL_COMPILE_STATUS, &success);
  if (success != GL_TRUE)
  {
    char errorLog[1024];
    glGetShaderInfoLog(shaderModule, 1024, NULL, errorLog);
    std::cout << "Shader error:\n"
              << errorLog << std::endl;
  }
  return shaderModule;
}
// compajliraj shader
unsigned int make_shader(const std::string &vertex_filepath,
                         const std::string &fragment_filepath)
{
  std::vector<unsigned int> modules;
  modules.push_back(make_module(vertex_filepath, GL_VERTEX_SHADER));
  modules.push_back(make_module(fragment_filepath, GL_FRAGMENT_SHADER));

  unsigned int shader = glCreateProgram();
  for (unsigned int shaderModule : modules)
    glAttachShader(shader, shaderModule);
  glLinkProgram(shader);

  GLint success;
  glGetProgramiv(shader, GL_LINK_STATUS, &success);
  if (success != GL_TRUE)
  {
    char errorLog[1024];
    glGetProgramInfoLog(shader, 1024, NULL, errorLog);
    std::cout << "Link error:\n"
              << errorLog << std::endl;
  }
  for (unsigned int shaderModule : modules)
    glDeleteShader(shaderModule);

  return shader;
}

GLuint loadBMP(const char *path)
{
  int w, h, channels;
  stbi_set_flip_vertically_on_load(1);                        
  unsigned char *data = stbi_load(path, &w, &h, &channels, 4); 
  if (!data)
  {
    printf("Cannot load %s\n", path);
    return 0;
  }

  GLuint tex;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  stbi_image_free(data);
  return tex;
}
int main()
{
  Camera camera(glm::vec3(50.0f, 50.0f, 50.0f), glm::vec3(0.0f, 0.0f, 0.0f),
                glm::vec3(0.0f, 1.0f, 0.0f));

  Scene scene(&camera, glm::vec3(0.0f, 10.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), 100, 100.0f, 5.0f);

  if (!glfwInit())
    return -1;

  GLFWwindow *window = glfwCreateWindow(1920, 1080, "Animation", NULL, NULL);
  glfwMakeContextCurrent(window);

  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
  {
    std::cout << "Couldn't load opengl" << std::endl;
    glfwTerminate();
    return -1;
  }
  // init texture shader
  unsigned int billboardShader =
      make_shader("./src/shaders/billboard.vert", "./src/shaders/billboard.frag");
  GLuint billboardTex = loadBMP("./src/textures/snow.bmp");

  float quad[] = {-0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, 0.5f, 0.5f};
  unsigned int billVAO, billVBO;
  glGenVertexArrays(1, &billVAO);
  glGenBuffers(1, &billVBO);
  glBindVertexArray(billVAO);
  glBindBuffer(GL_ARRAY_BUFFER, billVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glBindVertexArray(0);
  float globalTime = 0.0f;
  float moveSpeed;
  double xPrev = 1920.0 / 2;
  double yPrev = 1080.0 / 2;
  double sensitivity = 0.09;
  bool pause = false;
  glfwGetCursorPos(window, &xPrev, &yPrev); 
  while (!glfwWindowShouldClose(window))
  {
    static double lastTime = glfwGetTime();
    double now = glfwGetTime();
    double deltaTime = now - lastTime;
    moveSpeed = 0.8;

    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
    {
      moveSpeed = 0.6;
    }
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS)
    {
      pause = true;
    }    
    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS)
    {
      pause = false;
    }
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    {
      camera.moveCameraInDirection(moveSpeed, 0, 0, deltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
      camera.moveCameraInDirection(-moveSpeed, 0, 0, deltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    {
      camera.moveCameraInDirection(0, -moveSpeed, 0, deltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    {
      camera.moveCameraInDirection(0, moveSpeed, 0, deltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    {
      camera.moveCameraInDirection(0, 0, moveSpeed, deltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    {
      camera.moveCameraInDirection(0, 0, -moveSpeed, deltaTime);
    }

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
      glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
    if ((glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS))
    {
      glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }

    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);
    double dx = xpos - xPrev;
    double dy = ypos - yPrev;

    xPrev = xpos;
    yPrev = ypos;

    if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED &&
        (dx != 0 or dy != 0))
    {
      camera.rotate(sensitivity * dx, -sensitivity * dy);
    }
    glm::mat4 view = glm::lookAt(camera.eye, camera.looking_at, camera.up);
    glm::mat4 projection =
        glm::perspective(glm::radians(45.0f), 1920.0f / 1080.0f, 0.1f, 1000000.0f);

    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
    glfwPollEvents();
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    lastTime = now;

    if (pause == false)
    {
      if (globalTime > 0.03f)
      {
        scene.createParticle();
        globalTime = 0.0f;
      }

      scene.updateScene(deltaTime);
      globalTime += deltaTime;
    }

    glUseProgram(billboardShader);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glUniformMatrix4fv(glGetUniformLocation(billboardShader, "view"), 1, GL_FALSE,
                       glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(billboardShader, "projection"), 1, GL_FALSE,
                       glm::value_ptr(projection));
      glUniform3fv(glGetUniformLocation(billboardShader, "eye"), 1, glm::value_ptr(camera.eye));
    glUniform2f(glGetUniformLocation(billboardShader, "size"), 5.0f, 5.0f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, billboardTex);
    glBindVertexArray(billVAO);
    for (int i = 0; i < scene.x.size(); i++)
    {
      glUniform3f(glGetUniformLocation(billboardShader, "center"), scene.x[i],
                  scene.y[i],
                  scene.z[i]);
      glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    glfwSwapBuffers(window);
  }

  glDeleteVertexArrays(1, &billVAO);
  glDeleteBuffers(1, &billVBO);
  glDeleteTextures(1, &billboardTex);
  glDeleteProgram(billboardShader);
  glfwTerminate();
  return 0;
}