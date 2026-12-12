#pragma once

#include "scene.h"
#include "config.h"

void buildLobby(Scene& s)
{
    Model* room    = new Model("models/lobby/lobby_room/lobby_room.obj");
    Model* desk    = new Model("models/lobby/reception_desk/reception_desk.obj");
    Model* pcs     = new Model("models/lobby/computers/computers.obj");
    Model* office  = new Model("models/lobby/office_chairs/office_chairs.obj");
    Model* waiting = new Model("models/lobby/waiting_chairs/waiting_chairs.obj");
    Model* tv      = new Model("models/lobby/tv/tv.obj");
    Model* sign    = new Model("models/lobby/wet_floor_sign/wet_floor_sign.obj");
    Model* cabinet = new Model("models/lobby/file_cabinet/file_cabinet.obj");
    Model* drawer  = new Model("models/lobby/file_cabinet_drawer/file_cabinet_drawer.obj");
    Model* board   = new Model("models/lobby/bulletin_board/bulletin_board.obj");
    Model* plant   = new Model("models/lobby/dead_monstera/dead_monstera.obj");
    Model* wheel   = new Model("models/lobby/wheelchair/wheelchair.obj");
    Model* key     = new Model("models/lobby/old_key/old_key.obj");
    Model* vending = new Model("models/lobby/vending_machine/vending_machine.obj");
    Model* tvError  = new Model("models/lobby/tv_screens/tv_error.obj");
    Model* tvPrompt = new Model("models/lobby/tv_screens/tv_prompt.obj");
    Model* tvHorror = new Model("models/lobby/tv_screens/tv_horror.obj");
    Model* ceiling  = new Model("models/lobby/lobby_ceiling/lobby_ceiling.obj");
    Model* note     = new Model("models/lobby/note/note.obj");
    Model* note2    = new Model("models/lobby/note_drawer/note_drawer.obj");
    Model* door    = new Model("models/lobby/surgery_door/surgery_door.obj");
    Model* frame   = new Model("models/lobby/surgery_door_frame/surgery_door_frame.obj");
    Model* boards  = new Model("models/lobby/barricade/broken_planks.obj");

    // order matters, the interactables use these indexes
    s.objects.push_back({ room,    glm::vec3( 0.0f,  0.0f,  0.0f),  glm::vec3(0.0f),               glm::vec3(1.0f)   });
    s.objects.push_back({ desk,    glm::vec3(-0.14f, 0.02f, 1.03f), glm::vec3(0.0f),               glm::vec3(1.0f)   });
    s.objects.push_back({ pcs,     glm::vec3(-0.20f, 0.94f, 1.01f), glm::vec3(0.0f),               glm::vec3(1.0f)   });
    s.objects.push_back({ office,  glm::vec3( 0.03f, 0.02f, 1.81f), glm::vec3(0.0f),               glm::vec3(1.0f)   });
    s.objects.push_back({ waiting, glm::vec3( 0.01f, 0.01f,-3.26f), glm::vec3(0.0f),               glm::vec3(1.0f)   });
    s.objects.push_back({ tv,      glm::vec3(-0.02f, 1.09f, 0.55f), glm::vec3(0.0f),               glm::vec3(1.0f)   });
    s.objects.push_back({ sign,    glm::vec3(-1.27f, 0.01f,-0.68f), glm::vec3(0.0f),               glm::vec3(1.0f)   });

    s.objects.push_back({ cabinet, glm::vec3( 5.65f, 0.0f, -1.5f),  glm::vec3(0.0f, -90.0f, 0.0f), glm::vec3(1.0f)   });
    // same spot as the cabinet or it won't sit in its slot
    s.objects.push_back({ drawer,  glm::vec3( 5.65f, 0.0f, -1.5f),  glm::vec3(0.0f, -90.0f, 0.0f), glm::vec3(1.0f)   });
    s.objects.push_back({ board,   glm::vec3(-5.97f, 1.1f,  2.8f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(1.0f)   });
    s.objects.push_back({ plant,   glm::vec3(-5.3f,  0.0f, -3.75f), glm::vec3(0.0f),               glm::vec3(0.6f)   });
    s.objects.push_back({ wheel,   glm::vec3( 3.0f,  0.0f,  2.8f),  glm::vec3(0.0f, -30.0f, 0.0f), glm::vec3(0.075f) });   // the model is huge (14 m)
    s.objects.push_back({ key,     glm::vec3( 5.0f,  0.005f, -1.5f), glm::vec3(0.0f, 30.0f, 0.0f), glm::vec3(2.0f), glm::vec3(1.0f), false });

    s.objects.push_back({ door,    glm::vec3(-0.475f, 0.0f, 4.51f), glm::vec3(0.0f),               glm::vec3(1.0f)   });
    s.objects.push_back({ frame,   glm::vec3( 0.0f,  0.0f,  4.53f), glm::vec3(0.0f),               glm::vec3(1.0f)   });
    s.objects.back().flickerSign = true;
    s.objects.back().signLight = 11;   // in LOBBY_POINT_LIGHTS

    // glass after the solid stuff, for blending
    s.objects.push_back({ vending, glm::vec3(-5.45f, 0.0f, -2.7f),  glm::vec3(0.0f, -90.0f, 0.0f), glm::vec3(1.0f)   });

    s.objects.push_back({ tvError,  glm::vec3(-0.02f, 1.09f, 0.55f), glm::vec3(0.0f), glm::vec3(1.0f) });
    s.objects.push_back({ tvPrompt, glm::vec3(-0.02f, 1.09f, 0.55f), glm::vec3(0.0f), glm::vec3(1.0f), glm::vec3(1.0f), false });
    s.objects.push_back({ note,     glm::vec3(-0.8f, 0.957f, 0.32f), glm::vec3(0.0f, 190.0f, 0.0f), glm::vec3(1.4f) });
    s.objects.push_back({ note2,    glm::vec3(-4.7f, 0.003f, -2.65f), glm::vec3(0.0f, 100.0f, 0.0f), glm::vec3(1.5f), glm::vec3(1.0f), false });
    s.objects.push_back({ tvHorror, glm::vec3(-0.02f, 1.09f, 0.55f), glm::vec3(0.0f), glm::vec3(1.0f), glm::vec3(1.0f), false });
    s.objects.push_back({ ceiling,  glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f) });
    // board up the other doors so only the surgery door is left
    s.objects.push_back({ boards,   glm::vec3( 4.9f, 0.0f, -4.43f), glm::vec3(0.0f),               glm::vec3(1.0f) });
    s.objects.push_back({ boards,   glm::vec3(-4.9f, 0.0f, -4.43f), glm::vec3(0.0f),               glm::vec3(1.0f) });
    s.objects.push_back({ boards,   glm::vec3( 4.9f, 0.0f,  4.43f), glm::vec3(0.0f, 180.0f, 0.0f), glm::vec3(1.0f) });
    s.objects.push_back({ boards,   glm::vec3(-4.9f, 0.0f,  4.43f), glm::vec3(0.0f, 180.0f, 0.0f), glm::vec3(1.0f) });

    s.minX = LOBBY_MIN_X;  s.maxX = LOBBY_MAX_X;
    s.minZ = LOBBY_MIN_Z;  s.maxZ = LOBBY_MAX_Z;
    s.pointLightPositions = LOBBY_POINT_LIGHTS;
    s.pointLightLevels = LOBBY_POINT_LIGHT_LEVELS;
    s.spotLightPosition  = LOBBY_SPOT_POS;
    s.spotLightDirection = LOBBY_SPOT_DIR;
    s.playerStart = LOBBY_PLAYER_START;
    s.playerStartYaw = LOBBY_PLAYER_START_YAW;
    s.gameStart = LOBBY_GAME_START;
    s.gameStartYaw = LOBBY_GAME_START_YAW;

    // order matters here too (needs, storyNeeds...)
    Interactable noteI;
    noteI.objectIndex = 18;
    noteI.range = 1.5f;
    noteI.viewAngle = 35.0f;
    noteI.cameraPosition = glm::vec3(-0.8f, 1.38f, 0.08f);
    noteI.cameraTarget = glm::vec3(-0.8f, 0.96f, 0.32f);
    noteI.animation = ANIM_TRANSLATE;
    noteI.duration = 3.0f;
    noteI.amount = glm::vec3(0.0f, 0.04f, 0.0f);
    noteI.sound = "sounds/paper.wav";
    noteI.attractNeeds = 7;   // surgery door
    noteI.attract = true;
    noteI.attractPulse = true;
    noteI.attractPeriod = 2.0f;
    noteI.attractColor = glm::vec3(1.0f, 0.6f, 0.2f);
    noteI.attractStrength = 3.0f;
    noteI.attractLight = glm::vec3(-0.8f, 1.1f, 0.28f);
    s.interactables.push_back(noteI);

    Interactable vendI;
    vendI.objectIndex = 15;
    vendI.range = 1.8f;
    vendI.viewAngle = 35.0f;
    vendI.cameraPosition = glm::vec3(-3.4f, 1.5f, -2.3f);
    vendI.cameraTarget = glm::vec3(-5.3f, 1.0f, -2.7f);
    vendI.animation = ANIM_TRANSLATE;
    vendI.duration = 2.5f;
    vendI.amount = glm::vec3(0.0f, 0.0f, 0.05f);
    vendI.repeats = 5;
    vendI.revealObject = 19;   // torn note
    vendI.revealDropFrom = glm::vec3(-4.95f, 0.35f, -2.75f);
    vendI.revealLook = glm::vec3(-4.7f, 0.05f, -2.65f);
    vendI.sound = "sounds/vending.wav";
    vendI.storyNeeds = 0;   // desk note
    s.interactables.push_back(vendI);

    Interactable note2I;
    note2I.objectIndex = 19;
    note2I.range = 1.5f;
    note2I.viewAngle = 40.0f;
    note2I.cameraPosition = glm::vec3(-4.52f, 0.32f, -2.65f);
    note2I.cameraTarget = glm::vec3(-4.7f, 0.02f, -2.65f);
    note2I.animation = ANIM_TRANSLATE;
    note2I.duration = 3.0f;
    note2I.amount = glm::vec3(0.0f, 0.03f, 0.0f);
    note2I.sound = "sounds/paper.wav";
    note2I.attract = true;
    note2I.attractPulse = true;
    note2I.attractPeriod = 2.0f;
    note2I.attractColor = glm::vec3(1.0f, 0.6f, 0.2f);
    note2I.attractStrength = 1.2f;
    note2I.attractLight = glm::vec3(-4.6f, 0.25f, -2.65f);
    s.interactables.push_back(note2I);

    Interactable keyI;
    keyI.objectIndex = 12;
    keyI.range = 1.5f;
    keyI.viewAngle = 35.0f;
    keyI.cameraPosition = glm::vec3(4.55f, 0.55f, -1.5f);
    keyI.cameraTarget = glm::vec3(5.0f, 0.05f, -1.5f);
    keyI.isPickup = true;
    keyI.duration = 2.0f;
    keyI.givesKey = 0;
    keyI.sound = "sounds/key_pickup.wav";
    keyI.attract = true;
    keyI.attractPulse = true;
    keyI.attractPeriod = 2.0f;
    keyI.attractColor = glm::vec3(1.0f, 0.6f, 0.2f);
    keyI.attractStrength = 1.2f;
    keyI.attractLight = glm::vec3(4.9f, 0.25f, -1.5f);
    s.interactables.push_back(keyI);

    Interactable drawerI;
    drawerI.objectIndex = 8;
    drawerI.range = 1.8f;
    drawerI.viewAngle = 35.0f;
    drawerI.cameraPosition = glm::vec3(4.4f, 1.7f, -0.9f);
    drawerI.cameraTarget = glm::vec3(5.4f, 1.2f, -1.5f);
    drawerI.animation = ANIM_TRANSLATE;
    drawerI.duration = 3.0f;
    drawerI.amount = glm::vec3(-0.3f, 0.0f, 0.0f);
    drawerI.revealObject = 12;   // key
    drawerI.revealDropFrom = glm::vec3(5.2f, 1.05f, -1.5f);
    drawerI.revealLook = glm::vec3(5.0f, 0.05f, -1.5f);
    drawerI.sound = "sounds/drawer.wav";
    drawerI.revealSound = "sounds/key_drop.wav";
    drawerI.storyNeeds = 2;   // torn note
    s.interactables.push_back(drawerI);

    Interactable tvI;
    tvI.objectIndex = 5;
    tvI.range = 2.5f;
    tvI.viewAngle = 30.0f;
    tvI.cameraPosition = glm::vec3(4.0f, 1.6f, 0.55f);
    tvI.cameraTarget = glm::vec3(5.9f, 1.55f, 0.55f);
    tvI.animation = ANIM_COLOR;
    tvI.duration = 4.0f;
    tvI.amount = glm::vec3(1.0f);
    tvI.repeats = 2;
    tvI.flashObject = 17;   // "Go to the surgery room!"
    tvI.flashColor = glm::vec3(0.2f, 0.8f, 1.0f);
    tvI.flashSound = "sounds/tv_static.wav";
    tvI.attract = true;
    tvI.attractObject = 17;
    tvI.attractColor = tvI.flashColor;
    tvI.attractSound = "sounds/tv_blip.wav";
    tvI.attractUntil = 7;   // no point once they've tried the door
    s.interactables.push_back(tvI);

    Interactable signI;
    signI.objectIndex = 6;
    signI.range = 1.8f;
    signI.viewAngle = 40.0f;
    signI.cameraPosition = glm::vec3(-1.27f, 1.4f, -2.0f);
    signI.cameraTarget = glm::vec3(-1.27f, 0.3f, -0.68f);
    signI.duration = 2.0f;
    signI.knockRange = 1.1f;
    signI.knockLift = 0.25f;
    signI.sound = "sounds/sign_up.wav";
    s.interactables.push_back(signI);

    Interactable doorI;
    doorI.objectIndex = 13;
    doorI.range = 1.6f;
    doorI.viewAngle = 35.0f;
    // any farther back and the office chairs are in the way
    doorI.cameraPosition = glm::vec3(0.0f, 1.3f, 3.0f);
    doorI.cameraTarget = glm::vec3(0.0f, 1.3f, 4.46f);
    doorI.isDoor = true;
    doorI.openAngle = -100.0f;   // negative = away from the player
    doorI.locked = true;
    doorI.keyNeeded = 0;
    doorI.targetScene = 1;
    doorI.sound = "sounds/door_open.wav";
    s.interactables.push_back(doorI);

    Interactable plantI;
    plantI.objectIndex = 10;
    plantI.range = 2.0f;
    plantI.viewAngle = 35.0f;
    plantI.cameraPosition = glm::vec3(-3.8f, 1.4f, -3.9f);
    plantI.cameraTarget = glm::vec3(-5.3f, 0.6f, -3.75f);
    plantI.animation = ANIM_SCALE;
    plantI.duration = 3.0f;
    plantI.amount = glm::vec3(1.2f);
    plantI.repeats = 2;
    plantI.sound = "sounds/move_plant.wav";
    s.interactables.push_back(plantI);
}
