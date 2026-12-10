#pragma once

#include "scene.h"
#include "config.h"

// Scene 2: operating room.
// The room is x -4.65..4.65, z -5.57..5.57, walls 3.4 high, door in the +Z wall.
// Back-left corner: the operating group (machine, table, lamp) against the left wall,
//                   closed off by curtains with a small gap the player can slip through.
// Right side: oxygen tanks on the back wall, the sofa, then the recovery bed by the door facing the sofa.
// Left wall: a double glass cabinet and a low cabinet.
//
// The story ("Patient 7"): the surgery went wrong and the patient crawled off the table (the blood trail).
// Each step only starts once the one before it is done:
//   heart monitor beats on its own -> E: it flatlines -> the wheelchair rolls out by itself ->
//   E: push it back, a PATIENT 7 wristband is left on the floor -> E: read it -> the surgical lamp
//   starts flickering -> E: swing it, the specimen jar starts glowing green -> walking toward the jar,
//   the food tray rolls across the door -> E: the jar falls and shatters, spilling the specimen ->
//   E: it swells, then leaps at your face -> you are the zombie: GAME OVER.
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
    Model* glassL   = new Model("models/surgery/glass_cabinet_door_left/glass_cabinet_door_left.obj");
    Model* glassR   = new Model("models/surgery/glass_cabinet_door_right/glass_cabinet_door_right.obj");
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
    // story props, hidden until their step: the patient's wristband, the smashed jar, and the player as a zombie
    Model* wrist    = new Model("models/surgery/wristband/wristband.obj");
    Model* broken   = new Model("models/surgery/broken_jar/broken_jar.obj");
    Model* zombie   = new Model("models/player/zombie_cop/zombie_cop.obj");
    Model* ceiling  = new Model("models/surgery/surgery_ceiling/surgery_ceiling.obj");
    Model* panel    = new Model("models/surgery/electrical_panel/electrical_panel.obj");

    // place them: model, position, rotation (degrees), scale
    // the room is stretched taller (7.0 on y) so the surgical machine fits under the ceiling
    s.objects.push_back({ room,     glm::vec3( 0.0f,  0.0f,    0.0f),  glm::vec3(0.0f),               glm::vec3(5.7f, 7.0f, 5.7f) }); // 0

    // operating group: all three share the same 301 degree turn so they keep the original arrangement,
    // with the machine's back against the left wall
    s.objects.push_back({ table,    glm::vec3(-1.5f,  0.365f, -3.62f), glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.25f)  }); // 1
    s.objects.push_back({ lamp,     glm::vec3(-1.5f,  3.405f, -3.62f), glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.12f)  }); // 2
    s.objects.back().ownPower = true;   // its lenses keep glowing through the blackout
    s.objects.push_back({ machine,  glm::vec3(-2.05f, 2.435f, -3.5f),  glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.25f)  }); // 3
    s.objects.push_back({ monitor,  glm::vec3( 0.65f, 0.09f,  -5.1f),  glm::vec3(0.0f, 180.0f, 0.0f), glm::vec3(0.02f)  }); // 4 (right of the table, screen faces the door)

    // curtain enclosure around the operating corner: three panels along the front with a gap, two down the right side
    s.objects.push_back({ curtain,  glm::vec3(-1.6466f, 0.0f, -3.7566f), glm::vec3(0.0f),             glm::vec3(1.0f)   }); // 5

    // oxygen rack (eight tanks) on the back wall
    s.objects.push_back({ oxygen,   glm::vec3( 4.4f,  0.0f,    1.4f),  glm::vec3(0.0f, 90.0f, 0.0f),  glm::vec3(1.0f)   }); // 6 (against the +X wall, out in the open)
    s.objects.push_back({ wheel,    glm::vec3( 3.4f,  0.0f,   -0.6f),  glm::vec3(0.0f),               glm::vec3(0.8f)   }); // 7 (parked out in the open, by the +X wall)

    // sofa, seat facing the door
    s.objects.push_back({ sofa,     glm::vec3( 2.9f,  0.0f,   -3.9f),  glm::vec3(0.0f, 270.0f, 0.0f), glm::vec3(6.0f)   }); // 8 (in front of the tanks)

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

    // left where the wheelchair stood once it is pushed back (label toward the room)
    s.objects.push_back({ wrist,    glm::vec3( 1.6f,  0.015f, -1.2f),  glm::vec3(0.0f),               glm::vec3(2.2f),  glm::vec3(1.0f), false }); // 21
    // where the jar lands when it falls off the cabinet
    s.objects.push_back({ broken,   glm::vec3( 1.75f, 0.0f,    4.75f), glm::vec3(0.0f, 30.0f, 0.0f),  glm::vec3(1.0f),  glm::vec3(1.0f), false }); // 22
    // the ending: placed where the player stands when it happens
    s.objects.push_back({ zombie,   glm::vec3(0.0f),                    glm::vec3(0.0f),               glm::vec3(0.0108f), glm::vec3(1.0f), false }); // 23
    // drop ceiling under the room's ceiling: tile sections (two broken, their tiles fallen to the floor)
    // and glowing light panels, all one model laid out in room coordinates
    s.objects.push_back({ ceiling,  glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f) }); // 24
    // the glass cabinet's two doors (18 is the cabinet without them); each model's origin is its hinge
    s.objects.push_back({ glassL,   glm::vec3(-4.118f, 0.0f, -1.816f), glm::vec3(0.0f), glm::vec3(1.0f) }); // 25
    s.objects.push_back({ glassR,   glm::vec3(-4.118f, 0.0f, -0.584f), glm::vec3(0.0f), glm::vec3(1.0f) }); // 26
    // the electrical panel on the left wall (cut out of the room model, so it is placed like the room)
    s.objects.push_back({ panel,    glm::vec3(0.0f),                    glm::vec3(0.0f),               glm::vec3(5.7f, 7.0f, 5.7f) }); // 27
    s.objects.back().ownPower = true;   // its faint glow shows where it is in the blackout

    // walking bounds, lights and start points: config.h, section 7
    s.minX = SURGERY_MIN_X;  s.maxX = SURGERY_MAX_X;
    s.minZ = SURGERY_MIN_Z;  s.maxZ = SURGERY_MAX_Z;
    s.pointLightPositions = SURGERY_POINT_LIGHTS;
    s.pointLightLevels = SURGERY_POINT_LIGHT_LEVELS;    // the four wall lamps
    s.spotLightPosition  = SURGERY_SPOT_POS;         // the surgical lamp over the table
    s.spotLightDirection = SURGERY_SPOT_DIR;
    s.playerStart = SURGERY_PLAYER_START;            // just inside the door
    s.playerStartYaw = SURGERY_PLAYER_START_YAW;
    s.gameStart = s.playerStart;

    // ---- interactive objects: press E when close and looking at them ----
    // Each one: which object, range, view angle, camera spot, what the camera looks at,
    // animation, how long it plays, and how much it changes.

    // door (rotation): creaks open and the camera goes through it into the lobby
    // (the locked door that needs the key is in the lobby)
    Interactable doorI;
    doorI.objectIndex = 16;
    doorI.range = 0.85f;                // short: once the tray is across the doorway the player can't get this close
    doorI.viewAngle = 35.0f;
    doorI.cameraPosition = glm::vec3(0.0f, 1.3f, 2.2f);
    doorI.cameraTarget = glm::vec3(0.0f, 1.3f, 5.63f);
    doorI.isDoor = true;
    doorI.openAngle = -100.0f;          // negative = swings out of the room, away from the player
    doorI.targetScene = 0;
    doorI.sound = "sounds/door_open.wav";
    s.interactables.push_back(doorI);

    // Interactable indices: 0 door, 1 lamp, 2 monitor, 3 wheelchair, 4 wristband, 5 tray rolls across the
    // door, 6 jar (falls on E), 7 specimen spills, 8 specimen (the end), 9 glass cabinet doors,
    // 10 electrical panel, 11 wheelchair rolls at the player, 12 wheelchair pushed back.
    // Always available (no story step needed, and each resets): lamp, monitor, wheelchair, glass cabinet,
    // panel. The story: monitor -> the wheelchair rolls at the player -> pushing it back uncovers the
    // wristband -> wristband (blackout) -> panel (power back) -> jar -> specimen.

    // surgical lamp (rotation): E spins it two full turns (its light on while it spins), then it goes
    // back to how it was. It flickers and buzzes in the blackout, until the panel brings the power back.
    Interactable lampI;
    lampI.objectIndex = 2;
    lampI.range = 2.6f;
    lampI.viewAngle = 35.0f;
    lampI.cameraPosition = glm::vec3(0.4f, 1.3f, -2.4f);    // low, looking up at the lamp heads (2.0..2.7 high)
    lampI.cameraTarget = glm::vec3(-1.5f, 2.5f, -3.62f);
    lampI.animation = ANIM_ROTATE;
    lampI.duration = 4.0f;
    lampI.amount = glm::vec3(0.0f, 720.0f, 0.0f);
    lampI.sound = "sounds/lamp_spin.wav";
    lampI.attract = true;
    lampI.attractPeriod = 1.3f;
    lampI.attractColor = glm::vec3(1.0f, 0.95f, 0.8f);
    lampI.attractSound = "sounds/lamp_buzz.wav";
    lampI.attractSpot = true;           // the room's operating light is dead in the blackout; it sputters with the buzz
    lampI.attractStrength = 0.0f;       // its sputter is its own spotlight; the room's one glow light is the panel's
    s.interactables.push_back(lampI);

    // heart monitor (color): beats green by itself when you come in (the first thing to check);
    // E: the screen flatlines, flashing a red flat line three times and lighting the corner red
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
    monitorI.attract = true;            // a heartbeat: two quick green pulses every second
    monitorI.attractPeriod = 1.0f;
    monitorI.attractColor = glm::vec3(0.2f, 1.0f, 0.35f);
    monitorI.attractSound = "sounds/monitor_beat.wav";   // heartbeat and the monitor's beep
    monitorI.attractStrength = 1.6f;    // a strong green pulse on the wall and floor around it
    monitorI.attractLight = glm::vec3(0.65f, 1.3f, -4.7f);   // just in front of the screen
    s.interactables.push_back(monitorI);

    // wheelchair (translation): E rolls it out a little and back (any time it isn't rolled out at you)
    Interactable wheelI;
    wheelI.objectIndex = 7;
    wheelI.range = 2.4f;
    wheelI.viewAngle = 30.0f;
    wheelI.cameraPosition = glm::vec3(1.6f, 1.6f, 0.9f);
    wheelI.cameraTarget = glm::vec3(3.1f, 0.5f, -0.6f);
    wheelI.animation = ANIM_TRANSLATE;
    wheelI.duration = 2.4f;
    wheelI.amount = glm::vec3(-0.7f, 0.0f, -0.2f);    // out toward the room, and back
    wheelI.yieldsTo = 12;               // once it has rolled at the player, E pushes it back instead
    wheelI.sound = "sounds/wheelchair.wav";
    s.interactables.push_back(wheelI);

    // wristband (picked up): it comes up off the floor into the player's view, label tilted toward them
    // ("PATIENT 7 - SPECIMEN REMOVED"), stays a moment to be read, then it's gone into their pocket
    Interactable wristI;
    wristI.objectIndex = 21;
    wristI.range = 1.6f;
    wristI.viewAngle = 45.0f;
    wristI.moveOnE = true;
    wristI.isPickup = true;
    wristI.autoMove = glm::vec3(0.0f, 0.93f, 0.3f);    // up to (1.6, 0.945, -0.9)
    wristI.autoTurn = glm::vec3(-15.0f, 0.0f, 0.0f);   // label (on the band's +z side) tips up to the camera
    wristI.autoTime = 1.0f;
    wristI.duration = 3.5f;
    wristI.cameraPosition = glm::vec3(1.6f, 1.01f, -0.64f);
    wristI.cameraTarget = glm::vec3(1.6f, 0.96f, -0.83f);   // where the label ends up
    wristI.sound = "sounds/paper.wav";
    s.interactables.push_back(wristI);

    // on the way to the glowing jar, the food tray rolls across the room by itself and turns side-on
    // in front of the door, so the player can't leave any more (the door's short range does the rest)
    Interactable trayI;
    trayI.objectIndex = 12;
    trayI.automatic = true;
    trayI.needs = 10;                   // after the power is back
    trayI.autoRange = 2.2f;
    trayI.autoMove = glm::vec3(-2.35f, 0.0f, 2.0f);   // from (2.35, 3.2) to (0, 5.2), in front of the doorway
    trayI.autoTurn = glm::vec3(0.0f, -90.0f, 0.0f);   // long side across the door
    trayI.autoTime = 1.5f;
    trayI.sound = "sounds/tray_roll.wav";         // its wheels rattle across the floor...
    trayI.endSound = "sounds/tray_crash.wav";     // ...and it slams against the door frame
    s.interactables.push_back(trayI);

    // specimen jar (E): glows green after the lamp; E tips it off the cabinet and it shatters on the floor
    Interactable jarI;
    jarI.objectIndex = 19;
    jarI.moveOnE = true;                // E: the camera watches it tip over, fall and smash, and the specimen crawl out
    jarI.range = 2.2f;
    jarI.viewAngle = 35.0f;
    jarI.duration = 2.6f;               // fall (0.45 s), then the specimen spills out (0.8 s), then a moment to look
    jarI.needs = 10;                    // glows once the power is back
    jarI.autoMove = glm::vec3(0.0f, -1.047f, -0.45f);
    jarI.autoTurn = glm::vec3(-70.0f, 0.0f, 0.0f);   // tips toward the player
    jarI.autoTime = 0.45f;
    jarI.autoFall = true;
    jarI.autoHide = true;
    jarI.revealObject = 22;             // the puddle and glass
    jarI.carries = 14;                  // the specimen falls inside it
    jarI.sound = "sounds/glass_break.wav";
    jarI.cameraPosition = glm::vec3(1.75f, 1.3f, 2.8f);   // far enough back to see the cabinet top and the floor
    jarI.cameraTarget = glm::vec3(1.75f, 0.75f, 4.7f);
    jarI.attract = true;
    jarI.attractPeriod = 3.0f;          // long enough for one breath
    jarI.attractColor = glm::vec3(0.3f, 1.0f, 0.2f);
    jarI.attractSound = "sounds/specimen_breath.wav";   // the specimen breathes, low and deep, with each glow
    jarI.attractPulse = true;           // a sickly green glow swelling and fading around the jar
    jarI.attractStrength = 2.5f;
    jarI.attractLight = glm::vec3(1.75f, 1.25f, 4.75f);   // just in front of the jar
    s.interactables.push_back(jarI);

    // out of the broken glass, the specimen slides out, rises and rears back onto its body,
    // its tentacled underside (the model's -y end) pointing straight at the camera
    Interactable spillI;
    spillI.objectIndex = 14;
    spillI.automatic = true;
    spillI.needs = 6;
    spillI.autoMove = glm::vec3(0.0f, 0.075f + SURGERY_FLOOR_Y, -0.2f);   // its tentacles reach 7.5 cm below its origin: rest them on the tiles
    spillI.autoTurn = glm::vec3(160.0f, 0.0f, 0.0f);    // from lying (-70, as the jar fell) to 90: head away, tentacles toward the player
    spillI.autoTime = 0.8f;
    s.interactables.push_back(spillI);

    // specimen (scaling), the end: swells twice as if breathing, then leaps at the player's face
    Interactable specimenI;
    specimenI.objectIndex = 14;
    specimenI.range = 1.8f;
    specimenI.viewAngle = 35.0f;
    specimenI.cameraPosition = glm::vec3(1.75f, 0.9f, 3.7f);
    specimenI.cameraTarget = glm::vec3(1.75f, 0.18f, 4.55f);
    specimenI.animation = ANIM_SCALE;
    specimenI.duration = 2.6f;
    specimenI.amount = glm::vec3(1.35f);
    specimenI.scaleOnFloor = true;      // its tentacles touch the floor: grow up from it, not into it
    specimenI.repeats = 2;
    specimenI.needs = 7;
    specimenI.gameOver = true;
    specimenI.revealObject = 23;        // the zombie
    specimenI.sound = "sounds/specimen.wav";
    s.interactables.push_back(specimenI);

    // glass cabinet (rotation): both doors swing open on their hinges, stay open a moment and close
    Interactable cabinetI;
    cabinetI.objectIndex = 26;          // right door; the left one is its partner and opens the other way
    cabinetI.range = 2.2f;
    cabinetI.viewAngle = 35.0f;
    cabinetI.cameraPosition = glm::vec3(-2.2f, 1.55f, -0.7f);
    cabinetI.cameraTarget = glm::vec3(-4.2f, 0.9f, -1.2f);
    cabinetI.animation = ANIM_ROTATE;
    cabinetI.swing = true;
    cabinetI.duration = 3.0f;
    cabinetI.amount = glm::vec3(0.0f, -100.0f, 0.0f);
    cabinetI.partner = 25;
    cabinetI.partnerAmount = glm::vec3(0.0f, 100.0f, 0.0f);
    cabinetI.sound = "sounds/cabinet_creak.wav";
    s.interactables.push_back(cabinetI);

    // electrical panel (color): E flicks the breaker: the room's lights go off and flicker back on.
    // Reading the wristband kills the power (blackout.h); then E brings it back for good.
    Interactable panelI;
    panelI.objectIndex = 27;
    panelI.range = 1.8f;
    panelI.viewAngle = 35.0f;
    panelI.cameraPosition = glm::vec3(-3.3f, 1.6f, 0.0f);
    panelI.cameraTarget = glm::vec3(-4.62f, 1.6f, 0.0f);   // the middle of the panel
    panelI.animation = ANIM_COLOR;
    panelI.duration = 2.0f;
    panelI.amount = glm::vec3(0.25f);   // goes dark with the room while the power is off, then lights up again
    panelI.sound = "sounds/panel_switch.wav";
    panelI.storyNeeds = 4;              // the blackout comes after reading the wristband
    panelI.blackout = true;
    panelI.attract = true;              // a soft amber glow swells over it (like the notes), so the player knows where to go
    panelI.attractPulse = true;
    panelI.attractPeriod = 2.0f;
    panelI.attractColor = glm::vec3(1.0f, 0.6f, 0.2f);
    panelI.attractStrength = 2.0f;
    panelI.attractLight = glm::vec3(-4.3f, 1.6f, 0.0f);   // just in front of the panel
    s.interactables.push_back(panelI);

    // once the patient flatlines, the wheelchair rolls on its own from the +X wall toward the player,
    // stopping in the open. It waits until the player is out of the curtains and looking its way.
    Interactable wheelRollI;
    wheelRollI.objectIndex = 7;
    wheelRollI.automatic = true;
    wheelRollI.needs = 2;
    wheelRollI.autoNotIn = glm::vec4(-4.7f, 1.4f, -5.6f, -2.0f);   // the curtained operating corner
    wheelRollI.autoSeeAngle = 40.0f;
    wheelRollI.autoMove = glm::vec3(-1.8f, 0.0f, -0.5f);  // from (3.4, -0.6) to (1.6, -1.1)
    wheelRollI.autoTime = 2.0f;
    wheelRollI.sound = "sounds/wheelchair.wav";
    s.interactables.push_back(wheelRollI);

    // wheelchair pushed back (translation): E pushes it back to its place; the patient's wristband
    // was under it, left on the floor
    Interactable wheelBackI;
    wheelBackI.objectIndex = 7;
    wheelBackI.range = 2.8f;
    wheelBackI.viewAngle = 35.0f;
    wheelBackI.cameraPosition = glm::vec3(0.4f, 1.7f, 0.6f);
    wheelBackI.cameraTarget = glm::vec3(1.9f, 0.4f, -1.0f);    // the chair, rolled out
    wheelBackI.animation = ANIM_TRANSLATE;
    wheelBackI.duration = 2.6f;         // time to look down at the wristband once the chair is off it
    wheelBackI.amount = glm::vec3(1.8f, 0.0f, 0.5f);    // back the way it came
    wheelBackI.stays = true;
    wheelBackI.needs = 11;
    wheelBackI.revealObject = 21;
    wheelBackI.revealLook = glm::vec3(1.6f, 0.02f, -1.2f);   // the camera looks down at the wristband
    wheelBackI.sound = "sounds/wheelchair.wav";
    s.interactables.push_back(wheelBackI);
}
