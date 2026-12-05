#pragma once

#include "scene.h"

// Scene 2: operating room.
// The room is x -4.65..4.65, z -5.57..5.57, walls 3.4 high, door in the +Z wall.
// Back-left corner: the operating group (machine, table, lamp) against the left wall,
//                   closed off by curtains with a small gap the player can slip through.
// Right side: oxygen tanks on the back wall, the sofa, then the recovery bed by the door facing the sofa.
// Left wall: glass cabinets and low cabinets.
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
    // props from the hospital room pack, some placed more than once
    Model* oxygen   = new Model("models/surgery/oxygen_tank/oxygen_tank.obj");
    Model* shelf    = new Model("models/surgery/cabinet/cabinet.obj");
    Model* glassCab = new Model("models/surgery/glass_cabinet/glass_cabinet.obj");
    Model* sofa     = new Model("models/surgery/sofa/sofa.obj");
    Model* curtain  = new Model("models/surgery/curtain/curtain.obj");
    Model* tray     = new Model("models/surgery/food_table/food_table.obj");
    Model* bedMach  = new Model("models/surgery/bedside_machine/bedside_machine.obj");
    Model* wheel    = new Model("models/surgery/clean_wheelchair/clean_wheelchair.obj");

    // place them: model, position, rotation (degrees), scale
    // the room is stretched taller (7.0 on y) so the surgical machine fits under the ceiling
    s.objects.push_back({ room,     glm::vec3( 0.0f,  0.0f,    0.0f),  glm::vec3(0.0f),               glm::vec3(5.7f, 7.0f, 5.7f) }); // 0

    // operating group: all three share the same 301 degree turn so they keep the original arrangement,
    // with the machine's back against the left wall
    s.objects.push_back({ table,    glm::vec3(-1.5f,  0.365f, -3.62f), glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.25f)  }); // 1
    s.objects.push_back({ lamp,     glm::vec3(-1.5f,  3.405f, -3.62f), glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.12f)  }); // 2
    s.objects.push_back({ machine,  glm::vec3(-2.05f, 2.435f, -3.5f),  glm::vec3(0.0f, 301.0f, 0.0f), glm::vec3(0.25f)  }); // 3
    s.objects.push_back({ monitor,  glm::vec3( 0.65f, 0.09f,  -5.1f),  glm::vec3(0.0f, 180.0f, 0.0f), glm::vec3(0.02f)  }); // 4 (right of the table, screen faces the door)

    // curtains around the operating corner: three along the front with a gap, two down the right side
    s.objects.push_back({ curtain,  glm::vec3(-3.8f,  0.0f,   -2.1f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   }); // 5
    s.objects.push_back({ curtain,  glm::vec3(-2.12f, 0.0f,   -2.1f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   }); // 6
    s.objects.push_back({ curtain,  glm::vec3( 0.42f, 0.0f,   -2.1f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   }); // 7 (gap between 6 and 7)
    s.objects.push_back({ curtain,  glm::vec3( 1.3f,  0.0f,   -2.94f), glm::vec3(0.0f),               glm::vec3(6.0f)   }); // 8
    s.objects.push_back({ curtain,  glm::vec3( 1.3f,  0.0f,   -4.62f), glm::vec3(0.0f),               glm::vec3(6.0f)   }); // 9

    // oxygen tanks side by side on the back wall
    s.objects.push_back({ oxygen,   glm::vec3( 2.6f,  0.0f,   -5.3f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   }); // 10
    s.objects.push_back({ oxygen,   glm::vec3( 3.85f, 0.0f,   -5.3f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   }); // 11
    s.objects.push_back({ wheel,    glm::vec3( 3.2f,  0.0f,   -3.9f),  glm::vec3(0.0f),               glm::vec3(0.8f)   }); // 12 (parked by the tanks)

    // sofa, seat facing the door
    s.objects.push_back({ sofa,     glm::vec3( 2.9f,  0.0f,   -0.9f),  glm::vec3(0.0f, 270.0f, 0.0f), glm::vec3(6.0f)   }); // 13

    // recovery corner: the bed's head is against the door wall so the patient looks at the sofa
    s.objects.push_back({ bed,      glm::vec3( 3.6f,  0.708f,  4.35f), glm::vec3(0.0f, 270.0f, 0.0f), glm::vec3(0.6f)   }); // 14
    s.objects.push_back({ iv,       glm::vec3( 2.5f,  0.0f,    4.1f),  glm::vec3(0.0f),               glm::vec3(0.09f)  }); // 15
    s.objects.push_back({ bedMach,  glm::vec3( 2.55f, 0.0f,    5.15f), glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   }); // 16
    s.objects.push_back({ tray,     glm::vec3( 2.35f, 0.0f,    3.2f),  glm::vec3(0.0f,  90.0f, 0.0f), glm::vec3(6.0f)   }); // 17
    s.objects.push_back({ cabinet,  glm::vec3( 1.75f, 0.0f,    5.2f),  glm::vec3(0.0f),               glm::vec3(0.03f)  }); // 18
    s.objects.push_back({ octopus,  glm::vec3( 1.75f, 1.047f,  5.2f),  glm::vec3(0.0f),               glm::vec3(0.015f) }); // 19

    // left wall
    s.objects.push_back({ shelf,    glm::vec3(-4.4f,  0.0f,    1.6f),  glm::vec3(0.0f),               glm::vec3(6.0f)   }); // 20
    s.objects.push_back({ shelf,    glm::vec3(-4.4f,  0.0f,    3.2f),  glm::vec3(0.0f),               glm::vec3(6.0f)   }); // 21

    // glass objects go last so they can be blended over everything behind them
    s.objects.push_back({ glassCab, glm::vec3(-4.35f, 0.0f,   -1.5f),  glm::vec3(0.0f),               glm::vec3(6.0f)   }); // 22
    s.objects.push_back({ glassCab, glm::vec3(-4.35f, 0.0f,   -0.9f),  glm::vec3(0.0f),               glm::vec3(6.0f)   }); // 23
    s.objects.push_back({ jar,      glm::vec3( 1.75f, 1.047f,  5.2f),  glm::vec3(0.0f),               glm::vec3(0.015f) }); // 24 (jar is last)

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

    s.playerStart = glm::vec3(0.0f, 0.0f, 4.5f);   // just inside the door
}
