#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>

// --- GLOBALS FOR TRANSFORMATIONS ---
glm::vec3 objectPosition(0.0f, 0.0f, -5.0f);
glm::vec3 objectScale(1.0f, 1.0f, 1.0f);
float rotationAngleX = 0.0f;
float rotationAngleY = 0.0f;

// --- SIMPLE OBJ LOADER (Vertices & Faces Only) ---
bool loadSimpleOBJ(const char* path, std::vector<glm::vec3>& out_vertices) {
    std::vector<glm::vec3> temp_vertices;
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Impossible to open the file: " << path << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string lineHeader;
        iss >> lineHeader;

        if (lineHeader == "v") {
            glm::vec3 vertex;
            iss >> vertex.x >> vertex.y >> vertex.z;
            temp_vertices.push_back(vertex);
        }
        else if (lineHeader == "f") {
            unsigned int vertexIndex[3];
            std::string v1, v2, v3;
            iss >> v1 >> v2 >> v3;

            // Extract just the first number (vertex index) before any slashes
            vertexIndex[0] = std::stoi(v1.substr(0, v1.find('/')));
            vertexIndex[1] = std::stoi(v2.substr(0, v2.find('/')));
            vertexIndex[2] = std::stoi(v3.substr(0, v3.find('/')));

            out_vertices.push_back(temp_vertices[vertexIndex[0] - 1]);
            out_vertices.push_back(temp_vertices[vertexIndex[1] - 1]);
            out_vertices.push_back(temp_vertices[vertexIndex[2] - 1]);
        }
    }
    return true;
}

// --- SHADERS ---
const char* vertexShaderSource = R"glsl(
#version 330 core
layout (location = 0) in vec3 aPos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)glsl";

const char* fragmentShaderSource = R"glsl(
#version 330 core
out vec4 FragColor;
void main() {
    FragColor = vec4(1.0f, 0.5f, 0.2f, 1.0f); // Orange wireframe color
}
)glsl";

// --- INPUT HANDLING ---
void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float translationSpeed = 0.05f;
    float rotationSpeed = 1.0f;
    float scaleSpeed = 0.01f;

    // Translation (Arrow Keys)
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) objectPosition.y += translationSpeed;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) objectPosition.y -= translationSpeed;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) objectPosition.x -= translationSpeed;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) objectPosition.x += translationSpeed;

    // Rotation (W, A, S, D) - Rotates around its own axis
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) rotationAngleX -= rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) rotationAngleX += rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) rotationAngleY -= rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) rotationAngleY += rotationSpeed;

    // Scaling (Z to shrink, X to grow)
    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS) objectScale += glm::vec3(scaleSpeed);
    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS) {
        objectScale -= glm::vec3(scaleSpeed);
        // Prevent negative scaling
        if (objectScale.x < 0.1f) objectScale = glm::vec3(0.1f);
    }
}

int main() {
    // 1. Initialize GLFW & Setup Window
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "Assignment 3 - Chair Model", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    // 2. Initialize GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return -1;

    // 3. Compile Shaders
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // 4. Load OBJ File
    std::vector<glm::vec3> vertices;
    // IMPORTANT: Make sure chair.obj is in the same directory as your main.cpp
    if (!loadSimpleOBJ("model.obj", vertices)) {
        std::cerr << "Failed to load model.obj. Check file path." << std::endl;
        return -1;
    }

    // 5. Setup VAO/VBO
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), &vertices[0], GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);

    // REQUIREMENTS: Draw in Wireframe mode
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glEnable(GL_DEPTH_TEST);

    // 6. Render Loop
    while (!glfwWindowShouldClose(window)) {
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        // Transformation Matrices
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 100.0f);
        glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.5f, -3.0f));

        // Model Matrix - Order matters! Translate -> Rotate -> Scale guarantees it rotates in place.
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, objectPosition);
        model = glm::rotate(model, glm::radians(rotationAngleX), glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::rotate(model, glm::radians(rotationAngleY), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, objectScale);

        // Send to shader
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

        // Draw Object
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, vertices.size());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();

    return 0;
}