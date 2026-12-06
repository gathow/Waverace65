#define GLFW_INCLUDE_NONE
#define STB_IMAGE_IMPLEMENTATION
#define TINYOBJLOADER_IMPLEMENTATION
#include <vector>
#include <cmath>
#include <algorithm>

#include "tiny_obj_loader.h"
#include "stb_image.h"
#include <shader.h>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/constants.hpp>


using namespace std;
using namespace glm;
int fbWidth, fbHeight;

//Deltatime
float deltaTime = 0.0f;	// Time between current frame and last frame
float lastFrame = 0.0f; // Time of last frame
//Camera
float playerYaw = 0.0f;
vec3 playerPos = vec3(0.0f, -1.7f, 0.0f);
vec3 followOffset = vec3(-2.0f, 4.5f, -10.0f);
vec3 cameraPos   = vec3(0.0f, 0.0f, 3.0f);
vec3 cameraFront = vec3(0.0f, 0.0f, 1.0f);
vec3 cameraUp    = vec3(0.0f, 1.0f,  0.0f);

float playerSpeed = 0.0f;
const float maxPlayerSpeed = 7.0f;
const float acceleration = 0.8f;
const float deceleration = 4.0f;


struct Vertex {
    float x, y, z;
    float u, v;
};

struct Object {
    string name;
    unsigned int VAO = 0;
    unsigned int VBO = 0;
    unsigned int texture = 0;
    GLsizei vertexCount = 0;
};

struct Water {
    unsigned int VAO = 0;
    unsigned int VBO = 0;
    unsigned int texture = 0;
    GLsizei vertexCount = 0;
    vector<Vertex> vertices;
    vector<Vertex> baseVertices; // Undeformed grid positions
};

struct GerstnerWave {
    vec2 direction;  // Normalized direction of travel
    float amplitude;
    float wavelength;
    float speed;
    float steepness;
};

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    fbWidth = width;
    fbHeight = height;
    glViewport(0, 0, fbWidth, fbHeight);
}
 
vec3 playerForward()
{
    return normalize(vec3(sin(playerYaw), 0.0f, cos(playerYaw)));
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    const float turnSpeed = radians(50.0f) * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        playerSpeed = std::min(
            playerSpeed + acceleration * deltaTime,
            maxPlayerSpeed
        );
    } else if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        playerSpeed = std::max(
            playerSpeed - acceleration * deltaTime,
            -maxPlayerSpeed
        );
    } else if (playerSpeed > 0.0f) {
        playerSpeed = std::max(
            0.0f,
            playerSpeed - deceleration * deltaTime
        );
    } else {
        playerSpeed = std::min(
            0.0f,
            playerSpeed + deceleration * deltaTime
        );
    }

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        playerYaw -= turnSpeed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        playerYaw += turnSpeed;

    playerPos += playerForward() * playerSpeed * deltaTime;
}


Water CreateWater(const string& textureFile, int cellsX, int cellsZ, float sizeX, float sizeZ)
{
    Water water;

    // Triangle list: 2 triangles per grid cell, 3 vertices per triangle.
    for (int z = 0; z < cellsZ; ++z) {
        for (int x = 0; x < cellsX; ++x) {
            float x0 = -sizeX * 0.5f + sizeX * x / cellsX;
            float x1 = -sizeX * 0.5f + sizeX * (x + 1) / cellsX;
            float z0 = -sizeZ * 0.5f + sizeZ * z / cellsZ;
            float z1 = -sizeZ * 0.5f + sizeZ * (z + 1) / cellsZ;

            float u0 = static_cast<float>(x) / cellsX;
            float u1 = static_cast<float>(x + 1) / cellsX;
            float v0 = static_cast<float>(z) / cellsZ;
            float v1 = static_cast<float>(z + 1) / cellsZ;

            // Two triangles forming this grid cell
            water.vertices.push_back({x0, 0, z0, u0, v0});
            water.vertices.push_back({x1, 0, z0, u1, v0});
            water.vertices.push_back({x0, 0, z1, u0, v1});

            water.vertices.push_back({x1, 0, z0, u1, v0});
            water.vertices.push_back({x1, 0, z1, u1, v1});
            water.vertices.push_back({x0, 0, z1, u0, v1});
        }
    }
    int width, height, channels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(textureFile.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    water.baseVertices = water.vertices;
    water.vertexCount = static_cast<GLsizei>(water.vertices.size());
    
    glGenTextures(1, &water.texture);
    glBindTexture(GL_TEXTURE_2D, water.texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(data);

    glGenVertexArrays(1, &water.VAO);
    glGenBuffers(1, &water.VBO);

    glBindVertexArray(water.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, water.VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 water.vertices.size() * sizeof(Vertex),
                 water.vertices.data(),
                 GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    return water;
}

const vector<GerstnerWave> waves = {
    { normalize(vec2( 1.0f,  0.25f)), 0.22f, 7.0f, 1.4f, 0.55f },
    { normalize(vec2(-0.45f,  1.0f)), 0.12f, 4.0f, 1.8f, 0.45f },
    { normalize(vec2( 0.7f, -1.0f)), 0.06f, 2.5f, 2.2f, 0.35f }
};

vec3 gerstnerPosition(float x, float z, float time)
{
    vec3 position(x, 0.0f, z);

    for (const GerstnerWave& wave : waves) {
        const float k = 2.0f * pi<float>() / wave.wavelength;
        const float phase =
            k * dot(wave.direction, vec2(x, z)) - wave.speed * time;

        const float waveHeight = wave.amplitude * sin(phase);
        const float horizontalDisplacement =
            wave.steepness * wave.amplitude * cos(phase);

        position.x += wave.direction.x * horizontalDisplacement;
        position.z += wave.direction.y * horizontalDisplacement;
        position.y += waveHeight;
    }

    return position;
}

float gerstnerHeight(float x, float z, float time)
{
    return gerstnerPosition(x, z, time).y;
}

void updateWater(Water& water, float time)
{
    for (size_t i = 0; i < water.vertices.size(); ++i) {
        const Vertex& base = water.baseVertices[i];
        const vec3 p = gerstnerPosition(base.x, base.z, time);

        water.vertices[i].x = p.x;
        water.vertices[i].y = p.y;
        water.vertices[i].z = p.z;
    }

    glBindBuffer(GL_ARRAY_BUFFER, water.VBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0,
                    water.vertices.size() * sizeof(Vertex),
                    water.vertices.data());
}


Object CreateObject(
    const string& objectName,
    const string& modelFile,
    const string& textureFile)
{
    Object object;
    object.name = objectName;

    tinyobj::ObjReader reader;
    reader.ParseFromFile(modelFile);

    const auto& attrib = reader.GetAttrib();
    const auto& shapes = reader.GetShapes();
    vector<Vertex> vertices;

    for (const auto& shape : shapes) {
        for (const auto& index : shape.mesh.indices) {
            if (index.vertex_index < 0)
                continue;

            const size_t p = 3 * static_cast<size_t>(index.vertex_index);
            Vertex vertex{};
            vertex.x = attrib.vertices[p];
            vertex.y = attrib.vertices[p + 1];
            vertex.z = attrib.vertices[p + 2];

            if (index.texcoord_index >= 0) {
                const size_t t = 2 * static_cast<size_t>(index.texcoord_index);
                vertex.u = attrib.texcoords[t];
                vertex.v = attrib.texcoords[t + 1];
            }

            vertices.push_back(vertex);
        }
    }
    int width, height, channels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(textureFile.c_str(), &width, &height, &channels, STBI_rgb_alpha);

    glGenTextures(1, &object.texture);
    glBindTexture(GL_TEXTURE_2D, object.texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(data);

    glGenVertexArrays(1, &object.VAO);
    glGenBuffers(1, &object.VBO);

    glBindVertexArray(object.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, object.VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    object.vertexCount = static_cast<GLsizei>(vertices.size());
    return object;
}

void drawObject(const Object& object, GLint modelLoc,
                float x, float y, float z, float yaw = 0.0f)
{
    mat4 model(1.0f);
    model = translate(model, vec3(x, y, z));
    model = rotate(model, yaw, vec3(0.0f, 1.0f, 0.0f));

    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, value_ptr(model));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, object.texture);
    glBindVertexArray(object.VAO);
    glDrawArrays(GL_TRIANGLES, 0, object.vertexCount);
    glBindVertexArray(0);
}


void drawWater(const Water& water, GLint modelLoc,
               float x, float y, float z)
{
    mat4 model = translate(mat4(1.0f), vec3(x, y, z));
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, value_ptr(model));

    glBindVertexArray(water.VAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, water.texture);
    glDrawArrays(GL_TRIANGLES, 0, water.vertexCount);
    glBindVertexArray(0);
}

//MAIN CODE
int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); 
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

GLFWwindow* window = glfwCreateWindow(800, 400, "WaveRace65", NULL, NULL);
glfwMakeContextCurrent(window);
gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
 
glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
glViewport(0, 0, fbWidth, fbHeight);

//MODEL LOADING
Shader ourShader("vertexshader.vs", "fragmentshader.fs");
Object tuna = CreateObject("Tuna", "Tuna-bl.obj", "Tuna_texture.png");
Object cube = CreateObject("Cube", "cube.obj", "Zuko.jpg");
Object cube2 = CreateObject("Cube", "cube.obj", "Zuko.jpg");
Water water = CreateWater("water.jpg", 500, 200, 100.0f, 100.0f);

//All rendering in here
while(!glfwWindowShouldClose(window))
{
//Time calculation
float currentFrame = glfwGetTime();
deltaTime = currentFrame - lastFrame;
lastFrame = currentFrame;  

//Water Calcs
vec3 forward = playerForward();

//input
processInput(window);
float PlayerwaterY = gerstnerHeight(playerPos.x, playerPos.z, currentFrame);
float ObjectWaterY = gerstnerHeight(6.0f, 0.0f, currentFrame);

//Shader
ourShader.use();
ourShader.setInt("texture1", 0);

//View Matrix
mat4 viewmatrix    = mat4(1.0f);
mat4 perspectiveprojection    = mat4(1.0f);

cameraPos = playerPos - forward * (-followOffset.z) + vec3(0.0f, followOffset.y, 0.0f);

viewmatrix = lookAt(cameraPos, playerPos, cameraUp);
perspectiveprojection = perspective(radians(45.0f), static_cast<float>(fbWidth) / static_cast<float>(fbHeight), 0.1f, 100.0f);

//Transformation matrixes -> Shader
int modelLoc = glGetUniformLocation(ourShader.ID, "model");
int viewLoc = glGetUniformLocation(ourShader.ID, "viewmatrix");
glUniformMatrix4fv(viewLoc, 1, GL_FALSE, value_ptr(viewmatrix));
int projectionLoc = glGetUniformLocation(ourShader.ID, "perspectiveprojection");
glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, value_ptr(perspectiveprojection)); 
int animateWaterLoc = glGetUniformLocation(ourShader.ID, "animateWater");

//Rendering
glEnable(GL_DEPTH_TEST); 
glClearColor(0.3490f, 0.7569f, 0.9804f, 1.0f);
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

glUniform1f(glGetUniformLocation(ourShader.ID, "time"), currentFrame);
glUniform1i(animateWaterLoc, GL_TRUE);
drawWater(water, modelLoc, 0.0f, 0.0f, 0.0f);

glUniform1i(glGetUniformLocation(ourShader.ID, "animateWater"), GL_FALSE);
drawObject(tuna, modelLoc, playerPos.x, playerPos.y + PlayerwaterY, playerPos.z, playerYaw);
drawObject(cube, modelLoc, 2.0f, 1.0f, 0.0f);
drawObject(cube2, modelLoc, 6.0f, -0.1f + ObjectWaterY, 0.0f);

//Buffer swap
glfwSwapBuffers(window);
glfwPollEvents();    

}

glfwTerminate();
return 0;
}
