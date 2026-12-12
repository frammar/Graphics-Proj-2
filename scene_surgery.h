#pragma once

#include "scene.h"
#include "config.h"

void buildSurgery(Scene& s)
{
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
    Model* oxygen   = new Model("models/surgery/oxygen_rack/oxygen_rack.obj");
    Model* shelf    = new Model("models/surgery/cabinet/cabinet.obj");
    Model* glassCab = new Model("models/surgery/double_glass_cabinet/double_glass_cabinet.obj");
    Model* glassL   = new Model("models/surgery/glass_cabinet_door_left/glass_cabinet_door_left.obj");
    Model* glassR   = new Model("models/surgery/glass_cabinet_door_right/glass_cabinet_door_right.obj");
    Model* sofa     = new Model("models/surgery/sofa/sofa.obj");
    Model* curtain  = new Model("models/surgery/curtain_enclosure/curtain_enclosure.obj");
    Model* tray     = new Model("models/surgery/food_table/food_table.obj");
    Model* bedMach  = new Model("models/surgery/bedside_machine/bedside_machine.obj");
    Model* wheel    = new Model("models/surgery/clean_wheelchair/clean_wheelchair.obj");
    // cut out of the room model so it can swing
    Model* door     = new Model("models/surgery/door/door.obj");
    Model* blood    = new Model("models/surgery/room_blood/room_blood.obj");
    Model* flatline = new Model("models/surgery/monitor_flatline/monitor_flatline.obj");
    Model* wrist    = new Model("models/surgery/wristband/wristband.obj");
    Model* broken   = new Model("models/surgery/broken_jar/broken_jar.obj");
    Model* zombie   = new Model("models/player/zombie_cop/zombie_cop.obj");
    Model* ceiling  = new Model("models/surgery/surgery_ceiling/surgery_ceiling.obj");
    Model* panel    = new Model("models/surgery/electrical_panel/electrical_panel.obj");

    // order matters, the interactables use these indexes
    s.objects.push_back({ room,     glm::vec3( 0.0f,  0.0f,    0.0f),  glm::vec3(0.0f),               glm::vec3(5.7f, 7.0f, 5.7f) });   // taller so the surgical machine fits

    s.objects.push_back({ table,    glm::vec3(-1.5f,  0.365f, -3.62f), glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.25f)  });
    s.objects.push_back({ lamp,     glm::vec3(-1.5f,  3.405f, -3.62f), glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.12f)  });
    s.objects.back().ownPower = true;
    s.objects.push_back({ machine,  glm::vec3(-2.05f, 2.435f, -3.5f),  glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.25f)  });
    s.objects.push_back({ monitor,  glm::vec3( 0.65f, 0.09f,  -5.1f),  glm::vec3(0.0f, 180.0f, 0.0f), glm::vec3(0.02f)  });

    s.objects.push_back({ curtain,  glm::vec3(-1.6466f, 0.0f, -3.7566f), glm::vec3(0.0f),             glm::vec3(1.0f)   });

    s.objects.push_back({ oxygen,   glm::vec3( 4.4f,  0.0f,    1.4f),  glm::vec3(0.0f, 90.0f, 0.0f),  glm::vec3(1.0f)   });
    s.objects.push_back({ wheel,    glm::vec3( 3.4f,  0.0f,   -0.6f),  glm::vec3(0.0f),               glm::vec3(0.8f)   });

    s.objects.push_back({ sofa,     glm::vec3( 2.9f,  0.0f,   -3.9f),  glm::vec3(0.0f, 270.0f, 0.0f), glm::vec3(6.0f)   });

    s.objects.push_back({ bed,      glm::vec3( 3.6f,  0.708f,  4.35f), glm::vec3(0.0f, 270.0f, 0.0f), glm::vec3(0.6f)   });
    s.objects.push_back({ iv,       glm::vec3( 2.5f,  0.0f,    4.1f),  glm::vec3(0.0f),               glm::vec3(0.09f)  });
    s.objects.push_back({ bedMach,  glm::vec3( 2.55f, 0.0f,    5.15f), glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   });
    s.objects.push_back({ tray,     glm::vec3( 2.35f, 0.0f,    3.2f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   });
    s.objects.push_back({ cabinet,  glm::vec3( 1.75f, 0.0f,    5.2f),  glm::vec3(0.0f),               glm::vec3(0.03f)  });
    s.objects.push_back({ octopus,  glm::vec3( 1.75f, 1.047f,  5.2f),  glm::vec3(0.0f),               glm::vec3(0.015f) });

    s.objects.push_back({ shelf,    glm::vec3(-4.4f,  0.0f,    3.2f),  glm::vec3(0.0f),               glm::vec3(6.0f)   });

    s.objects.push_back({ door,     glm::vec3(-0.4586f, 0.0f, 5.6347f), glm::vec3(0.0f),             glm::vec3(1.0f)   });

    s.objects.push_back({ blood,    glm::vec3(0.0f),                    glm::vec3(0.0f),               glm::vec3(1.0f)   });

    // glass after the solid stuff, for blending
    s.objects.push_back({ glassCab, glm::vec3(-4.35f, 0.0f,   -1.2f),  glm::vec3(0.0f),               glm::vec3(1.0f)   });
    s.objects.push_back({ jar,      glm::vec3( 1.75f, 1.047f,  5.2f),  glm::vec3(0.0f),               glm::vec3(0.015f) });

    s.objects.push_back({ flatline, glm::vec3( 0.65f, 0.09f,  -5.1f),  glm::vec3(0.0f, 180.0f, 0.0f), glm::vec3(0.02f), glm::vec3(1.0f), false });

    s.objects.push_back({ wrist,    glm::vec3( 1.6f,  0.015f, -1.2f),  glm::vec3(0.0f),               glm::vec3(2.2f),  glm::vec3(1.0f), false });
    s.objects.push_back({ broken,   glm::vec3( 1.75f, 0.0f,    4.75f), glm::vec3(0.0f, 30.0f, 0.0f),  glm::vec3(1.0f),  glm::vec3(1.0f), false });
    s.objects.push_back({ zombie,   glm::vec3(0.0f),                    glm::vec3(0.0f),               glm::vec3(0.0108f), glm::vec3(1.0f), false });
    s.objects.push_back({ ceiling,  glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f) });
    s.objects.push_back({ glassL,   glm::vec3(-4.118f, 0.0f, -1.816f), glm::vec3(0.0f), glm::vec3(1.0f) });
    s.objects.push_back({ glassR,   glm::vec3(-4.118f, 0.0f, -0.584f), glm::vec3(0.0f), glm::vec3(1.0f) });
    s.objects.push_back({ panel,    glm::vec3(0.0f),                    glm::vec3(0.0f),               glm::vec3(5.7f, 7.0f, 5.7f) });
    s.objects.back().ownPower = true;

    s.minX = SURGERY_MIN_X;  s.maxX = SURGERY_MAX_X;
    s.minZ = SURGERY_MIN_Z;  s.maxZ = SURGERY_MAX_Z;
    s.pointLightPositions = SURGERY_POINT_LIGHTS;
    s.pointLightLevels = SURGERY_POINT_LIGHT_LEVELS;
    s.spotLightPosition  = SURGERY_SPOT_POS;
    s.spotLightDirection = SURGERY_SPOT_DIR;
    s.playerStart = SURGERY_PLAYER_START;
    s.playerStartYaw = SURGERY_PLAYER_START_YAW;
    s.gameStart = s.playerStart;

    // order matters here too (needs, storyNeeds...)
    Interactable doorI;
    doorI.objectIndex = 16;
    doorI.range = 0.85f;   // short, so the tray keeps you away from it
    doorI.viewAngle = 35.0f;
    doorI.cameraPosition = glm::vec3(0.0f, 1.3f, 2.2f);
    doorI.cameraTarget = glm::vec3(0.0f, 1.3f, 5.63f);
    doorI.isDoor = true;
    doorI.openAngle = -100.0f;
    doorI.targetScene = 0;
    doorI.sound = "sounds/door_open.wav";
    s.interactables.push_back(doorI);

    Interactable lampI;
    lampI.objectIndex = 2;
    lampI.range = 2.6f;
    lampI.viewAngle = 35.0f;
    lampI.cameraPosition = glm::vec3(0.4f, 1.3f, -2.4f);
    lampI.cameraTarget = glm::vec3(-1.5f, 2.5f, -3.62f);
    lampI.animation = ANIM_ROTATE;
    lampI.duration = 4.0f;
    lampI.amount = glm::vec3(0.0f, 720.0f, 0.0f);
    lampI.sound = "sounds/lamp_spin.wav";
    lampI.storyNeeds = 4;   // wristband, or spinning it early kills the buzz
    lampI.attract = true;
    lampI.attractPeriod = 1.3f;
    lampI.attractColor = glm::vec3(1.0f, 0.95f, 0.8f);
    lampI.attractSound = "sounds/lamp_buzz.wav";
    lampI.attractSpot = true;
    lampI.attractStrength = 0.0f;   // the event light is for the panel
    s.interactables.push_back(lampI);

    Interactable monitorI;
    monitorI.objectIndex = 4;
    monitorI.range = 2.2f;
    monitorI.viewAngle = 35.0f;
    monitorI.cameraPosition = glm::vec3(0.65f, 1.45f, -3.75f);
    monitorI.cameraTarget = glm::vec3(0.65f, 1.3f, -5.1f);
    monitorI.animation = ANIM_COLOR;
    monitorI.duration = 3.0f;
    monitorI.amount = glm::vec3(1.0f);
    monitorI.repeats = 3;
    monitorI.flashObject = 20;   // red flatline
    monitorI.sound = "sounds/monitor.wav";
    monitorI.attract = true;
    monitorI.attractPeriod = 1.0f;
    monitorI.attractColor = glm::vec3(0.2f, 1.0f, 0.35f);
    monitorI.attractSound = "sounds/monitor_beat.wav";
    monitorI.attractStrength = 1.6f;
    monitorI.attractLight = glm::vec3(0.65f, 1.3f, -4.7f);
    s.interactables.push_back(monitorI);

    Interactable wheelI;
    wheelI.objectIndex = 7;
    wheelI.range = 2.4f;
    wheelI.viewAngle = 30.0f;
    wheelI.cameraPosition = glm::vec3(1.6f, 1.6f, 0.9f);
    wheelI.cameraTarget = glm::vec3(3.1f, 0.5f, -0.6f);
    wheelI.animation = ANIM_TRANSLATE;
    wheelI.duration = 2.4f;
    wheelI.amount = glm::vec3(-0.7f, 0.0f, -0.2f);
    wheelI.yieldsTo = 12;   // pushing it back
    wheelI.sound = "sounds/wheelchair.wav";
    s.interactables.push_back(wheelI);

    Interactable wristI;
    wristI.objectIndex = 21;
    wristI.range = 1.6f;
    wristI.viewAngle = 45.0f;
    wristI.moveOnE = true;
    wristI.isPickup = true;
    wristI.autoMove = glm::vec3(0.0f, 0.93f, 0.3f);
    wristI.autoTurn = glm::vec3(-15.0f, 0.0f, 0.0f);
    wristI.autoTime = 1.0f;
    wristI.duration = 3.5f;
    wristI.cameraPosition = glm::vec3(1.6f, 1.01f, -0.64f);
    wristI.cameraTarget = glm::vec3(1.6f, 0.96f, -0.83f);
    wristI.sound = "sounds/paper.wav";
    s.interactables.push_back(wristI);

    Interactable trayI;
    trayI.objectIndex = 12;
    trayI.automatic = true;
    trayI.needs = 10;   // power is back
    trayI.autoRange = 2.2f;
    trayI.autoMove = glm::vec3(-2.35f, 0.0f, 2.0f);
    trayI.autoTurn = glm::vec3(0.0f, -90.0f, 0.0f);
    trayI.autoTime = 1.5f;
    trayI.sound = "sounds/tray_roll.wav";
    trayI.endSound = "sounds/tray_crash.wav";
    s.interactables.push_back(trayI);

    Interactable jarI;
    jarI.objectIndex = 19;
    jarI.moveOnE = true;
    jarI.range = 2.2f;
    jarI.viewAngle = 35.0f;
    jarI.duration = 2.6f;   // fall, spill, then a moment to look
    jarI.needs = 10;
    jarI.autoMove = glm::vec3(0.0f, -1.047f, -0.45f);
    jarI.autoTurn = glm::vec3(-70.0f, 0.0f, 0.0f);
    jarI.autoTime = 0.45f;
    jarI.autoFall = true;
    jarI.autoHide = true;
    jarI.revealObject = 22;   // broken glass
    jarI.carries = 14;   // specimen
    jarI.sound = "sounds/glass_break.wav";
    jarI.cameraPosition = glm::vec3(1.75f, 1.3f, 2.8f);
    jarI.cameraTarget = glm::vec3(1.75f, 0.75f, 4.7f);
    jarI.attract = true;
    jarI.attractPeriod = 3.0f;
    jarI.attractColor = glm::vec3(0.3f, 1.0f, 0.2f);
    jarI.attractSound = "sounds/specimen_breath.wav";
    jarI.attractPulse = true;
    jarI.attractStrength = 2.5f;
    jarI.attractLight = glm::vec3(1.75f, 1.25f, 4.75f);
    s.interactables.push_back(jarI);

    Interactable spillI;
    spillI.objectIndex = 14;
    spillI.automatic = true;
    spillI.needs = 6;
    spillI.autoMove = glm::vec3(0.0f, 0.075f + SURGERY_FLOOR_Y, -0.2f);   // tentacles reach 7.5 cm below its origin
    spillI.autoTurn = glm::vec3(160.0f, 0.0f, 0.0f);
    spillI.autoTime = 0.8f;
    s.interactables.push_back(spillI);

    Interactable specimenI;
    specimenI.objectIndex = 14;
    specimenI.range = 1.8f;
    specimenI.viewAngle = 35.0f;
    specimenI.cameraPosition = glm::vec3(1.75f, 0.9f, 3.7f);
    specimenI.cameraTarget = glm::vec3(1.75f, 0.18f, 4.55f);
    specimenI.animation = ANIM_SCALE;
    specimenI.duration = 2.6f;
    specimenI.amount = glm::vec3(1.35f);
    specimenI.scaleOnFloor = true;
    specimenI.repeats = 2;
    specimenI.needs = 7;
    specimenI.gameOver = true;
    specimenI.revealObject = 23;   // zombie
    specimenI.sound = "sounds/specimen.wav";
    s.interactables.push_back(specimenI);

    Interactable cabinetI;
    cabinetI.objectIndex = 26;
    cabinetI.range = 2.2f;
    cabinetI.viewAngle = 35.0f;
    cabinetI.cameraPosition = glm::vec3(-2.2f, 1.55f, -0.7f);
    cabinetI.cameraTarget = glm::vec3(-4.2f, 0.9f, -1.2f);
    cabinetI.animation = ANIM_ROTATE;
    cabinetI.swing = true;
    cabinetI.duration = 3.0f;
    cabinetI.amount = glm::vec3(0.0f, -100.0f, 0.0f);
    cabinetI.partner = 25;   // left door
    cabinetI.partnerAmount = glm::vec3(0.0f, 100.0f, 0.0f);
    cabinetI.sound = "sounds/cabinet_creak.wav";
    s.interactables.push_back(cabinetI);

    Interactable panelI;
    panelI.objectIndex = 27;
    panelI.range = 1.8f;
    panelI.viewAngle = 35.0f;
    panelI.cameraPosition = glm::vec3(-3.3f, 1.6f, 0.0f);
    panelI.cameraTarget = glm::vec3(-4.62f, 1.6f, 0.0f);
    panelI.animation = ANIM_COLOR;
    panelI.duration = 2.0f;
    panelI.amount = glm::vec3(0.25f);
    panelI.sound = "sounds/panel_switch.wav";
    panelI.storyNeeds = 4;   // wristband
    panelI.blackout = true;
    panelI.attract = true;
    panelI.attractPulse = true;
    panelI.attractPeriod = 2.0f;
    panelI.attractColor = glm::vec3(1.0f, 0.6f, 0.2f);
    panelI.attractStrength = 2.0f;
    panelI.attractLight = glm::vec3(-4.3f, 1.6f, 0.0f);
    s.interactables.push_back(panelI);

    Interactable wheelRollI;
    wheelRollI.objectIndex = 7;
    wheelRollI.automatic = true;
    wheelRollI.needs = 2;   // monitor
    wheelRollI.autoNotIn = glm::vec4(-4.7f, 1.4f, -5.6f, -2.0f);   // behind the curtains
    wheelRollI.autoSeeAngle = 40.0f;
    wheelRollI.autoMove = glm::vec3(-1.8f, 0.0f, -0.5f);
    wheelRollI.autoTime = 2.0f;
    wheelRollI.sound = "sounds/wheelchair.wav";
    s.interactables.push_back(wheelRollI);

    Interactable wheelBackI;
    wheelBackI.objectIndex = 7;
    wheelBackI.range = 2.8f;
    wheelBackI.viewAngle = 35.0f;
    wheelBackI.cameraPosition = glm::vec3(0.4f, 1.7f, 0.6f);
    wheelBackI.cameraTarget = glm::vec3(1.9f, 0.4f, -1.0f);
    wheelBackI.animation = ANIM_TRANSLATE;
    wheelBackI.duration = 2.6f;
    wheelBackI.amount = glm::vec3(1.8f, 0.0f, 0.5f);
    wheelBackI.stays = true;
    wheelBackI.needs = 11;
    wheelBackI.revealObject = 21;   // wristband
    wheelBackI.revealLook = glm::vec3(1.6f, 0.02f, -1.2f);
    wheelBackI.sound = "sounds/wheelchair.wav";
    s.interactables.push_back(wheelBackI);
}
