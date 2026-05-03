#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec3 aNormal;
    out vec3 FragPos;
    out vec3 Normal;
    uniform mat4 model;
    uniform mat4 view;
    uniform mat4 projection;
    void main() {
        FragPos = vec3(model * vec4(aPos, 1.0));
        Normal = mat3(transpose(inverse(model))) * aNormal;
        gl_Position = projection * view * vec4(FragPos, 1.0);
    }
)";

const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    in vec3 Normal;
    in vec3 FragPos;
    uniform vec3 lightPos;
    uniform vec3 viewPos;
    uniform vec3 lightColor;
    uniform vec3 objectColor;
    uniform bool isEmissive;
    uniform bool usePointLights;

    void main() {
        if(isEmissive) {
            FragColor = vec4(objectColor, 1.0);
            return;
        }
        vec3 norm = normalize(Normal);
        vec3 lightDir = normalize(lightPos - FragPos);
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 ambient = 0.25 * lightColor;
        vec3 diffuse = diff * lightColor;

        vec3 cityGlow = vec3(0.0);
        if(usePointLights) {
            float distToLamp = min(abs(FragPos.z - 13.0), abs(FragPos.z + 13.0));
            cityGlow = vec3(1.0, 0.9, 0.6) * (1.0 / (1.0 + 0.08 * distToLamp * distToLamp)) * 0.4;
        }

        vec3 result = (ambient + diffuse + cityGlow) * objectColor;
        FragColor = vec4(result, 1.0);
    }
)";

class Camera {
public:
    glm::vec3 Position = glm::vec3(0, 8, 60);
    glm::vec3 Front = glm::vec3(0, 0, -1);
    glm::vec3 Up = glm::vec3(0, 1, 0);
    float Yaw = -90.0f, Pitch = 0.0f, lastX = 640, lastY = 360;
    bool firstMouse = true;

    glm::mat4 GetViewMatrix() { return glm::lookAt(Position, Position + Front, Up); }
    void ProcessMouse(float xoff, float yoff) {
        Yaw += xoff * 0.1f; Pitch += yoff * 0.1f;
        if (Pitch > 89.0f) Pitch = 89.0f; if (Pitch < -89.0f) Pitch = -89.0f;
        Front = glm::normalize(glm::vec3(cos(glm::radians(Yaw)) * cos(glm::radians(Pitch)), sin(glm::radians(Pitch)), sin(glm::radians(Yaw)) * cos(glm::radians(Pitch))));
    }
    void ProcessKeyboard(GLFWwindow* window, float dt) {
        float s = 25.0f * dt;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) Position += Front * s;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) Position -= Front * s;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) Position -= glm::normalize(glm::cross(Front, Up)) * s;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) Position += glm::normalize(glm::cross(Front, Up)) * s;
    }
};

Camera cam;
void mouse_cb(GLFWwindow* w, double x, double y) {
    if (cam.firstMouse) { cam.lastX = (float)x; cam.lastY = (float)y; cam.firstMouse = false; }
    cam.ProcessMouse((float)x - cam.lastX, cam.lastY - (float)y);
    cam.lastX = (float)x; cam.lastY = (float)y;
}

unsigned int cubeVAO, sphereVAO, sphereIndexCount, shaderProgram;
bool isDay = true;

void drawShape(bool sphere, glm::vec3 p, glm::vec3 s, glm::vec3 c, bool em = false, float rotX = 0.0f) {
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, p);
    if (rotX != 0.0f) model = glm::rotate(model, rotX, glm::vec3(0, 0, 1));
    model = glm::scale(model, s);

    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniform3fv(glGetUniformLocation(shaderProgram, "objectColor"), 1, &c[0]);
    glUniform1i(glGetUniformLocation(shaderProgram, "isEmissive"), em);

    if (sphere) { glBindVertexArray(sphereVAO); glDrawElements(GL_TRIANGLES, sphereIndexCount, GL_UNSIGNED_INT, 0); }
    else { glBindVertexArray(cubeVAO); glDrawArrays(GL_TRIANGLES, 0, 36); }
}void setupCube() {
    float v[] = { -0.5f,-0.5f,-0.5f,0,0,-1, 0.5f,-0.5f,-0.5f,0,0,-1, 0.5f,0.5f,-0.5f,0,0,-1, 0.5f,0.5f,-0.5f,0,0,-1, -0.5f,0.5f,-0.5f,0,0,-1, -0.5f,-0.5f,-0.5f,0,0,-1, -0.5f,-0.5f,0.5f,0,0,1, 0.5f,-0.5f,0.5f,0,0,1, 0.5f,0.5f,0.5f,0,0,1, 0.5f,0.5f,0.5f,0,0,1, -0.5f,0.5f,0.5f,0,0,1, -0.5f,-0.5f,0.5f,0,0,1, -0.5f,0.5f,0.5f,-1,0,0, -0.5f,0.5f,-0.5f,-1,0,0, -0.5f,-0.5f,-0.5f,-1,0,0, -0.5f,-0.5f,-0.5f,-1,0,0, -0.5f,-0.5f,0.5f,-1,0,0, -0.5f,0.5f,0.5f,-1,0,0, 0.5f,0.5f,0.5f,1,0,0, 0.5f,0.5f,-0.5f,1,0,0, 0.5f,-0.5f,-0.5f,1,0,0, 0.5f,-0.5f,-0.5f,1,0,0, 0.5f,-0.5f,0.5f,1,0,0, 0.5f,0.5f,0.5f,1,0,0, -0.5f,-0.5f,-0.5f,0,-1,0, 0.5f,-0.5f,-0.5f,0,-1,0, 0.5f,-0.5f,0.5f,0,-1,0, 0.5f,-0.5f,0.5f,0,-1,0, -0.5f,-0.5f,0.5f,0,-1,0, -0.5f,-0.5f,-0.5f,0,-1,0, -0.5f,0.5f,-0.5f,0,1,0, 0.5f,0.5f,-0.5f,0,1,0, 0.5f,0.5f,0.5f,0,1,0, 0.5f,0.5f,0.5f,0,1,0, -0.5f,0.5f,0.5f,0,1,0, -0.5f,0.5f,-0.5f,0,1,0 };
    unsigned int VBO; glGenVertexArrays(1, &cubeVAO); glGenBuffers(1, &VBO)
