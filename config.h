#pragma once

// =====================================================================================
//  config.h - every tunable number of the game in one place.
//
//  Change a value here and rebuild; the code reads it from here instead of having the
//  number written inside the function. Nothing in this file is logic, only settings.
//
//  What is NOT here, on purpose:
//    - the layout of each room (which model goes where, and each interactable's own
//      camera spot / range / animation): that is the level itself, in scene_lobby.h and
//      scene_surgery.h. Default values for interactables are here (INTERACT_DEFAULT_...).
//    - which objects move in horror mode (the list in initHorror, horror.h).
//    - camera.h: the LearnOpenGL camera class, not used by the game.
//
//  Shader values (vignette, grain, rim glow, shadow bias...) are sent to the shaders as
//  uniforms every frame, so they are changed here too.
// =====================================================================================

#include <vector>
#include <glad/glad.h>       // must come before GLFW
#include <GLFW/glfw3.h>      // for the GLFW_KEY_... names below
#include <glm/glm.hpp>

const float TWO_PI = 6.2832f;   // one full circle in radians (used for waves that repeat every N seconds)


// =====================================================================================
//  1. WINDOW AND RENDERING
// =====================================================================================
const int   WINDOW_WIDTH  = 1280;
const int   WINDOW_HEIGHT = 720;
const char* const WINDOW_TITLE = "Abandoned Hospital";
const int   GL_VERSION_MAJOR = 4;
const int   GL_VERSION_MINOR = 3;
const int   VSYNC_INTERVAL = 1;           // 1 = wait for the screen refresh, 0 = as fast as possible

const float FOV_deg = 45.0f;              // field of view of the player's camera, degrees
const float NEAR_PLANE = 0.1f;
const float FAR_PLANE = 100.0f;


// =====================================================================================
//  2. CONTROLS (GLFW key codes)
// =====================================================================================
// movement and looking (held down)
const int KEY_QUIT          = GLFW_KEY_ESCAPE;
const int KEY_FORWARD       = GLFW_KEY_W;
const int KEY_BACK          = GLFW_KEY_S;
const int KEY_RIGHT         = GLFW_KEY_D;
const int KEY_LEFT          = GLFW_KEY_A;
const int KEY_TURN_RIGHT    = GLFW_KEY_RIGHT;
const int KEY_TURN_LEFT     = GLFW_KEY_LEFT;
const int KEY_LOOK_UP       = GLFW_KEY_UP;
const int KEY_LOOK_DOWN     = GLFW_KEY_DOWN;
const int KEY_INTERACT      = GLFW_KEY_E;
const int KEY_SCENE_LOBBY   = GLFW_KEY_1;
const int KEY_SCENE_SURGERY = GLFW_KEY_2;

// toggles (one press = one change)
const int KEY_HORROR        = GLFW_KEY_H;
const int KEY_LAMPS         = GLFW_KEY_L;
const int KEY_FLASHLIGHT    = GLFW_KEY_F;
const int KEY_DIMMER        = GLFW_KEY_LEFT_BRACKET;
const int KEY_BRIGHTER      = GLFW_KEY_RIGHT_BRACKET;
const int KEY_SPOT_COLOR    = GLFW_KEY_K;
const int KEY_VIEW_TOP      = GLFW_KEY_3;
const int KEY_VIEW_FRONT    = GLFW_KEY_4;
const int KEY_VIEW_SIDE     = GLFW_KEY_5;
const int KEY_VIEW_PERSP    = GLFW_KEY_6;
const int KEY_THIRD_PERSON  = GLFW_KEY_P;
const int KEY_SHADOWS       = GLFW_KEY_O;
const int KEY_CONTROLS      = GLFW_KEY_C;   // shows / hides the list of controls


// =====================================================================================
//  3. PLAYER
// =====================================================================================
const char* const PLAYER_MODEL = "models/player/security_guard/security_guard.obj";
const int   START_SCENE = 0;              // 0 = lobby, 1 = surgery
const float PLAYER_SPEED = 2.5f;          // walking speed, units per second
const float TurnSpeed = 150.0f;           // arrow keys: degrees per second
const float eye_height = 1.6f;            // first-person camera height
const float PLAYER_SCALE = 1.25f;         // size of the player model
const float FP_MIN_PITCH = -89.0f;        // first person: how far down / up you can look
const float FP_MAX_PITCH = 89.0f;

// body motion of the player model (seen in third person)
const float STEPS_PER_SECOND = 1.8f;      // one full cycle = two steps (left foot, right foot)
const float WALK_BLEND_SPEED = 5.0f;      // how fast it switches between standing and walking
const float BREATH_HEIGHT = 0.005f;       // standing: rise and fall, metres
const float BREATH_PERIOD = 4.0f;         // standing: seconds per breath
const float STEP_BOB = 0.012f;            // walking: up and down per step, metres
const float STEP_SWAY = 0.008f;           // walking: sideways shift, metres
const float STEP_LEAN = 0.6f;             // walking: sideways lean, degrees


// =====================================================================================
//  4. THIRD-PERSON CAMERA
// =====================================================================================
const float tp_min_pitch = -35.0f, TP_MAX_PITCH = 25.0f;   // low enough to see the floor; lower pushes the camera into the ceiling

// over-the-shoulder camera (the one in use)
const bool  NEW_THIRD_PERSON = true;      // false = the old close camera below
const float SHOULDER_SIDE = 0.35f;        // how far to the right of the head the camera's pivot is (the shoulder)
const float SHOULDER_Y = 1.7f;            // pivot height, just above the shoulder (the arms stay low in the picture)
const float SHOULDER_DIST = 0.9f;         // how far back from the shoulder the camera wants to be (close: head and shoulders)
const float SHOULDER_MIN_DIST = 0.3f;     // closest it is pulled in
const float GLIDE_IN = 12.0f;             // how fast the camera glides closer (fast, so it doesn't sit inside furniture)
const float GLIDE_OUT = 3.0f;             // how fast it glides back out (slow and smooth)
const float GLIDE_SIDE = 5.0f;            // how fast it glides from one shoulder to the other
const float CAM_STEP = 0.05f;             // it moves back from the shoulder in steps this long
const float CAM_GAP = 0.1f;               // and stops this far in front of whatever it hits
const float CAM_RADIUS = 0.1f;            // size of the camera, for the furniture check
const float CAM_MAX_Y = 2.3f;             // stay under the ceiling (the lobby is 2.5 high)
const float CAM_MIN_Y = 0.3f;             // and above the floor

// old close camera (only used when NEW_THIRD_PERSON is false)
const float tpDist = 0.7f;                // how far behind the player it sits
const float TP_SIDE = 0.2f;               // how far to the side of the player it sits
const float waistY = 1.1f;
const float headY = 1.75f;
const float min_behind = 0.25f;
const float TP_PULL_STEP = 0.05f;         // how far it moves in per step when it is outside the room
const float TP_HEAD_MARGIN = 0.1f;        // extra room kept above the head


// =====================================================================================
//  5. OVERVIEW VIEWS (Top / Front / Side buttons)
// =====================================================================================
const float VIEW_TILT = 38.0f;
const float VIEW_FOV = 28.0f;
const float VIEW_MARGIN = 1.03f;
const float VIEW_SHIFT = 0.07f;
const glm::vec2 WALL_CUTS[2] = { glm::vec2(5.35f, 4.3f), glm::vec2(4.6f, 5.52f) };
const float CEILING_CUT = 0.3f;
const float LOW_WALL = 0.25f;
const float GROUND_SIZE = 40.0f;
const float GROUND_Y = -0.05f;
const glm::vec3 GROUND_TINT = glm::vec3(2.6f, 2.5f, 2.4f);
const float VIEW_PLAYER_TINT = 6.0f;
const float VIEW_FLASH_BOOST = 4.0f;
const float VIEW_FLASH_DOWN = 0.5f;
const float EMPTY_ROOM_HEIGHT = 3.0f;     // height used if a scene has no models


// =====================================================================================
//  6. COLLISION
// =====================================================================================
const float CELL_SIZE = 0.05f;            // each cell is 5 cm x 5 cm
const float BODY_BOTTOM = 0.15f;          // anything lower than this is stepped over
const float BODY_TOP = 1.8f;              // anything higher than this is above the head
const float PLAYER_RADIUS = 0.25f;        // size of the player's circle on the floor


// =====================================================================================
//  7. SCENES (room-wide settings; object placement stays in scene_lobby.h / scene_surgery.h)
// =====================================================================================
// ---- lobby (scene 0) ----
// the player can't walk past these (the walls minus about the player's width)
const float LOBBY_MIN_X = -5.7f, LOBBY_MAX_X = 5.7f;
const float LOBBY_MIN_Z = -4.3f, LOBBY_MAX_Z = 4.3f;
// the power is out, so the only light comes from the crashed screens.
// Each light sits a little in front of its screen, so it lights what the screen faces.
const std::vector<glm::vec3> LOBBY_POINT_LIGHTS = {
    glm::vec3( 5.46f, 1.54f, 0.55f),   // TV on the +X wall (screen faces -X)
    glm::vec3(-5.50f, 1.54f, 0.55f),   // TV on the -X wall (screen faces +X)
    glm::vec3(-2.31f, 1.38f, 1.78f),   // desk monitor, left
    glm::vec3( 0.14f, 1.38f, 0.58f),   // desk monitor, middle
    glm::vec3( 1.91f, 1.37f, 1.63f),   // desk monitor, right
    // the ceiling light panels (lobby_ceiling.obj), just under each one: a faint emergency glow
    glm::vec3(-2.1f, 2.3f, -1.2f), glm::vec3(2.7f, 2.3f, -1.2f), glm::vec3(0.3f, 2.3f, 1.2f),
    glm::vec3(-2.1f, 2.3f,  3.6f), glm::vec3(2.7f, 2.3f,  3.6f), glm::vec3(-4.5f, 2.3f, 3.6f),
    glm::vec3( 0.0f, 2.1f,  4.15f)     // the lit SURGERY sign over the surgery door (its level: SIGN_LIGHT_LEVEL)
};
// brightness of each light above, 0..1 (the screens full, the dead ceiling panels faint)
const std::vector<float> LOBBY_POINT_LIGHT_LEVELS = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.7f };
const glm::vec3 LOBBY_SPOT_POS = glm::vec3(-0.14f, 2.3f, 0.6f);     // shining down on the desk, just under the drop ceiling
const glm::vec3 LOBBY_SPOT_DIR = glm::vec3(0.0f, -1.0f, 0.0f);
const glm::vec3 LOBBY_PLAYER_START = glm::vec3(0.0f, 0.0f, 3.75f);  // back from the surgery room: just inside its door, behind the desk
const float     LOBBY_PLAYER_START_YAW = -90.0f;                    // facing into the room
const glm::vec3 LOBBY_GAME_START = glm::vec3(4.95f, 0.0f, -4.0f);   // the game begins at the front entrance...
const float     LOBBY_GAME_START_YAW = 135.0f;                      // ...looking in at the desk

// ---- surgery (scene 1) ----
const float SURGERY_MIN_X = -4.3f, SURGERY_MAX_X = 4.3f;
const float SURGERY_MIN_Z = -5.2f, SURGERY_MAX_Z = 5.2f;
// the four wall lamps
const std::vector<glm::vec3> SURGERY_POINT_LIGHTS = {
    glm::vec3(-4.6f, 3.1f, -1.86f), glm::vec3(-4.6f, 3.1f, 1.86f),
    glm::vec3( 4.6f, 3.1f, -1.86f), glm::vec3( 4.6f, 3.1f, 1.86f),
    // the ceiling light panels (surgery_ceiling.obj), just under each one
    glm::vec3(-3.36f, 3.2f, -2.44f), glm::vec3(-3.36f, 3.2f, 2.44f), glm::vec3(-0.92f, 3.2f, 0.0f),
    glm::vec3(-0.92f, 3.2f,  4.88f), glm::vec3( 1.52f, 3.2f, -2.44f), glm::vec3( 1.52f, 3.2f, 4.88f),
    glm::vec3( 3.96f, 3.2f,  0.0f),  glm::vec3( 3.96f, 3.2f, -4.88f)
};
const std::vector<float> SURGERY_POINT_LIGHT_LEVELS = { 1.0f, 1.0f, 1.0f, 1.0f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f, 0.2f };
const glm::vec3 SURGERY_SPOT_POS = glm::vec3(-1.5f, 2.8f, -3.62f);  // the surgical lamp over the table
const glm::vec3 SURGERY_SPOT_DIR = glm::vec3(0.0f, -1.0f, 0.0f);
const glm::vec3 SURGERY_PLAYER_START = glm::vec3(0.0f, 0.0f, 4.5f); // just inside the door, facing into the room (-z)
const float     SURGERY_PLAYER_START_YAW = -90.0f;
const float SURGERY_FLOOR_Y = 0.021f;     // height of the surgery floor tiles (the specimen grows up from here)


// =====================================================================================
//  8. LIGHTS
// =====================================================================================
const int MAX_POINT_LIGHTS = 16;          // must match MAX_POINT_LIGHTS in lighting.frag

// starting state of the light keys
const bool  START_LAMPS_ON = true;        // L
const float START_LIGHT_LEVEL = 1.0f;     // [ and ]
const int   START_SPOT_COLOR = 0;         // K
const bool  START_FLASHLIGHT_ON = true;   // F
const bool  START_SHADOWS_ON = true;      // O
const float LIGHT_LEVEL_STEP = 0.1f;      // [ and ] change the brightness by this much
const float LIGHT_LEVEL_MIN = 0.05f;      // [ stops below this
const float LIGHT_LEVEL_MAX = 1.45f;      // ] stops above this

// material (the models have no specular maps, so one value for all of them)
const float SHININESS = 32.0f;
const float SPECULAR_STRENGTH = 0.3f;

// the point lights of each scene: color, strength and how far they reach
glm::vec3 sceneLampColors[2] = {
    glm::vec3(0.35f, 0.55f, 1.0f),  // 0 lobby: the blue glow of the crashed TV and monitor screens
    glm::vec3(0.9f, 1.0f, 1.2f)     // 1 surgery: cold blue-grey wall lamps
};
float sceneLampStrength[2] = { 1.2f, 0.5f };
// fall-off with distance (LearnOpenGL table): the screens only light what is in front of them
// (7 units row), the surgery wall lamps reach further (13 units row)
float sceneLampLinear[2]    = { 0.7f, 0.35f };
float sceneLampQuadratic[2] = { 1.8f, 0.44f };
const float LAMP_AMBIENT = 0.01f;         // ambient part of each lamp, times its color
const float LAMP_SPECULAR = 0.4f;         // specular part, times its color and strength

// directional light: faint, cold moonlight through the window on the +X wall
const glm::vec3 MOON_DIRECTION = glm::vec3(-1.0f, -0.6f, -0.2f);
const glm::vec3 MOON_AMBIENT   = glm::vec3(0.01f, 0.01f, 0.015f);
const glm::vec3 MOON_DIFFUSE   = glm::vec3(0.10f, 0.12f, 0.18f);
const glm::vec3 MOON_SPECULAR  = glm::vec3(0.05f, 0.05f, 0.07f);
const glm::vec3 LIGHTNING_COLOR = glm::vec3(0.9f, 0.95f, 1.2f);   // the lightning flash added on top
const float LIGHTNING_AMBIENT = 0.15f;
const float LIGHTNING_SPECULAR = 0.5f;

// spotlight colors the K key cycles through
const int NUM_SPOT_COLORS = 4;
glm::vec3 spotColors[NUM_SPOT_COLORS] = {
    glm::vec3(1.0f, 0.97f, 0.9f),   // harsh cool white (surgical lamp)
    glm::vec3(1.0f, 0.15f, 0.1f),   // red
    glm::vec3(0.4f, 1.0f, 0.4f),    // sickly green
    glm::vec3(0.4f, 0.6f, 1.0f)     // cold blue
};
// cone of each scene's spotlight: full brightness inside the inner angle, faded out by the outer one.
// The lobby's stays narrow so it lights the desk middle and not the note on the counter.
float sceneSpotInner[2] = { 18.0f, 22.0f };
float sceneSpotOuter[2] = { 25.0f, 32.0f };
float sceneSpotStrength[2] = { 1.0f, 1.8f };   // lobby desk lamp, surgical lamp (a strong operating light)
const float SPOT_DEAD_LEVEL = 0.15f;      // the surgical lamp when it's off: its lenses are still this bright
const float SPOT_BLINK_LEVEL = 0.25f;     // the surgical lamp between its blinks

// lobby: the lit SURGERY sign and the TV hint
const float SIGN_FLICKER_EVERY = 6.0f;     // the lit SURGERY sign: about this often (seconds) it may sputter...
const float SIGN_FLICKER_TIME = 0.7f;      // ...for this long...
const float SIGN_FLICKER_RATE = 14.0f;     // ...switching on and off this many times a second...
const float SIGN_DIM_LEVEL = 0.15f;        // ...down to this much of its glow
const float SIGN_LIGHT_LEVEL = 0.7f;       // the light the sign casts on the door below it (0..1, like the lamps)
const float HINT_FIRST = 4.0f;             // "What's the TV saying?": seconds into the lobby before it first shows...
const float HINT_REPEAT = 20.0f;           // ...and again this often, until the TV has been used

// surgery blackout (blackout.h). times are in seconds after the wristband close-up ends
const float BLACKOUT_ROOM_DIE = 0.6f;      // the room lights flicker and are dead by now
const float BLACKOUT_FLASH_DIE = 1.6f;     // then the flashlight flickers and is dead by now
const float BLACKOUT_MESSAGE_AT = 2.4f;    // "Oh No! I need some light." (the panel starts glowing here too)
const float BLACKOUT_LAMP_AT = 2.8f;       // the surgical lamp starts flickering and buzzing
const float BLACKOUT_FLICKER_RATE = 14.0f; // how many times a second the dying lights flicker
const float BLACKOUT_ROOM_OFF = 0.5f;      // how much of the time the room lights are off while they die (0..1)
const float BLACKOUT_FLASH_OFF = 0.55f;    // same for the flashlight
const float BLACKOUT_LAMP_RATE = 9.0f;     // how many times a second the surgical lamp flickers
const float BLACKOUT_LAMP_ON = 0.45f;      // how much of the time it's on (0..1)
const float BLACKOUT_LAMP_MIN = 0.6f;      // when it's on, its brightness is random between this and 1
// the power coming back (the panel)
const float BLACKOUT_PANEL_DELAY = 0.5f;   // seconds into the panel close-up before the power comes back
const float BLACKOUT_RESTORE_TIME = 0.8f;  // the room lights flicker for this long before staying on
const float BLACKOUT_RESTORE_OFF = 0.4f;   // how much of that time they're dim (0..1)
const float BLACKOUT_RESTORE_DIM = 0.1f;   // how bright they are when dim
// the panel used when there's no blackout
const float PANEL_OFF_AT = 0.15f;          // seconds into its animation the lights go off...
const float PANEL_ON_AT = 1.3f;            // ...and when they come back on
// about 70% strength at the table, 1.8 units below the lamp (LearnOpenGL table, 32 units row)
const float SPOT_LINEAR = 0.14f;
const float SPOT_QUADRATIC = 0.07f;

// event light: small point light for game events (LearnOpenGL table, 7 units row)
const float EVENT_LINEAR = 0.7f;
const float EVENT_QUADRATIC = 1.8f;
const float EVENT_SPECULAR = 0.3f;

// flashlight: a warm white torch beam from the camera
const glm::vec3 FLASH_COLOR = glm::vec3(1.0f, 0.95f, 0.8f);
const float FLASH_STRENGTH = 1.2f;
const float FLASH_DROP = 0.1f;            // starts this far below the camera, like a torch held at the chest
const float FLASH_INNER_DEG = 12.0f;      // bright center
const float FLASH_OUTER_DEG = 20.0f;      // soft edge of the beam
const float FLASH_SPECULAR = 0.5f;
// reaches across a room (LearnOpenGL table, 50 units row); the darkness still swallows far things
const float FLASH_LINEAR = 0.09f;
const float FLASH_QUADRATIC = 0.032f;

// darkness around the player: things fade into black the farther they are.
// 0 = no darkness; bigger = it closes in more.
const float FOG_DENSITY = 0.10f;
const glm::vec3 FOG_COLOR = glm::vec3(0.005f, 0.005f, 0.008f);   // almost black; also the background color


// =====================================================================================
//  9. SHADOWS (the spotlight only)
// =====================================================================================
const int   SHADOW_SIZE = 2048;           // shadow map width and height in pixels (bigger = sharper shadows)
const int   SHADOW_UNIT = 10;             // texture unit for the shadow map. mesh.h uses units 0, 1, 2... for
                                          // each model's own textures, so a high unit is never overwritten
// a bit wider than the spotlight's outer cone (2 x 32 = 64 degrees)
const float SHADOW_FOV_DEG = 70.0f;
const float SHADOW_NEAR = 0.1f;
const float SHADOW_FAR = 8.0f;
// bias: a small offset so a surface doesn't shadow itself (stripy "shadow acne")
const float SHADOW_BIAS = 0.0005f;        // grows on surfaces at a steep angle to the light
const float SHADOW_MIN_BIAS = 0.0001f;


// =====================================================================================
//  10. SCREEN EFFECTS (lighting.frag)
// =====================================================================================
const float BASE_VIGNETTE = 0.3f;         // the screen edges are always a bit darker
const float BASE_GRAIN = 0.015f;          // always a little film grain
const float VIGNETTE_START = 0.35f;       // how far from the center (0..1) the edges start to darken
const float GRAIN_FPS = 24.0f;            // the grain changes this many times a second, like old CCTV footage
const float RED_KEEP = 4.0f;              // grey colors: how strongly red things (blood) keep their color

// glow on the object you can press E on
const glm::vec3 HIGHLIGHT_COLOR = glm::vec3(1.0f, 0.9f, 0.65f);
const float HIGHLIGHT_BASE = 0.12f;       // faint glow all over
const float HIGHLIGHT_RIM = 0.8f;         // strong glow at the outline
const float HIGHLIGHT_PULSE_MIN = 0.55f;  // the glow pulses between MIN - AMOUNT and MIN + AMOUNT
const float HIGHLIGHT_PULSE_AMOUNT = 0.25f;
const float HIGHLIGHT_PULSE_SPEED = 5.0f;


// =====================================================================================
//  11. HORROR MODE (H)
// =====================================================================================
const float HORROR_FADE_IN = 2.0f;        // seconds for the red and the darkness to creep in

// whole-room flicker: hold a random brightness for a short random time
const float FLICKER_BLACKOUT_CHANCE = 0.15f;   // chance of an almost-blackout
const float FLICKER_BLACKOUT_MAX = 0.1f;       // blackout brightness 0..this
const float FLICKER_MIN = 0.6f, FLICKER_MAX = 1.0f;          // normal unsteady brightness
const float FLICKER_HOLD_MIN = 0.03f, FLICKER_HOLD_MAX = 0.3f;   // seconds each brightness is held

// each lamp flickers on its own
const float LAMP_FLICKER_MIN = 0.5f, LAMP_FLICKER_MAX = 1.0f;
const float LAMP_HOLD_MIN = 0.03f, LAMP_HOLD_MAX = 0.4f;
// when horror starts the lamps go out one after another: lamp i is dark from
// LAMP_OUT_FIRST + LAMP_OUT_GAP * i seconds, for LAMP_OUT_TIME seconds
const float LAMP_OUT_FIRST = 0.5f;
const float LAMP_OUT_GAP = 0.6f;
const float LAMP_OUT_TIME = 0.8f;

// lightning through the window
const float LIGHTNING_FIRST_MIN = 3.0f, LIGHTNING_FIRST_MAX = 6.0f;    // the first flash comes soon, so it's seen
const float LIGHTNING_EVERY_MIN = 10.0f, LIGHTNING_EVERY_MAX = 25.0f;  // then every 10-25 seconds
const float LIGHTNING_DARK = 0.15f;       // the lamps drop to this right after a flash...
const float LIGHTNING_DARK_FROM = 0.6f, LIGHTNING_DARK_TO = 1.6f;   // ...between these seconds after it
// the flash itself: bright, a short dark gap, a second flash that fades out
const float BOLT1_END = 0.08f;
const float BOLT_GAP_END = 0.18f;
const float BOLT2_END = 0.6f;
const float BOLT2_STRENGTH = 0.8f;

// flashlight dying
const float FLASH_WOBBLE = 0.1f;          // unsteady beam: 1 - this .. 1
const float FLASH_WOBBLE_SPEED1 = 37.0f, FLASH_WOBBLE_SPEED2 = 13.0f;
const float FLASH_DIE_FIRST_MIN = 5.0f, FLASH_DIE_FIRST_MAX = 9.0f;
const float FLASH_DIE_EVERY_MIN = 6.0f, FLASH_DIE_EVERY_MAX = 14.0f;
const float FLASH_STUTTER_TIME = 0.4f;    // stutters on and off...
const float FLASH_STUTTER_BLINK = 0.1f;   // ...once per this many seconds
const float FLASH_STUTTER_LEVEL = 0.2f;
const float FLASH_DEAD_END = 1.4f;        // then dead until this many seconds
const float FLASH_WEAK_END = 1.6f;        // then weakly back on until this many seconds
const float FLASH_WEAK_LEVEL = 0.5f;

// lobby TVs: the error screen keeps cutting to a red "PATIENT 7 IS AWAKE"
const float TV_GLITCH_FIRST = 1.0f;       // seconds into horror before the first cut
const float TV_NORMAL_MIN = 0.6f, TV_NORMAL_MAX = 2.5f;    // seconds the error screen stays between cuts
const float TV_HORROR_MIN = 0.15f, TV_HORROR_MAX = 0.8f;   // seconds each cut lasts

// colors and darkness
const glm::vec3 HORROR_COLOR = glm::vec3(1.0f, 0.35f, 0.3f);   // every lamp turns this dim blood red
const float HORROR_EXTRA_FOG = 0.08f;     // added to the darkness
const float HORROR_DESATURATE = 0.75f;    // colors drain to grey (blood stays red)
const float HORROR_EXTRA_GRAIN = 0.035f;

// heartbeat on the screen edges (70 beats per minute, "lub-dub")
const float HEARTBEAT = 0.857f;           // seconds per heartbeat
const float BEAT_WIDTH = 0.06f;           // how short each beat is
const float DUB_DELAY = 0.25f;            // the second beat comes this far into the cycle
const float DUB_STRENGTH = 0.6f;
const float HORROR_VIGNETTE = 0.35f;      // extra dark edges
const float HEARTBEAT_VIGNETTE = 0.2f;    // more on each beat
const glm::vec3 HORROR_VIGNETTE_COLOR = glm::vec3(0.12f, 0.0f, 0.0f);   // dark red

// the surgical lamp's light swings slowly
const float SPOT_SWAY_X = 0.25f, SPOT_SWAY_X_SPEED = 0.8f;
const float SPOT_SWAY_Z = 0.15f, SPOT_SWAY_Z_SPEED = 0.6f;

// camera shake
const float JOLT_FIRST_MIN = 1.0f, JOLT_FIRST_MAX = 3.0f;
const float JOLT_EVERY_MIN = 3.0f, JOLT_EVERY_MAX = 6.0f;
const float JOLT_CALM_TIME = 0.3f;        // seconds for a jolt to die away
const float SHAKE_X1 = 0.012f, SHAKE_X1_SPEED = 23.0f;   // constant shake: two waves added together
const float SHAKE_X2 = 0.006f, SHAKE_X2_SPEED = 41.0f;
const float SHAKE_Y  = 0.010f, SHAKE_Y_SPEED  = 29.0f;
const float JOLT_X = 0.05f, JOLT_X_SPEED = 60.0f;        // the jolt's bigger shake
const float JOLT_Y = 0.04f, JOLT_Y_SPEED = 53.0f;
const float NERVOUS_BREATH = 0.015f;      // nervous breathing: slow rise and fall...
const float NERVOUS_BREATH_PERIOD = 4.0f;
const float NERVOUS_SWAY = 0.006f;        // ...with a slight sway
const float NERVOUS_SWAY_PERIOD = 8.0f;


// =====================================================================================
//  12. INTERACTIONS (E)
// =====================================================================================
// defaults for every interactable (the scene files change them per object)
const float INTERACT_DEFAULT_RANGE = 2.0f;       // max distance from the player to trigger
const float INTERACT_DEFAULT_ANGLE = 30.0f;      // max angle (degrees) between where the player looks and the object
const float INTERACT_DEFAULT_DURATION = 3.0f;    // seconds the interaction lasts
const float INTERACT_DEFAULT_ATTRACT = 4.0f;     // seconds between attract blinks
const float INTERACT_DEFAULT_OPEN_ANGLE = -100.0f;
const float INTERACT_DEFAULT_KNOCK_LIFT = 0.25f;

const float FLY_TIME = 0.8f;              // seconds for the camera to fly to the object, and back
const float SWING_HOLD = 1.6f;            // swinging doors (the glass cabinet): bigger = they stay open longer

// door timeline, seconds after E: a still door in the dark, the latch clicks, a slow creak while it
// swings away, then the camera moves through into darkness
const float DOOR_DARK   = FLY_TIME + 0.6f;    // the room around the door has faded to black
const float DOOR_SOUND  = DOOR_DARK + 0.6f;   // short pause, then latch + creak, door starts moving
const float DOOR_OPENED = DOOR_SOUND + 2.0f;  // door fully open
const float DOOR_BLACK  = DOOR_OPENED + 1.2f; // camera is through the doorway, screen black
const float FADE_IN     = 0.5f;               // seconds for the screen to come back afterwards
const float DOOR_CREEP = 0.4f;                // the camera creeps this far toward the door while it opens
const float DOOR_PAST = 1.0f;                 // and ends this far past the door
const float DOOR_FADE_DELAY = 0.4f;           // the screen starts going black this long after the door is open
// locked door: the same start, a rattle instead of opening, then back to normal
const float LOCK_RATTLE = DOOR_DARK + 1.0f;
const float LOCK_LIGHT  = LOCK_RATTLE + 0.6f;
const float LOCK_END    = LOCK_LIGHT + FLY_TIME;
const float RATTLE_ANGLE = 2.0f;              // degrees
const float RATTLE_SPEED = 30.0f;

// pickups (keys): rise a little while turning once
const float PICKUP_RISE = 0.25f;
// things that drop out (the torn note from the vending machine, the key from the drawer)
const float DROP_AT = 0.4f;                   // part of the animation after which it falls out
const float DROP_FALL_TIME = 0.45f;           // seconds to hit the floor
const float DROP_LOOK_TIME = 0.6f;            // seconds for the camera to turn down to it
// things lifted up to the camera (the wristband) get a soft light from the viewer while held
const glm::vec3 PICKUP_LIGHT_COLOR = glm::vec3(1.0f, 0.95f, 0.85f);
const float PICKUP_LIGHT_STRENGTH = 1.2f;

// flashes and attract blinks: the event light in front of the object
const float EVENT_LIGHT_OFFSET = 0.7f;        // how far in front of the object (toward its camera)
const float EVENT_LIGHT_STRENGTH = 0.6f;
const float BLINK1_END = 0.1f;                // attract: first blink 0..this,
const float BLINK2_START = 0.2f, BLINK2_END = 0.45f;   // second blink

// knocked-over objects (the wet floor sign)
const float KNOCK_TIME = 0.9f;                // seconds to fall over, including the little bounce
const float KNOCK_FALL_TIME = 0.6f;           // falling part
const float KNOCK_BOUNCE = 0.08f;             // size of the bounce

// automatic moves
const float AUTO_SEE_HEIGHT = 0.5f;           // "is the player looking at it" aims this high above the object
const float REBUILD_MOVE = 0.3f;              // collision is rebuilt only when something moved farther than this

// the finale (game over)
const float LEAP_TIME = 0.45f;                // the object flies onto the camera
const float BLACK_TIME = 1.5f;                // then black
const float ZOMBIE_FADE = 2.5f;               // then the zombie fades in from the dark
const float LEAP_GROW = 0.6f;                 // the object grows this much while it leaps
const float LEAP_TURN = 0.6f;                 // part of the leap it takes to turn over
const float LEAP_SCREEN_FADE = 0.85f;         // part of the leap after which the screen goes black
const float SPECIMEN_MIDDLE = 13.0f;          // the model's middle is this far above its origin (model units)
const float LEAP_FACE_GAP = 0.15f;            // stops this far in front of the camera
const float ZOMBIE_ZOOM_TIME = 8.0f;          // seconds for the camera to close in on the zombie
const float ZOMBIE_CAM_START = 2.8f;          // camera distance behind the zombie at first...
const float ZOMBIE_CAM_CLOSER = 0.9f;         // ...minus this at the end
const float ZOMBIE_CAM_HEIGHT = 1.35f;
const float ZOMBIE_LOOK_HEIGHT = 1.2f;
const float ZOMBIE_WORLD_FADE = 0.6f;         // how dark the room around it gets
const glm::vec3 ZOMBIE_LIGHT_OFFSET = glm::vec3(0.0f, 2.0f, 0.0f);   // red light above it...
const float ZOMBIE_LIGHT_FORWARD = 0.8f;      // ...and this far toward the camera
const glm::vec3 ZOMBIE_LIGHT_COLOR = glm::vec3(1.0f, 0.1f, 0.06f);
const float ZOMBIE_LIGHT_STRENGTH = 2.5f;
const float ZOMBIE_MODEL_TURN = 270.0f;      // the zombie model faces +z, this turns it to face back at the camera


// =====================================================================================
//  13. ON-SCREEN UI
// =====================================================================================
// the controls button (top-right corner)
const float BUTTON_HEIGHT = 0.07f;        // part of the window height
const float BUTTON_GAP = 0.2f;            // space around the button, times its height
const glm::vec3 BUTTON_ACTIVE_COLOR = glm::vec3(0.75f, 0.05f, 0.05f);   // the button while the list is open
const float BUTTON_ACTIVE_MIX = 0.5f;
const float BUTTON_ACTIVE_ALPHA = 0.95f;

// controls list (C): a "C CONTROLS" button in the top-right corner, the list under it
const bool  START_SHOW_CONTROLS = false;  // true = the list is open when the game starts
const float CONTROLS_HEIGHT = 0.5f;       // height of the list, part of the window height

// messages ("It's locked. I need a key." ...). Positions are screen units, -1 (bottom) .. 1 (top)
const float MESSAGE_TIME = 2.5f;          // how long a message stays
const float MESSAGE_FADE = 0.5f;          // it fades out during the last this many seconds
const float MESSAGE_Y = -0.85f, MESSAGE_H = 0.16f;
const float PROMPT_FADE = 0.2f;           // "PRESS E TO INTERACT" fades in / out in this many seconds
const float PROMPT_Y = -0.62f, PROMPT_H = 0.1f;
const float GAME_OVER_DELAY = 1.0f;       // GAME OVER starts fading in this long after the zombie shows
const float GAME_OVER_FADE = 1.5f;
const float GAME_OVER_Y = -0.85f, GAME_OVER_H = 0.45f;


// =====================================================================================
//  14. SOUNDS (the ones not set per object in the scene files)
// =====================================================================================
const char* const SOUND_HORROR_ON     = "sounds/horror_on.wav";
const char* const SOUND_DOOR_LOCKED   = "sounds/door_locked.wav";
const char* const SOUND_PLAYER_HURT   = "sounds/player_hurt.wav";     // the specimen hits the player's face
const char* const SOUND_ZOMBIE_ROAR   = "sounds/zombie_roar.wav";     // game over: the player has turned
const char* const SOUND_SIGN_FALL     = "sounds/sign_fall.wav";
const char* const SOUND_POWER_DOWN    = "sounds/power_down.wav";      // surgery blackout: the room lights die
const char* const SOUND_FLASH_DIE     = "sounds/flashlight_die.wav";  // then the flashlight loses power
const char* const SOUND_POWER_UP      = "sounds/power_up.wav";        // the panel is flicked: the power comes back
const char* const SOUND_LIGHTS_ON     = "sounds/lights_on.wav";       // ...and the room's lights flicker on
const char* const SOUND_FLASH_CLICK   = "sounds/flashlight_click.wav"; // F turns the flashlight on or off
const char* const SOUND_DOOR_UNLOCK   = "sounds/door_unlock.wav";     // the key turns in the lock, before the door opens
const char* const SOUND_FOOTSTEPS[4]  = { "sounds/footstep1.wav", "sounds/footstep2.wav", "sounds/footstep3.wav", "sounds/footstep4.wav" };
// looping in the background
const char* const SOUND_AMBIENCE[2]   = { "sounds/amb_lobby.wav", "sounds/amb_surgery.wav" };   // per scene
const char* const SOUND_HORROR_LOOP   = "sounds/horror_creak.wav";    // objects creaking and squeaking while horror is on
const char* const SOUND_GAMEOVER_LOOP = "sounds/gameover.wav";        // after GAME OVER: a creepy music box over a horror drone
const float SOUND_VOLUME = 0.8f;      // master volume of every sound, 0..1
