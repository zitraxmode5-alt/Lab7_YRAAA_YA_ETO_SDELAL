#define GLFW_DLL
#define GLEW_DLL
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "shader.h"
#include "Model.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

// Настройки камеры
glm::vec3 cameraPos = glm::vec3(0.0f, 5.0f, 12.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, -0.2f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

bool firstMouse = true;
float yaw = -90.0f;
float pitch = -10.0f;
float lastX = 512.0f;
float lastY = 384.0f;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

glm::vec3 lightPos = glm::vec3(8.0f, 12.0f, 8.0f);

// ========== КИНЕМАТИКА ==========
float angle1 = 0.0f;      // Q/E - вращение колонны вокруг Y
float angle2 = 0.0f;      // R/F - вращение плеча вокруг X
float angle3 = 0.0f;      // V/B - вращение штанги вокруг X

const float ROT_SPEED = 60.0f;

// ===== ТОЧНЫЕ КООРДИНАТЫ ИЗ BLENDER =====
// Точка 1 (центр основания Cube) - для центрирования всей модели
const float BASE_CENTER_X = 1.08f;
const float BASE_CENTER_Y = -0.68f;
const float BASE_CENTER_Z = -0.05f;

// ===== ШАРНИР 1: где Cube2 соединяется с Cilindr =====
const float JOINT1_X = 1.08f;
const float JOINT1_Y = -0.076f;
const float JOINT1_Z = -0.428f;

// ===== ШАРНИР 2: где Cilindr соединяется с Cube1 =====
const float JOINT2_X = 1.08f;
const float JOINT2_Y = 1.00f;
const float JOINT2_Z = -0.43f;

// Матрицы
glm::mat4 mat0 = glm::mat4(1.0f);  // основание (Cube)
glm::mat4 mat1 = glm::mat4(1.0f);  // колонна (Cube2)
glm::mat4 mat2 = glm::mat4(1.0f);  // плечо (Cilindr)
glm::mat4 mat3 = glm::mat4(1.0f);  // штанга (Cube1)

void recalcMatrices()
{
    // Центрирование всей модели (переносим так, чтобы основание было в 0,0,0)
    glm::mat4 world = glm::translate(glm::mat4(1.0f),
        glm::vec3(-BASE_CENTER_X, -BASE_CENTER_Y, -BASE_CENTER_Z));

    // ===== 1. Основание (Cube) - неподвижно =====
    mat0 = world;

    // ===== 2. КОЛОННА (Cube2) - вращение вокруг Y =====
    glm::mat4 column = glm::mat4(1.0f);
    column = glm::translate(column, glm::vec3(BASE_CENTER_X, BASE_CENTER_Y, BASE_CENTER_Z));
    column = glm::rotate(column, glm::radians(angle1), glm::vec3(0.0f, 1.0f, 0.0f));
    column = glm::translate(column, glm::vec3(-BASE_CENTER_X, -BASE_CENTER_Y, -BASE_CENTER_Z));
    mat1 = world * column;

    // ===== 3. ПЛЕЧО (Cilindr) - вращение вокруг X в ШАРНИРЕ 1 =====
    glm::mat4 arm = glm::mat4(1.0f);
    arm = glm::translate(arm, glm::vec3(JOINT1_X, JOINT1_Y, JOINT1_Z));
    arm = glm::rotate(arm, glm::radians(angle2), glm::vec3(1.0f, 0.0f, 0.0f));
    arm = glm::translate(arm, glm::vec3(-JOINT1_X, -JOINT1_Y, -JOINT1_Z));
    mat2 = world * column * arm;

    // ===== 4. ШТАНГА (Cube1) - вращение вокруг X в ШАРНИРЕ 2 =====
    glm::mat4 stick = glm::mat4(1.0f);
    stick = glm::translate(stick, glm::vec3(JOINT2_X, JOINT2_Y, JOINT2_Z));
    stick = glm::rotate(stick, glm::radians(angle3), glm::vec3(1.0f, 0.0f, 0.0f));
    stick = glm::translate(stick, glm::vec3(-JOINT2_X, -JOINT2_Y, -JOINT2_Z));
    mat3 = world * column * arm * stick;
}

void processInput(GLFWwindow* window)
{
    float cameraSpeed = 5.0f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cameraPos += cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cameraPos -= cameraSpeed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;

    bool changed = false;

    // Q/E - вращение колонны
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) { angle1 += ROT_SPEED * deltaTime; changed = true; }
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) { angle1 -= ROT_SPEED * deltaTime; changed = true; }

    // R/F - вращение плеча
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) { angle2 += ROT_SPEED * deltaTime; changed = true; }
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) { angle2 -= ROT_SPEED * deltaTime; changed = true; }

    // V/B - вращение штанги
    if (glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS) { angle3 += ROT_SPEED * deltaTime; changed = true; }
    if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS) { angle3 -= ROT_SPEED * deltaTime; changed = true; }

    if (changed) recalcMatrices();
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse) {
        lastX = (float)xpos;
        lastY = (float)ypos;
        firstMouse = false;
    }

    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    lastX = (float)xpos;
    lastY = (float)ypos;

    xoffset *= 0.1f;
    yoffset *= 0.1f;
    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)  pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

int main()
{
    if (!glfwInit()) return -1;

    GLFWwindow* window = glfwCreateWindow(1024, 768, "KUKA KR 120 R3200 PA", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glewInit();
    glEnable(GL_DEPTH_TEST);

    Shader ourShader;

    std::string modelPath = "models/blend.obj";
    std::cout << "Загрузка модели из: " << modelPath << std::endl;
    Model ourModel(modelPath);

    std::cout << "Загружено мешей: " << ourModel.meshes.size() << std::endl;

    recalcMatrices();

    std::cout << "\n========== УПРАВЛЕНИЕ ==========" << std::endl;
    std::cout << "Q/E  - вращение колонны" << std::endl;
    std::cout << "R/F  - вращение плеча" << std::endl;
    std::cout << "V/B  - вращение штанги" << std::endl;
    std::cout << "W/A/S/D + мышь - управление камерой" << std::endl;
    std::cout << "================================\n" << std::endl;

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);
        glfwPollEvents();

        glClearColor(0.12f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ourShader.use();

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), 1024.0f / 768.0f, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        ourShader.setMat4("projection", projection);
        ourShader.setMat4("view", view);

        // Настройка освещения
        ourShader.setVec3("light.position", lightPos);
        ourShader.setVec3("light.ambient", glm::vec3(0.25f));
        ourShader.setVec3("light.diffuse", glm::vec3(0.85f));
        ourShader.setVec3("light.specular", glm::vec3(1.0f));

        // ===== ЦВЕТ KUKA (ОРАНЖЕВЫЙ RAL 2003) =====
        ourShader.setVec3("material.ambient", glm::vec3(0.5f, 0.25f, 0.05f));
        ourShader.setVec3("material.diffuse", glm::vec3(1.0f, 0.55f, 0.1f));   // яркий оранжевый
        ourShader.setVec3("material.specular", glm::vec3(0.8f, 0.6f, 0.3f));
        ourShader.setFloat("material.shininess", 60.0f);

        ourShader.setVec3("viewPos", cameraPos);

        // Отрисовка всех мешей
        for (unsigned int i = 0; i < ourModel.meshes.size(); i++)
        {
            glm::mat4 model = glm::mat4(1.0f);

            switch (i)
            {
            case 0: model = mat0; break;  // Cube - основание
            case 1: model = mat1; break;  // Cube2 - колонна (Q/E)
            case 2: model = mat2; break;  // Cilindr - плечо (R/F)
            case 3: model = mat3; break;  // Cube1 - штанга (V/B)
            default: model = glm::mat4(1.0f); break;
            }

            ourShader.setMat4("model", model);
            glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(model)));
            ourShader.setMat3("normalMatrix", normalMatrix);

            ourModel.meshes[i].Draw();
        }

        glfwSwapBuffers(window);
    }

    glfwTerminate();
    return 0;
}