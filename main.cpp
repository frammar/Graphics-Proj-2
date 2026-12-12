#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "config.h"
#include "camera.h"
#include "shader.h"
#include "model.h"
#include "player.h"
#include "interactable.h"
#include "scene.h"
#include "scene_lobby.h"
#include "scene_surgery.h"
#include "horror.h"
#include "lights.h"
#include "shadows.h"
#include "interaction.h"
#include "blackout.h"
#include "ui.h"

float deltaTime = 0.0f, lastFrame = 0.0f;

Scene scenes[2];
CollisionGrid grids[2];
RoomBox rooms[2];
int curScene = START_SCENE;   // the scene the game starts in (config.h)

Player player;
int highlighted = -1;      // object the player could interact with right now (drawn a bit brighter)
bool eWasDown = false;

// Go to another scene. Stops any running interaction first so nothing is left half-animated.
void switchScene(int n)
{
    cancelInteraction(scenes[curScene]);
    curScene = n;
    for (Interactable& it : scenes[n].interactables)
        it.knockArmed = true;   // the wet floor sign can fall once per visit
    player.position = scenes[n].playerStart;
    player.yaw = scenes[n].playerStartYaw;
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, KEY_QUIT) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // scene keys: 1 = lobby, 2 = surgery (any time, any order)
    bool playing = gameOverTime < 0.0f;   // after GAME OVER the zombie scene stays on screen
    if (glfwGetKey(window, KEY_SCENE_LOBBY) == GLFW_PRESS && curScene != 0 && playing) switchScene(0);
    if (glfwGetKey(window, KEY_SCENE_SURGERY) == GLFW_PRESS && curScene != 1 && playing) switchScene(1);

    // E starts an interaction, only on the frame it is pressed (holding it does nothing more),
    // and only with an object the player is close to and looking at
    bool eDown = glfwGetKey(window, KEY_INTERACT) == GLFW_PRESS;
    if (eDown && !eWasDown && inter.active < 0)
    {
        int i = findInteractable(scenes[curScene], player);
        if (i >= 0)
            startInteraction(scenes[curScene], i, player);
    }
    eWasDown = eDown;

    // the player can't move or turn while an interaction plays
    if (inter.active >= 0)
        return;

    int forward = 0, side = 0;
    if (glfwGetKey(window, KEY_FORWARD) == GLFW_PRESS) forward += 1;
    if (glfwGetKey(window, KEY_BACK) == GLFW_PRESS) forward -= 1;
    if (glfwGetKey(window, KEY_RIGHT) == GLFW_PRESS) side += 1;
    if (glfwGetKey(window, KEY_LEFT) == GLFW_PRESS) side -= 1;

    move_player(player, forward, side, deltaTime, grids[curScene]);
    keepInside(player, scenes[curScene]);


    int yawDir = 0, pitchDir = 0;
    if (glfwGetKey(window, KEY_TURN_RIGHT) == GLFW_PRESS) yawDir += 1;
    if (glfwGetKey(window, KEY_TURN_LEFT) == GLFW_PRESS) yawDir -= 1;
    if (glfwGetKey(window, KEY_LOOK_UP) == GLFW_PRESS) pitchDir += 1;
    if (glfwGetKey(window, KEY_LOOK_DOWN) == GLFW_PRESS) pitchDir -= 1;

    TurnPlayer(player, yawDir, pitchDir, deltaTime);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS) return;

    // horror and light keys work at any time, even during an interaction
    bool gameEnding = gameOverTime >= 0.0f || (inter.active >= 0 && scenes[curScene].interactables[inter.active].gameOver);
    if (key == KEY_HORROR && !gameEnding)
        toggleHorror(scenes);
    if (key == KEY_LAMPS)
        lampsOn = !lampsOn;
    if (key == KEY_FLASHLIGHT && !flashDead)
    {
        flashlightOn = !flashlightOn;
        playSound(SOUND_FLASH_CLICK);
    }
    if (key == KEY_DIMMER && lightLevel > LIGHT_LEVEL_MIN)
        lightLevel -= LIGHT_LEVEL_STEP;
    if (key == KEY_BRIGHTER && lightLevel < LIGHT_LEVEL_MAX)
        lightLevel += LIGHT_LEVEL_STEP;
    if (key == KEY_CONTROLS)
        showControls = !showControls;   // the controls list (ui.h)
    if (key == KEY_SPOT_COLOR)
        spotColorIndex = (spotColorIndex + 1) % NUM_SPOT_COLORS;

    if (inter.active >= 0) return;   // no camera switch in the middle of an interaction

    if (key == KEY_VIEW_TOP)   pressViewButton(VIEW_TOP, player);
    if (key == KEY_VIEW_FRONT) pressViewButton(VIEW_FRONT, player);
    if (key == KEY_VIEW_SIDE)  pressViewButton(VIEW_SIDE, player);
    if (key == KEY_VIEW_PERSP) pressViewButton(VIEW_PERSP, player);

    if (key == KEY_THIRD_PERSON)
        player.thirdPerson = !player.thirdPerson;

    if (key == KEY_SHADOWS)
        shadowsOn = !shadowsOn;
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

glm::mat4 makeModelMat(const SceneObject& obj)
{
    glm::mat4 modelMat = glm::mat4(1.0f);

    modelMat = glm::translate(modelMat, obj.position);
    modelMat = glm::rotate(modelMat, glm::radians(obj.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    modelMat = glm::rotate(modelMat, glm::radians(obj.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    modelMat = glm::rotate(modelMat, glm::radians(obj.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));

    modelMat = glm::scale(modelMat, obj.scale);


    return modelMat;
}


void draw_scene(Scene& scene, Shader& shader)
{
    // glass (see-through meshes) blends over what is behind it; opaque meshes have alpha 1
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    int activeObj = -1;
    if (inter.active >= 0)
        activeObj = scene.interactables[inter.active].objectIndex;

    for (int i = 0; i < (int)scene.objects.size(); i++)
    {
        SceneObject& obj = scene.objects[i];
        if (obj.model == nullptr || !obj.visible)
            continue;

        // tint: the object's color, darkened by the interaction fades, brighter if it can be interacted with
        glm::vec3 tint = obj.color * (1.0f - inter.screenFade);
        if (i != activeObj)
            tint *= 1.0f - inter.worldFade;
        // the object you can press E on glows at its edges, pulsing slowly
        float highlightAmount = 0.0f;
        if (i == highlighted)
            highlightAmount = HIGHLIGHT_PULSE_MIN + HIGHLIGHT_PULSE_AMOUNT * sin((float)glfwGetTime() * HIGHLIGHT_PULSE_SPEED);
        shader.setFloat("highlight", highlightAmount);

        shader.setVec3("tint", tint);

        float power = roomPower;   // glows die in the blackout
        if (obj.ownPower)
            power = 1.0f;
        shader.setFloat("emissiveLevel", obj.glow * flicker * power);

        shader.setMat4("model", makeModelMat(obj));
        obj.model->Draw(shader);
    }
}

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, GL_VERSION_MAJOR);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, GL_VERSION_MINOR);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE, nullptr, nullptr);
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
    glfwSwapInterval(VSYNC_INTERVAL);

    Shader ourShader("shaders/lighting.vert", "shaders/lighting.frag");
    Shader shadowShader("shaders/shadow.vert", "shaders/shadow.frag");
    initShadowMap();

    initMessages();
    initButtons();
    initGround();

    buildLobby(scenes[0]);
    buildSurgery(scenes[1]);

    buildCollisionGrid(grids[0], scenes[0]);
    buildCollisionGrid(grids[1], scenes[1]);
    initHorror(scenes);

    player.model = new Model(PLAYER_MODEL);
    player.position = scenes[curScene].gameStart;     // the game begins walking in through the lobby's entrance
    player.yaw = scenes[curScene].gameStartYaw;

    computeRoomBox(rooms[0], scenes[0]);
    computeRoomBox(rooms[1], scenes[1]);


    lastFrame = (float)glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        float currentTime = (float)glfwGetTime();
        deltaTime = currentTime - lastFrame;
        lastFrame = currentTime;
        cameraGrid = &grids[curScene];   // the third-person camera avoids this scene's furniture (player.h)

        processInput(window);

        updateInteraction(scenes[curScene], deltaTime);
        updateAutomatic(scenes[curScene], player, deltaTime);
        updateBlackout(scenes[curScene], deltaTime);
        updateSigns(scenes[curScene], (float)glfwGetTime());
        updateHint(scenes[curScene], curScene, deltaTime);
        updateSoundLoops(curScene, horrorOn, gameOverTime >= 0.0f);
        if (gameOverTime >= 0.0f && !horrorOn)
        {
            toggleHorror(scenes);   // GAME OVER: the horror effects come on at once, no fade-in
            horrorAmount = 1.0f;
        }
        if (collisionChanged)   // something was moved for good (e.g. the tray across the door)
        {
            buildCollisionGrid(grids[curScene], scenes[curScene]);
            collisionChanged = false;
        }
        if (inter.switchTo >= 0)
            switchScene(inter.switchTo);

        updateHorror(deltaTime, scenes, curScene);   // before the shadow pass, so the swaying lamp's shadows match

        highlighted = -1;
        if (inter.active < 0)
        {
            int i = findInteractable(scenes[curScene], player);
            if (i >= 0)
                highlighted = scenes[curScene].interactables[i].objectIndex;
        }

        Scene& sc = scenes[curScene];
        glfwGetFramebufferSize(window, &fbW, &fb_h);

        // pass 1: draw the scene from the spotlight into the shadow map (see shadows.h)
        glm::mat4 lightSpace = spotLightSpace(sc);
        beginShadowPass(shadowShader, lightSpace);
        draw_scene(sc, shadowShader);
        if (player.thirdPerson && inter.active < 0)   // the body only casts a shadow when it is drawn
            drawPlayer(player, shadowShader);
        endShadowPass(fbW, fb_h);

        // pass 2: the normal drawing
        glClearColor(fogColor.r, fogColor.g, fogColor.b, 1.0f);   // background matches the darkness
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ourShader.use();


        float aspect = 1.0f;
        if (fb_h > 0)
            aspect = (float)fbW / (float)fb_h;

        glm::mat4 Projection = glm::perspective(glm::radians(FOV_deg), aspect, NEAR_PLANE, FAR_PLANE);
        updateThirdPersonCam(player, sc, deltaTime);   // glide the shoulder camera (player.h)
        glm::mat4 view = PlayerView(player, sc);

        if (viewMode != VIEW_PERSP && inter.active < 0)
            viewButtonCamera(rooms[curScene], aspect, view, Projection);
        if (inter.active >= 0)
            view = glm::lookAt(inter.eye, inter.target, glm::vec3(0.0f, 1.0f, 0.0f));
        view = horrorShake() * view;   // camera shake (does nothing when horror is off)


        ourShader.setMat4("projection", Projection);
        ourShader.setMat4("view", view);

        // the camera's position is the last column of the inverse view matrix, and it looks along
        // minus the third column (works in first person, third person and during interactions)
        glm::mat4 invView = glm::inverse(view);
        glm::vec3 camPos = glm::vec3(invView[3]);
        glm::vec3 camFront = -glm::vec3(invView[2]);
        overviewView = (viewMode != VIEW_PERSP && inter.active < 0);   // Top/Front/Side: no darkness
        setLights(ourShader, sc, curScene, camPos, eye_pos(player));
        if (overviewView)
            setFlashlight(ourShader, eye_pos(player), glm::normalize(LookDir(player) - glm::vec3(0.0f, VIEW_FLASH_DOWN, 0.0f)));
        else
            setFlashlight(ourShader, camPos, camFront);                 // F: torch from the camera
        setScreenEffects(ourShader, fbW, fb_h, (float)glfwGetTime());   // vignette, grey colors, grain
        useShadowMap(ourShader, lightSpace);

        setRoomCut(ourShader, rooms[curScene], WALL_CUTS[curScene], false);
        if (overviewView)
        {
            drawGround(ourShader);
            setRoomCut(ourShader, rooms[curScene], WALL_CUTS[curScene], true);
        }

        draw_scene(scenes[curScene], ourShader);
        setRoomCut(ourShader, rooms[curScene], WALL_CUTS[curScene], false);

        if ((player.thirdPerson || viewMode != VIEW_PERSP) && inter.active < 0)
        {
            ourShader.setVec3("tint", glm::vec3(1.0f - inter.screenFade));
            if (overviewView)
                ourShader.setVec3("tint", glm::vec3(VIEW_PLAYER_TINT * (1.0f - inter.screenFade)));
            ourShader.setFloat("highlight", 0.0f);
            ourShader.setFloat("flashlightOnThis", 0.0f);   // the torch comes from behind him: don't light his back
            drawPlayer(player, ourShader);
            ourShader.setFloat("flashlightOnThis", 1.0f);
        }

        drawButtons(fbW, fb_h);
        drawPrompt(highlighted >= 0 && inter.active < 0, deltaTime, fbW, fb_h);   // "PRESS E TO INTERACT"
        drawMessage(deltaTime, fbW, fb_h);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
