#pragma once

#include "scene.h"

// Scene 2: operating room.
// The room is x -4.65..4.65, z -5.57..5.57, walls 3.4 high, door in the +Z wall.
// Back-left corner: the operating group (machine, table, lamp) against the left wall,
//                   closed off by curtains with a small gap the player can slip through.
// Right side: oxygen tanks on the back wall, the sofa, then the recovery bed by the door facing the sofa.
// Left wall: a double glass cabinet and a low cabinet.
void buildSurgery(Scene& s)
{
    // load each model once
    Model* room     = new Model("models/surgery/surgery_room/surgery_room.obj");
    Model* table    = new Model("models/surgery/operating_table/operating_table.obj");
    Model* lamp     = new Model("models/surgery/surgical_lamp/surgical_lamp.obj");
    Model* machine  = new Model("models/surgery/surgical_machine/surgical_machine.obj");
    Model* monitor  = new Model("models/surgery/heart_monitor/heart_monitor.obj");
    Model* iv       = new Model("models/surgery/iv_drip/iv_drip.obj");
    Model* bed      = new Model("models/surgery/hospital_bed/hospital_bed.obj");
    Model* cabinet  = new Model("models/surgery/medical_cabinet/medical_cabinet.obj");
    Model* octopus  = new Model("models/surgery/specimen/specimen.obj");
    Model* jar      = new Model("models/surgery/specimen_jar/specimen_jar.obj");
    // props from the hospital room pack (curtains, tanks and glass cabinets were merged in Blender
    // into one model each, so every model here is loaded and placed exactly once)
    Model* oxygen   = new Model("models/surgery/oxygen_rack/oxygen_rack.obj");
    Model* shelf    = new Model("models/surgery/cabinet/cabinet.obj");
    Model* glassCab = new Model("models/surgery/double_glass_cabinet/double_glass_cabinet.obj");
    Model* sofa     = new Model("models/surgery/sofa/sofa.obj");
    Model* curtain  = new Model("models/surgery/curtain_enclosure/curtain_enclosure.obj");
    Model* tray     = new Model("models/surgery/food_table/food_table.obj");
    Model* bedMach  = new Model("models/surgery/bedside_machine/bedside_machine.obj");
    Model* wheel    = new Model("models/surgery/clean_wheelchair/clean_wheelchair.obj");
    // the door was cut out of the room model so it can swing; its origin is on the hinge
    Model* door     = new Model("models/surgery/door/door.obj");
    // all the blood in the room: one flat textured square per splat, baked into a single model
    // (built in world coordinates, so it is placed at the origin with scale 1)
    Model* blood    = new Model("models/surgery/room_blood/room_blood.obj");
    // the heart monitor's screen only, with a red flatline; hidden until the monitor interaction flashes it
    Model* flatline = new Model("models/surgery/monitor_flatline/monitor_flatline.obj");

    // place them: model, position, rotation (degrees), scale
    // the room is stretched taller (7.0 on y) so the surgical machine fits under the ceiling
    s.objects.push_back({ room,     glm::vec3( 0.0f,  0.0f,    0.0f),  glm::vec3(0.0f),               glm::vec3(5.7f, 7.0f, 5.7f) }); // 0

    // operating group: all three share the same 301 degree turn so they keep the original arrangement,
    // with the machine's back against the left wall
    s.objects.push_back({ table,    glm::vec3(-1.5f,  0.365f, -3.62f), glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.25f)  }); // 1
    s.objects.push_back({ lamp,     glm::vec3(-1.5f,  3.405f, -3.62f), glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.12f)  }); // 2
    s.objects.push_back({ machine,  glm::vec3(-2.05f, 2.435f, -3.5f),  glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.25f)  }); // 3
    s.objects.push_back({ monitor,  glm::vec3( 0.65f, 0.09f,  -5.1f),  glm::vec3(0.0f, 180.0f, 0.0f), glm::vec3(0.02f)  }); // 4 (right of the table, screen faces the door)

    // curtain enclosure around the operating corner: three panels along the front with a gap, two down the right side
    s.objects.push_back({ curtain,  glm::vec3(-1.6466f, 0.0f, -3.7566f), glm::vec3(0.0f),             glm::vec3(1.0f)   }); // 5

    // oxygen rack (eight tanks) on the back wall
    s.objects.push_back({ oxygen,   glm::vec3( 3.225f, 0.0f,  -5.3f),  glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 6
    s.objects.push_back({ wheel,    glm::vec3( 3.2f,  0.0f,   -3.9f),  glm::vec3(0.0f),               glm::vec3(0.8f)   }); // 7 (parked by the tanks)

    // sofa, seat facing the door
    s.objects.push_back({ sofa,     glm::vec3( 2.9f,  0.0f,   -0.9f),  glm::vec3(0.0f, 270.0f, 0.0f), glm::vec3(6.0f)   }); // 8

    // recovery corner: the bed's head is against the door wall so the patient looks at the sofa
    s.objects.push_back({ bed,      glm::vec3( 3.6f,  0.708f,  4.35f), glm::vec3(0.0f, 270.0f, 0.0f), glm::vec3(0.6f)   }); // 9
    s.objects.push_back({ iv,       glm::vec3( 2.5f,  0.0f,    4.1f),  glm::vec3(0.0f),               glm::vec3(0.09f)  }); // 10
    s.objects.push_back({ bedMach,  glm::vec3( 2.55f, 0.0f,    5.15f), glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   }); // 11
    s.objects.push_back({ tray,     glm::vec3( 2.35f, 0.0f,    3.2f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   }); // 12
    s.objects.push_back({ cabinet,  glm::vec3( 1.75f, 0.0f,    5.2f),  glm::vec3(0.0f),               glm::vec3(0.03f)  }); // 13
    s.objects.push_back({ octopus,  glm::vec3( 1.75f, 1.047f,  5.2f),  glm::vec3(0.0f),               glm::vec3(0.015f) }); // 14

    // left wall
    s.objects.push_back({ shelf,    glm::vec3(-4.4f,  0.0f,    3.2f),  glm::vec3(0.0f),               glm::vec3(6.0f)   }); // 15

    // the door in the +Z wall (hinge on the left side seen from inside)
    s.objects.push_back({ door,     glm::vec3(-0.4586f, 0.0f, 5.6347f), glm::vec3(0.0f),             glm::vec3(1.0f)   }); // 16

    // blood: the patient fell off the table, crawled out through the curtain gap toward the door,
    // and more around the couch, bed, jar, cabinets, floor and walls (the handprint is on the wheelchair model)
    s.objects.push_back({ blood,    glm::vec3(0.0f),                    glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 17

    // glass objects go last so they can be blended over everything behind them
    s.objects.push_back({ glassCab, glm::vec3(-4.35f, 0.0f,   -1.2f),  glm::vec3(0.0f),               glm::vec3(1.0f)   }); // 18
    s.objects.push_back({ jar,      glm::vec3( 1.75f, 1.047f,  5.2f),  glm::vec3(0.0f),               glm::vec3(0.015f) }); // 19 (jar is last)

    // red flatline over the monitor screen: same spot, turn and size as the monitor (object 4), starts hidden
    // (opaque and far from the glass, so drawing it after the jar is fine)
    s.objects.push_back({ flatline, glm::vec3( 0.65f, 0.09f,  -5.1f),  glm::vec3(0.0f, 180.0f, 0.0f), glm::vec3(0.02f), glm::vec3(1.0f), false }); // 20

    // the player can't walk past these
    s.minX = -4.3f;  s.maxX = 4.3f;
    s.minZ = -5.2f;  s.maxZ = 5.2f;

    // lights: the four wall lamps, and the surgical lamp shining down on the table
    s.pointLightPositions = {
        glm::vec3(-4.6f, 3.1f, -1.86f), glm::vec3(-4.6f, 3.1f, 1.86f),
        glm::vec3( 4.6f, 3.1f, -1.86f), glm::vec3( 4.6f, 3.1f, 1.86f)
    };
    s.spotLightPosition  = glm::vec3(-1.5f, 2.8f, -3.62f);
    s.spotLightDirection = glm::vec3(0.0f, -1.0f, 0.0f);

    s.playerStart = glm::vec3(0.0f, 0.0f, 4.5f);   // just inside the door, facing into the room (-z)
    s.gameStart = s.playerStart;

    // ---- interactive objects: press E when close and looking at them ----
    // Each one: which object, range, view angle, camera spot, what the camera looks at,
    // animation, how long it plays, and how much it changes.

    // door (rotation): creaks open and the camera goes through it into the lobby
    // (the locked door that needs the key is in the lobby)
    Interactable doorI;
    doorI.objectIndex = 16;
    doorI.range = 1.6f;
    doorI.viewAngle = 35.0f;
    doorI.cameraPosition = glm::vec3(0.0f, 1.3f, 2.2f);
    doorI.cameraTarget = glm::vec3(0.0f, 1.3f, 5.63f);
    doorI.isDoor = true;
    doorI.openAngle = -100.0f;          // negative = swings out of the room, away from the player
    doorI.targetScene = 0;
    doorI.sound = "sounds/door_open.wav";
    s.interactables.push_back(doorI);

    // surgical lamp (rotation): spins two full turns, so it ends where it started
    Interactable lampI;
    lampI.objectIndex = 2;
    lampI.range = 2.6f;
    lampI.viewAngle = 35.0f;
    lampI.cameraPosition = glm::vec3(-0.5f, 2.3f, -2.5f);
    lampI.cameraTarget = glm::vec3(-1.5f, 3.3f, -3.62f);
    lampI.animation = ANIM_ROTATE;
    lampI.duration = 4.0f;
    lampI.amount = glm::vec3(0.0f, 720.0f, 0.0f);
    lampI.sound = "sounds/lamp.wav";
    s.interactables.push_back(lampI);

    // heart monitor (color): the screen flatlines, flashing a red flat line three times
    // and lighting the corner red each time; the monitor itself keeps its colour
    Interactable monitorI;
    monitorI.objectIndex = 4;
    monitorI.range = 2.2f;
    monitorI.viewAngle = 35.0f;
    monitorI.cameraPosition = glm::vec3(0.65f, 1.45f, -3.75f);
    monitorI.cameraTarget = glm::vec3(0.65f, 1.3f, -5.1f);   // middle of the screen (1.1..1.5 high), close to eye height
    monitorI.animation = ANIM_COLOR;
    monitorI.duration = 3.0f;
    monitorI.amount = glm::vec3(1.0f);
    monitorI.repeats = 3;
    monitorI.flashObject = 20;          // the red flatline over the screen
    monitorI.sound = "sounds/monitor.wav";
    s.interactables.push_back(monitorI);

    // wheelchair (translation): rolls out from the tanks and back
    Interactable wheelI;
    wheelI.objectIndex = 7;
    wheelI.range = 2.0f;
    wheelI.viewAngle = 30.0f;
    wheelI.cameraPosition = glm::vec3(1.4f, 1.5f, -2.3f);
    wheelI.cameraTarget = glm::vec3(2.8f, 0.5f, -3.9f);
    wheelI.animation = ANIM_TRANSLATE;
    wheelI.duration = 3.0f;
    wheelI.amount = glm::vec3(-1.0f, 0.0f, 0.0f);
    wheelI.sound = "sounds/wheelchair.wav";
    s.interactables.push_back(wheelI);

    // specimen jar (scaling): the jar swells twice as if something inside is pushing out
    // (the jar is scaled, not the specimen: the dirty glass hides the specimen)
    Interactable specimenI;
    specimenI.objectIndex = 19;
    specimenI.range = 1.6f;
    specimenI.viewAngle = 30.0f;
    specimenI.cameraPosition = glm::vec3(1.75f, 1.5f, 4.5f);
    specimenI.cameraTarget = glm::vec3(1.75f, 1.25f, 5.2f);
    specimenI.animation = ANIM_SCALE;
    specimenI.duration = 3.0f;
    specimenI.amount = glm::vec3(1.25f);
    specimenI.repeats = 2;
    specimenI.sound = "sounds/specimen.wav";
    s.interactables.push_back(specimenI);
}
