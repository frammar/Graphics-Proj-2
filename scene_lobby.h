#pragma once

#include "scene.h"

// Scene 1: hospital reception (lobby).
// The room is x -6..6, z -4.6..4.6, walls 2.5 high.
// The curved reception desk stands in the middle with its office chairs behind it (+Z side);
// the waiting chairs face it from the -Z side. A TV hangs on each side wall.
// +X wall: the file cabinet and the dead plant. -X wall: the bulletin board and the vending machine.
// The surgery room key lies on the front counter of the desk; the locked surgery room door
// (with a "SURGERY" sign) is in the middle of the +Z wall, behind the desk.
void buildLobby(Scene& s)
{
    // load each model once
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
    Model* door    = new Model("models/lobby/surgery_door/surgery_door.obj");
    Model* frame   = new Model("models/lobby/surgery_door_frame/surgery_door_frame.obj");

    // place them: model, position, rotation (degrees), scale
    // the first seven keep the original layout of the reception pack, so they line up with the room
    s.objects.push_back({ room,    glm::vec3( 0.0f,  0.0f,  0.0f),  glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 0
    s.objects.push_back({ desk,    glm::vec3(-0.14f, 0.02f, 1.03f), glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 1
    s.objects.push_back({ pcs,     glm::vec3(-0.20f, 0.94f, 1.01f), glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 2
    s.objects.push_back({ office,  glm::vec3( 0.03f, 0.02f, 1.81f), glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 3
    s.objects.push_back({ waiting, glm::vec3( 0.01f, 0.01f,-3.26f), glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 4
    s.objects.push_back({ tv,      glm::vec3(-0.02f, 1.09f, 0.55f), glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 5 (one TV on each side wall)
    s.objects.push_back({ sign,    glm::vec3(-1.27f, 0.01f,-0.68f), glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 6

    // file cabinet against the +X wall; the drawer has the same origin, so it must have the
    // same position and rotation as the cabinet to sit in its slot. Turned -90 so it faces the room (-X).
    s.objects.push_back({ cabinet, glm::vec3( 5.65f, 0.0f, -1.5f),  glm::vec3(0.0f, -90.0f, 0.0f), glm::vec3(1.0f)   }); // 7
    s.objects.push_back({ drawer,  glm::vec3( 5.65f, 0.0f, -1.5f),  glm::vec3(0.0f, -90.0f, 0.0f), glm::vec3(1.0f)   }); // 8
    // bulletin board on the -X wall, behind the desk side (clear of the TV on that wall)
    s.objects.push_back({ board,   glm::vec3(-5.97f, 1.1f,  2.8f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(1.0f)   }); // 9
    s.objects.push_back({ plant,   glm::vec3( 5.0f,  0.0f, -3.6f),  glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 10
    // the wheelchair model is huge (14 m), so it is scaled down to about 1 m
    s.objects.push_back({ wheel,   glm::vec3( 3.0f,  0.0f,  2.8f),  glm::vec3(0.0f, -30.0f, 0.0f), glm::vec3(0.075f) }); // 11
    // the key on the front counter of the desk (counter top is at y 0.95), left of the monitor
    s.objects.push_back({ key,     glm::vec3(-0.8f,  0.955f, 0.35f), glm::vec3(0.0f,  30.0f, 0.0f), glm::vec3(2.0f)   }); // 12

    // the locked door to the surgery room, on the plain +Z wall behind the desk (staff area).
    // The door's origin is on its hinge (it extends along +x), so turning it around y swings it open.
    // The frame holds the "SURGERY" sign above the door.
    s.objects.push_back({ door,    glm::vec3(-0.475f, 0.0f, 4.51f), glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 13
    s.objects.push_back({ frame,   glm::vec3( 0.0f,  0.0f,  4.53f), glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 14

    // glass objects go last so they can be blended over everything behind them
    s.objects.push_back({ vending, glm::vec3(-5.4f,  0.0f, -3.6f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(1.0f)   }); // 15

    // the player can't walk past these (the walls minus about the player's width)
    s.minX = -5.7f;  s.maxX = 5.7f;
    s.minZ = -4.3f;  s.maxZ = 4.3f;

    // lights: four ceiling lamps spread over the room, and a spotlight shining down on the desk
    // (rough positions; M2 tunes the colors and brightness in lights.h)
    s.pointLightPositions = {
        glm::vec3(-3.0f, 2.3f, -2.3f), glm::vec3(-3.0f, 2.3f, 2.3f),
        glm::vec3( 3.0f, 2.3f, -2.3f), glm::vec3( 3.0f, 2.3f, 2.3f)
    };
    s.spotLightPosition  = glm::vec3(-0.14f, 2.4f, 0.6f);
    s.spotLightDirection = glm::vec3(0.0f, -1.0f, 0.0f);

    s.playerStart = glm::vec3(0.0f, 0.0f, 3.75f);   // just inside the surgery room door, behind the desk

    // ---- interactive objects: press E when close and looking at them ----
    // Each one: which object, range, view angle, camera spot, what the camera looks at,
    // animation, how long it plays, and how much it changes.
    // cameraTarget is the middle of the object: range and view angle are measured to it.

    // key (pickup): rises, spins once and disappears; the player now has key 0 (the surgery room key).
    // Not one of the 4 required interactions, because it does not reset.
    Interactable keyI;
    keyI.objectIndex = 12;
    keyI.range = 1.5f;
    keyI.viewAngle = 35.0f;
    keyI.cameraPosition = glm::vec3(-0.8f, 1.455f, -0.1f);  // a bit above and in front of the key
    keyI.cameraTarget = glm::vec3(-0.8f, 1.005f, 0.35f);    // the key itself
    keyI.isPickup = true;
    keyI.duration = 2.0f;
    keyI.givesKey = 0;
    keyI.sound = "sounds/key_pickup.wav";
    s.interactables.push_back(keyI);

    // file cabinet drawer (translation): slides out toward the player and back in.
    // The cabinet faces -X, so "out" is -X.
    Interactable drawerI;
    drawerI.objectIndex = 8;
    drawerI.range = 1.8f;
    drawerI.viewAngle = 35.0f;
    drawerI.cameraPosition = glm::vec3(4.4f, 1.7f, -0.9f);
    drawerI.cameraTarget = glm::vec3(5.4f, 1.2f, -1.5f);
    drawerI.animation = ANIM_TRANSLATE;
    drawerI.duration = 3.0f;
    drawerI.amount = glm::vec3(-0.3f, 0.0f, 0.0f);
    drawerI.sound = "sounds/drawer.wav";
    s.interactables.push_back(drawerI);

    // TV on the +X wall (color): the screens flicker to a cold blue three times
    // (the TV model holds both TVs, so the one on the other wall flickers too)
    Interactable tvI;
    tvI.objectIndex = 5;
    tvI.range = 2.5f;
    tvI.viewAngle = 30.0f;
    tvI.cameraPosition = glm::vec3(4.0f, 1.6f, 0.55f);
    tvI.cameraTarget = glm::vec3(5.9f, 1.55f, 0.55f);
    tvI.animation = ANIM_COLOR;
    tvI.duration = 3.0f;
    tvI.amount = glm::vec3(0.3f, 0.5f, 2.0f);
    tvI.repeats = 3;
    tvI.sound = "sounds/tv_static.wav";
    s.interactables.push_back(tvI);

    // wet floor sign (rotation): spins one full turn on its own, so it ends where it started
    Interactable signI;
    signI.objectIndex = 6;
    signI.range = 1.8f;
    signI.viewAngle = 35.0f;
    signI.cameraPosition = glm::vec3(-1.27f, 1.3f, -1.9f);
    signI.cameraTarget = glm::vec3(-1.27f, 0.5f, -0.68f);
    signI.animation = ANIM_ROTATE;
    signI.duration = 3.0f;
    signI.amount = glm::vec3(0.0f, 360.0f, 0.0f);
    signI.sound = "sounds/sign_spin.wav";
    s.interactables.push_back(signI);

    // dead plant (scaling): it swells twice as if it were breathing
    Interactable plantI;
    plantI.objectIndex = 10;
    plantI.range = 2.2f;
    plantI.viewAngle = 35.0f;
    plantI.cameraPosition = glm::vec3(3.4f, 1.6f, -2.2f);
    plantI.cameraTarget = glm::vec3(5.0f, 0.8f, -3.6f);
    plantI.animation = ANIM_SCALE;
    plantI.duration = 3.0f;
    plantI.amount = glm::vec3(1.2f);
    plantI.repeats = 2;
    plantI.sound = "sounds/plant.wav";
    s.interactables.push_back(plantI);

    // surgery room door (rotation): locked until the player has the key from the desk.
    // Without the key it only rattles ("It's locked. I need a key."); with it, it unlocks for good,
    // creaks open and the camera goes through into the surgery room.
    // The camera stands behind the office chairs (they would block a camera farther back).
    Interactable doorI;
    doorI.objectIndex = 13;
    doorI.range = 1.6f;
    doorI.viewAngle = 35.0f;
    doorI.cameraPosition = glm::vec3(0.0f, 1.3f, 3.0f);
    doorI.cameraTarget = glm::vec3(0.0f, 1.3f, 4.46f);   // the middle of the door
    doorI.isDoor = true;
    doorI.openAngle = -100.0f;          // negative = swings away from the player, through the doorway cut in the wall
    doorI.locked = true;
    doorI.keyNeeded = 0;                // key 0 = the surgery room key on the desk
    doorI.targetScene = 1;              // goes to the surgery room
    doorI.sound = "sounds/door_open.wav";
    s.interactables.push_back(doorI);
}
