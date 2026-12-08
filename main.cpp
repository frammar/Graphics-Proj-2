#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "camera.h"
#include "shader.h"
#include "model.h"
#include "player.h"
#include "interactable.h"
#include "scene.h"
#include "scene_lobby.h"
#include "scene_surgery.h"
#include "horror.h"
#include "ui.h"

const int scrW = 1280, SCR_HEIGHT = 720;

float deltaTime = 0.0f, last_frame = 0.0f;

Scene scenes[2];
int curScene = 1;

Player player;

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    int f = 0, s = 0;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) f += 1;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) f -= 1;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) s += 1;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) s -= 1;
    move_player(player, f, s, deltaTime);
    keepInside(player, scenes[curScene]);

    int turnYaw = 0, turn_pitch = 0;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) turnYaw += 1;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) turnYaw -= 1;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) turn_pitch += 1;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) turn_pitch -= 1;
    TurnPlayer(player, turnYaw, turn_pitch, deltaTime);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS) return;

    if (key == GLFW_KEY_P)
        player.thirdPerson = !player.thirdPerson;
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

glm::mat4 makeModelMat(const SceneObject& obj)
{
    glm::mat4 m = glm::mat4(1.0f);
    m = glm::translate(m, obj.position);
    m = glm::rotate(m, glm::radians(obj.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    m = glm::rotate(m, glm::radians(obj.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::rotate(m, glm::radians(obj.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    m = glm::scale(m, obj.scale);
    return m;
}

void draw_scene(Scene& sc, Shader& shader)
{
    for (int i = 0; i < (int)sc.objects.size(); i++)
    {
        SceneObject& o = sc.objects[i];
        if (o.model == nullptr)
            continue;

        shader.setMat4("model", makeModelMat(o));
        o.model->Draw(shader);
    }
}

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(scrW, SCR_HEIGHT, "Abandoned Hospital", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, key_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD\n";
        return -1;
    }

    int fbW, fb_h;
    glfwGetFramebufferSize(window, &fbW, &fb_h);
    glViewport(0, 0, fbW, fb_h);
    glEnable(GL_DEPTH_TEST);
    glfwSwapInterval(1);

    Shader ourShader("shaders/lighting.vert", "shaders/lighting.frag");

    buildLobby(scenes[0]);
    buildSurgery(scenes[1]);

    player.model = new Model("models/player/security_guard/security_guard.obj");
    player.position = scenes[curScene].playerStart;

    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        deltaTime = now - last_frame;
        last_frame = now;

        processInput(window);

        glClearColor(0.02f, 0.02f, 0.03f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ourShader.use();

        glfwGetFramebufferSize(window, &fbW, &fb_h);
        float aspect = (fb_h > 0) ? (float)fbW / (float)fb_h : 1.0f;
        Scene& sc = scenes[curScene];
        glm::mat4 Projection = glm::perspective(glm::radians(FOV_deg), aspect, 0.1f, 100.0f);
        glm::mat4 view = PlayerView(player, sc);

        ourShader.setMat4("projection", Projection);
        ourShader.setMat4("view", view);

        draw_scene(scenes[curScene], ourShader);
        if (player.thirdPerson)
            drawPlayer(player, ourShader);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
