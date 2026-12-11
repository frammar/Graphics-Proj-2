#pragma once

#include "scene.h"
#include "config.h"

// Scene 1: hospital reception (lobby).
// The room is x -6..6, z -4.6..4.6, walls 2.5 high.
// The curved reception desk stands in the middle with its office chairs behind it (+Z side);
// the waiting chairs face it from the -Z side. A TV hangs on each side wall.
// +X wall: the file cabinet and the dead plant. -X wall: the bulletin board and the vending machine.
// The player walks in through the front entrance (the -Z wall, +X corner). The TVs show a crashed
// "Critical error" screen; on E they say "Go to the surgery room!". The trail to its key:
//   bloody note on the desk ("vending machine...") -> shaking the vending machine drops a torn note
//   ("first cabinet drawer") -> opening the file cabinet's drawer drops the key -> the key unlocks the
//   "SURGERY" door in the middle of the +Z wall, behind the desk.
// The wet floor sign falls over when the player walks past it.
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
    // pictures fitted over both TV screens: the idle error, and the prompt shown when the player presses E
    Model* tvError  = new Model("models/lobby/tv_screens/tv_error.obj");
    Model* tvPrompt = new Model("models/lobby/tv_screens/tv_prompt.obj");
    Model* tvHorror = new Model("models/lobby/tv_screens/tv_horror.obj");
    Model* ceiling  = new Model("models/lobby/lobby_ceiling/lobby_ceiling.obj");
    Model* note     = new Model("models/lobby/note/note.obj");
    Model* note2    = new Model("models/lobby/note_drawer/note_drawer.obj");
    Model* door    = new Model("models/lobby/surgery_door/surgery_door.obj");
    Model* frame   = new Model("models/lobby/surgery_door_frame/surgery_door_frame.obj");
    Model* boards  = new Model("models/lobby/barricade/broken_planks.obj");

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
    // the dead plant, smaller, in the corner beside the vending machine on the -X wall
    s.objects.push_back({ plant,   glm::vec3(-5.3f,  0.0f, -3.75f), glm::vec3(0.0f),               glm::vec3(0.6f)   }); // 10
    // the wheelchair model is huge (14 m), so it is scaled down to about 1 m
    s.objects.push_back({ wheel,   glm::vec3( 3.0f,  0.0f,  2.8f),  glm::vec3(0.0f, -30.0f, 0.0f), glm::vec3(0.075f) }); // 11
    // the key lies on the floor in front of the file cabinet, hidden until its drawer drops it
    s.objects.push_back({ key,     glm::vec3( 5.0f,  0.005f, -1.5f), glm::vec3(0.0f, 30.0f, 0.0f), glm::vec3(2.0f), glm::vec3(1.0f), false }); // 12

    // the locked door to the surgery room, on the plain +Z wall behind the desk (staff area).
    // The door's origin is on its hinge (it extends along +x), so turning it around y swings it open.
    // The frame holds the "SURGERY" sign above the door.
    s.objects.push_back({ door,    glm::vec3(-0.475f, 0.0f, 4.51f), glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 13
    s.objects.push_back({ frame,   glm::vec3( 0.0f,  0.0f,  4.53f), glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 14
    s.objects.back().flickerSign = true;   // its SURGERY sign is lit (and sputters now and then), so the door shows in the dark
    s.objects.back().signLight = 11;       // the light in front of it (LOBBY_POINT_LIGHTS)

    // glass objects go last so they can be blended over everything behind them
    // against the -X wall near the entrance (clear of the magazine rack), its front (the model's -z) facing the room
    s.objects.push_back({ vending, glm::vec3(-5.45f, 0.0f, -2.7f),  glm::vec3(0.0f, -90.0f, 0.0f), glm::vec3(1.0f)   }); // 15

    s.objects.push_back({ tvError,  glm::vec3(-0.02f, 1.09f, 0.55f), glm::vec3(0.0f), glm::vec3(1.0f) });                      // 16 (same spot as the TV)
    s.objects.push_back({ tvPrompt, glm::vec3(-0.02f, 1.09f, 0.55f), glm::vec3(0.0f), glm::vec3(1.0f), glm::vec3(1.0f), false }); // 17 (shown while E plays)
    // the note on the front counter of the desk (counter top is at y 0.95), turned so it reads from the front
    s.objects.push_back({ note,     glm::vec3(-0.8f, 0.957f, 0.32f), glm::vec3(0.0f, 190.0f, 0.0f), glm::vec3(1.4f) });         // 18
    // the torn note on the floor in front of the vending machine, hidden until the machine drops it;
    // turned so it reads from the room side
    s.objects.push_back({ note2,    glm::vec3(-4.7f, 0.003f, -2.65f), glm::vec3(0.0f, 100.0f, 0.0f), glm::vec3(1.5f), glm::vec3(1.0f), false }); // 19
    // horror mode (H): the TVs keep cutting to this red "PATIENT 7 IS AWAKE" screen (horror.h)
    s.objects.push_back({ tvHorror, glm::vec3(-0.02f, 1.09f, 0.55f), glm::vec3(0.0f), glm::vec3(1.0f), glm::vec3(1.0f), false }); // 20
    // drop ceiling under the room's ceiling: tile sections (two broken, their tiles fallen to the floor)
    // and dead light panels, all one model laid out in room coordinates
    s.objects.push_back({ ceiling,  glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f) }); // 21
    // the other doors (the double doors in the corners of the +Z and -Z walls) are boarded up, so the
    // surgery door is the only way on. One model ("Broken Wooden Planks", see its license.txt), placed four times; its planks face +z.
    s.objects.push_back({ boards,   glm::vec3( 4.9f, 0.0f, -4.43f), glm::vec3(0.0f),               glm::vec3(1.0f) }); // 22
    s.objects.push_back({ boards,   glm::vec3(-4.9f, 0.0f, -4.43f), glm::vec3(0.0f),               glm::vec3(1.0f) }); // 23
    s.objects.push_back({ boards,   glm::vec3( 4.9f, 0.0f,  4.43f), glm::vec3(0.0f, 180.0f, 0.0f), glm::vec3(1.0f) }); // 24
    s.objects.push_back({ boards,   glm::vec3(-4.9f, 0.0f,  4.43f), glm::vec3(0.0f, 180.0f, 0.0f), glm::vec3(1.0f) }); // 25

    // walking bounds, lights and start points: config.h, section 7
    s.minX = LOBBY_MIN_X;  s.maxX = LOBBY_MAX_X;
    s.minZ = LOBBY_MIN_Z;  s.maxZ = LOBBY_MAX_Z;
    s.pointLightPositions = LOBBY_POINT_LIGHTS;
    s.pointLightLevels = LOBBY_POINT_LIGHT_LEVELS;      // the glowing screens (power is out)
    s.spotLightPosition  = LOBBY_SPOT_POS;
    s.spotLightDirection = LOBBY_SPOT_DIR;
    s.playerStart = LOBBY_PLAYER_START;              // back from the surgery room
    s.playerStartYaw = LOBBY_PLAYER_START_YAW;
    s.gameStart = LOBBY_GAME_START;                  // the game begins at the front entrance
    s.gameStartYaw = LOBBY_GAME_START_YAW;

    // ---- interactive objects: press E when close and looking at them ----
    // The story's order (each step only reacts to E once the one before it was used, see `needs`):
    //   TV (glitches on its own until used, to draw the player to it first) -> surgery door (locked;
    //   it rattles any time) -> desk note -> vending machine
    //   -> torn note -> file cabinet drawer -> key -> surgery door opens.
    // Interactable indices: 0 note, 1 vending machine, 2 torn note, 3 key, 4 drawer, 5 TV, 6 sign, 7 door,
    // 8 plant.
    // Always available (each resets): note, vending machine, drawer, TV, door (rattles while locked), plant.
    // Their story parts wait for the step before: the note only glows after the door was tried
    // (attractNeeds), the vending machine and the drawer only drop their item in the story's order (storyNeeds).
    // Each one: which object, range, view angle, camera spot, what the camera looks at,
    // animation, how long it plays, and how much it changes.
    // cameraTarget is the middle of the object: range and view angle are measured to it.

    // note (translation): the camera leans in to read it and the paper lifts a little: "vending machine..."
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
    noteI.attractNeeds = 7;             // it calls the player after they tried the locked surgery door (reading it before counts too)
    noteI.attract = true;               // then a soft warm glow swells over it, so it isn't missed on the counter
    noteI.attractPulse = true;
    noteI.attractPeriod = 2.0f;
    noteI.attractColor = glm::vec3(1.0f, 0.6f, 0.2f);   // amber, unlike the blue screens and the white desk lamp
    noteI.attractStrength = 3.0f;
    noteI.attractLight = glm::vec3(-0.8f, 1.1f, 0.28f); // just above the paper: a small, tight pool on it
    s.interactables.push_back(noteI);

    // vending machine (translation): the player rocks it side to side; the first time, a torn note falls out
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
    vendI.revealObject = 19;            // the torn note, on the floor in front of it
    vendI.revealDropFrom = glm::vec3(-4.95f, 0.35f, -2.75f);   // drops out of the slot at the bottom...
    vendI.revealLook = glm::vec3(-4.7f, 0.05f, -2.65f);        // ...and the camera looks down at it
    vendI.sound = "sounds/vending.wav";
    vendI.storyNeeds = 0;               // the torn note only falls out after reading the desk note
    s.interactables.push_back(vendI);

    // torn note (translation): "first cabinet drawer"; the camera bends down to read it, the scrap lifts a little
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
    note2I.attract = true;              // a faint amber glow on the floor, so it isn't missed
    note2I.attractPulse = true;
    note2I.attractPeriod = 2.0f;
    note2I.attractColor = glm::vec3(1.0f, 0.6f, 0.2f);
    note2I.attractStrength = 1.2f;
    note2I.attractLight = glm::vec3(-4.6f, 0.25f, -2.65f);
    s.interactables.push_back(note2I);

    // key (pickup): rises, spins once and disappears; the player now has key 0 (the surgery room key).
    // Not one of the 4 required interactions, because it does not reset.
    Interactable keyI;
    keyI.objectIndex = 12;
    keyI.range = 1.5f;
    keyI.viewAngle = 35.0f;
    keyI.cameraPosition = glm::vec3(4.55f, 0.55f, -1.5f);   // a bit above and in front of the key
    keyI.cameraTarget = glm::vec3(5.0f, 0.05f, -1.5f);      // the key itself
    keyI.isPickup = true;
    keyI.duration = 2.0f;
    keyI.givesKey = 0;
    keyI.sound = "sounds/key_pickup.wav";
    keyI.attract = true;                // a faint amber glow on the floor, so it isn't missed
    keyI.attractPulse = true;
    keyI.attractPeriod = 2.0f;
    keyI.attractColor = glm::vec3(1.0f, 0.6f, 0.2f);
    keyI.attractStrength = 1.2f;
    keyI.attractLight = glm::vec3(4.9f, 0.25f, -1.5f);
    s.interactables.push_back(keyI);

    // file cabinet drawer (translation): slides out toward the player and back in; the first time, the key drops out.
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
    drawerI.revealObject = 12;          // the first time, the key drops out onto the floor
    drawerI.revealDropFrom = glm::vec3(5.2f, 1.05f, -1.5f);   // out of the open drawer...
    drawerI.revealLook = glm::vec3(5.0f, 0.05f, -1.5f);       // ...and the camera looks down at it
    drawerI.sound = "sounds/drawer.wav";
    drawerI.revealSound = "sounds/key_drop.wav";
    drawerI.storyNeeds = 2;             // the key only drops out after reading the torn note
    s.interactables.push_back(drawerI);

    // TV on the +X wall (color): both TVs show a crashed "Critical error" screen; on E the picture
    // switches to a glowing "Go to the surgery room!" that flashes twice, lighting the wall cyan.
    // (the TV model holds both TVs, so the one on the other wall changes too)
    Interactable tvI;
    tvI.objectIndex = 5;
    tvI.range = 2.5f;
    tvI.viewAngle = 30.0f;
    tvI.cameraPosition = glm::vec3(4.0f, 1.6f, 0.55f);
    tvI.cameraTarget = glm::vec3(5.9f, 1.55f, 0.55f);
    tvI.animation = ANIM_COLOR;
    tvI.duration = 4.0f;
    tvI.amount = glm::vec3(1.0f);       // the TV itself keeps its colour; the screen picture changes
    tvI.repeats = 2;
    tvI.flashObject = 17;               // "Go to the surgery room!"
    tvI.flashColor = glm::vec3(0.2f, 0.8f, 1.0f);
    tvI.flashSound = "sounds/tv_static.wav";   // each time the picture switches
    tvI.attract = true;                 // until it is used, the prompt glitches through by itself every 4 s
    tvI.attractObject = 17;             // the "Go to the surgery room!" picture
    tvI.attractColor = tvI.flashColor;
    tvI.attractSound = "sounds/tv_blip.wav";
    tvI.attractUntil = 7;               // trying the surgery door first: the TV has nothing left to point at
    s.interactables.push_back(tvI);

    // wet floor sign (rotation): it falls over on its own when the player walks past (no E needed);
    // E stands it back up, and it stays up until the player walks past again
    Interactable signI;
    signI.objectIndex = 6;
    signI.range = 1.8f;
    signI.viewAngle = 40.0f;
    signI.cameraPosition = glm::vec3(-1.27f, 1.4f, -2.0f);
    signI.cameraTarget = glm::vec3(-1.27f, 0.3f, -0.68f);
    signI.duration = 2.0f;
    signI.knockRange = 1.1f;
    signI.knockLift = 0.25f;            // the sign is about 0.5 m deep and wide
    signI.sound = "sounds/sign_up.wav";
    s.interactables.push_back(signI);


    // surgery room door (rotation): locked until the player has the key from the cabinet drawer.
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
    doorI.keyNeeded = 0;                // key 0 = the surgery room key from the cabinet drawer
    doorI.targetScene = 1;              // goes to the surgery room
    doorI.sound = "sounds/door_open.wav";
    s.interactables.push_back(doorI);

    // dead plant (scaling): it swells twice as if it were breathing, then settles back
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
