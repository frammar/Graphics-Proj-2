# M2 code guide: lights, shadows, horror, shaders, config

How to use this: read section 1 first, then each file with the code open next to it. "L42" means line 42 of that file. Section 8 has likely questions with short answers.

**Contents**
1. The big picture
2. config.h
3. lights.h
4. shadows.h
5. The lighting shaders
6. The other shaders
7. horror.h
8. Questions you may be asked
9. One-page summary

---

## 1. The big picture

**C++ runs on the CPU and decides the values. Shaders run on the GPU and use them to color the screen.**

A value gets from one to the other through a **uniform**: a shader variable that C++ sets. For example, `s.setFloat("fogDensity", 0.1f)` in C++ fills `uniform float fogDensity` in the shader.

| File | Its job in one sentence |
|---|---|
| `config.h` | Holds the fixed settings (colors, speeds, angles) |
| `lights.h` | Sends all light and screen-effect values to the shader |
| `shadows.h` | Creates the shadow map and prepares the shadow pass |
| `horror.h` | Changes the light variables over time, moves objects, shakes the camera |
| `lighting.vert` | Works out where each vertex goes |
| `lighting.frag` | Works out the final color of each pixel |

### What happens every frame (main.cpp)

1. `updateHorror(...)` changes the effect variables, such as `flicker` and `lightning`.
2. **Pass 1:** the scene is drawn from the lamp's point of view into the shadow map.
3. **Pass 2:** the scene is drawn normally. Before drawing, these run in order:
   - `setLights`
   - `setFlashlight`
   - `setScreenEffects`
   - `useShadowMap`
4. The UI is drawn on top.

`updateHorror` runs before pass 1 because it swings the lamp. The shadows and the light must use the same direction.

### Words you need

| Word | Meaning |
|---|---|
| **Vertex** | A corner of a triangle |
| **Fragment** | A pixel that is about to be drawn |
| **Normal** | The direction a surface faces |
| **Texture** | An image wrapped on a model |
| **dt (deltaTime)** | Seconds since the last frame. Using it makes things run at the same speed on any computer |
| **Dot product** | For two directions of length 1, it's the cos of the angle between them: 1 = same direction, 0 = at 90°, below 0 = facing away |
| **mix(a, b, t)** | Blends: t = 0 gives a, t = 1 gives b |
| **clamp(x, 0, 1)** | Keeps x between 0 and 1 |

---

## 2. config.h

This file has **no logic**, only named values. The point is to change a number in one place without searching the code.

- `#pragma once` (L1): include this file only once, even if many files ask for it.
- `const` means the value can't change while the game runs.
- `glm::vec3(r, g, b)` holds three numbers. For colors these are red, green and blue. Values above 1 are allowed and mean a brighter light.
- `glad` must be included before `GLFW` (L6–7), because glad loads the OpenGL functions.

### The sections

| # | Section | What's in it |
|---|---|---|
| 1 | Window | Size, title, OpenGL 4.3, vsync, field of view |
| 2 | Controls | Which key does what |
| 3 | Player | Speed, eye height, body bob |
| 4 | Third-person camera | Shoulder distance, glide speeds |
| 5 | Overview views | Top, Front and Side cameras |
| 6 | Collision | Grid cell size, player radius |
| 7 | Scenes | Room limits, light positions, start points |
| 8 | Lights | Colors, strengths, angles, fog |
| 9 | Shadows | Map size, lamp camera, bias |
| 10 | Screen effects | Vignette, grain, glow on usable objects |
| 11 | Horror | All timings and strengths |
| 12 | Interactions | Door timeline, pickups, the ending |
| 13 | UI | Buttons and messages |
| 14 | Sounds | File names and volume |

### Lines worth knowing

- **`MAX_POINT_LIGHTS = 16` (L169):** the most point lights a scene can have. The shader has the same number, and the two must match. Each scene currently uses 12.
- **`sceneLampColors[2]` (L186):** one entry per scene. Index 0 is the lobby (blue screen glow) and 1 is the surgery room (cold blue-white).
- **`LOBBY_POINT_LIGHT_LEVELS` (L141):** the brightness of each lamp, 0 to 1. The screens are 1.0 and the ceiling panels are a faint 0.2.
- **`..._LINEAR` and `..._QUADRATIC`:** how quickly a light fades with distance. Bigger means it fades sooner. The values come from the table on LearnOpenGL.
- **`FOG_DENSITY = 0.10` (L272):** how fast things fade to black.
- **`SHADOW_FOV_DEG = 70` (L280):** must be wider than the spotlight's full cone, which is 2 × 32 = 64°. Otherwise the edge of the light would have no shadows.

---

## 3. lights.h

### The variables (L10–40)

**Changed by keys:**

| Variable | Key | Meaning |
|---|---|---|
| `lampsOn` | L | Lamps on or off |
| `lightLevel` | [ and ] | Lamp brightness |
| `spotColorIndex` | K | Which spotlight color is used |
| `flashlightOn` | F | Flashlight on or off |

**Changed by effects.** Their starting values mean "no effect". Multiplying by 1 or adding 0 changes nothing.

| Variable | No effect | Used for |
|---|---|---|
| `flicker` | 1 | Multiplies the spotlight and glowing textures |
| `lampFlicker[i]` | 1 | Multiplies lamp number i (set to 1 in `initHorror`) |
| `colorShift` | (1,1,1) | Multiplies light color; horror makes it red |
| `extraFog` | 0 | Added to the fog |
| `spotDirOffset` | (0,0,0) | Added to the lamp's direction, so it swings |
| `lightning` | 0 | Strength of the lightning flash |
| `flashFlicker` | 1 | Multiplies the flashlight |
| `roomPower`, `flashPower`, `spotLevel` | 1 | The surgery blackout, set in other files |

This is the main design idea: **horror.h never touches the shader. It only changes these variables, and `setLights` sends them.**

### setLights (L42–105)

It's called every frame before drawing.

**Material and fog (L44–54)**
- `viewPos` is the camera position. The shader needs it for shiny highlights.
- `shininess` sets how small and sharp a highlight is. `specularStrength` sets how strong it is.
- Fog is measured from `playerPos`. In the overview views it's 0, so the whole room shows.

**Moonlight, the directional light (L56–60)**
- It has a direction but no position, because the moon is so far away that its rays are parallel.
- `flash = LIGHTNING_COLOR * lightning` is black most of the time. During lightning it's added on top of the moonlight.

**Lamps, the point lights (L62–84)**
- L62: the base color is scene color × horror color × key brightness × room power.
- L63: if the lamps are off, the color becomes black. A black light adds nothing.
- L66–68: count the lamps, but never go over the shader's array size.
- L71: builds the uniform's name as text, such as `"pointLights[3]"`, so the loop can fill the array.
- L72: reads this lamp's own level. `a ? b : c` means "if a then b, else c". If no level is set, it uses 1.
- L73: the final lamp color, including its own flicker.
- L76–78: the same color is sent as three parts:
  - **ambient**: a little light everywhere
  - **diffuse**: the main light
  - **specular**: the shiny spot
- L80–82: the fade-with-distance numbers.
- L84: tells the shader how many lamps are really used.

**Spotlight (L86–96)**
- It has a position, a direction and two angles.
- It's at full brightness inside the **inner** angle (`cutOff`) and fades to nothing at the **outer** angle (`outerCutOff`).
- L88–89: `radians` converts degrees, because `cos` needs radians. We send the **cos** of the angle because the shader gets a cos from its dot product, so it can compare them directly.
- L90: multiplies every effect into the color.

**Event light (L98–104)**
- One extra point light for effects, such as the monitor flash or the red light on the zombie. At strength 0 it's off.

### setFlashlight (L107–127)

- It's a second spotlight that starts at the camera and points where the camera looks.
- L110–111: it's brighter in the overview views, so you can see it from far away.
- L116: starts 0.1 below the eyes, like a torch held at the chest.
- L126: `flashlightOnThis = 1` means "light this object". main.cpp sets it to 0 while drawing the player, so the torch doesn't light his back.

### setScreenEffects (L129–146)

Sends the values for the vignette, grey colors, grain and the glow on usable objects. `screenSize` and `time` are needed to know where a pixel is on screen and to change the grain.

---

## 4. shadows.h

### The idea

**If the lamp can't see a point, that point is in shadow.**

1. **Pass 1:** draw the scene from the lamp. Don't save colors, only the distance to the closest surface (the **depth**). This image is the **shadow map**.
2. **Pass 2:** for each pixel, ask "is this point farther from the lamp than what the shadow map saved?" If yes, something is in front of it, so it's in shadow.

Only the spotlight casts shadows.

### initShadowMap (L18–41), runs once

- L20–21: create a texture and select it.
- L22–23: make it 2048 × 2048 and store **depth** instead of color. `NULL` means it starts empty.
- L24–25: `GL_NEAREST` reads the exact stored value, with no blending between pixels.
- L27–30: outside the map, return 1.0, the farthest depth. So anything outside the lamp's view counts as lit.
- L32–34: create a **framebuffer** (a place to draw that isn't the window) and attach the texture as its depth.
- L36–37: this framebuffer has no color, so don't draw or read any.
- L38–39: print an error if something is missing.
- L40: go back to the window (framebuffer 0).

### spotLightSpace (L43–56)

Treats the lamp as a camera and returns its matrix.

- L46: the direction, including the horror swing.
- L48–51: `lookAt` needs an "up" direction that isn't parallel to the view direction. The lamp points straight down, so (0,1,0) would fail. We use z instead.
- L53: a **perspective** projection, because a spotlight spreads out from one point. `1.0f` is the width/height ratio, since the map is square. It sees from 0.1 to 8 units.
- L55: `projection * view` turns a world position into the lamp's view.

### beginShadowPass and endShadowPass (L58–71)

- **Begin:** set the drawing size to the map size, draw into our framebuffer, clear the old depth, and use the simple shadow shader.
- **End:** go back to the window and its size.

### useShadowMap (L73–83)

- Puts the shadow map in texture slot 10 and tells the shader to look there. The models use the first slots (0, 1, ...), so they never replace it.
- L77: goes back to slot 0, so later texture calls don't affect slot 10.
- Also sends the lamp's matrix, the on/off switch (O key) and the bias.

---

## 5. The lighting shaders

### lighting.vert, runs once per vertex

- L2–4: the input from the model: position, normal and texture position.
- L6–9: `out` values go to the fragment shader. OpenGL blends them smoothly across the triangle.
- L18: `FragPos` = the vertex in the world. The `model` matrix moves, turns and scales the object.
- L20: the **normal matrix**. If an object is stretched unevenly, using `model` on the normals would tilt them wrongly. `transpose(inverse(model))` fixes that. `mat3` removes the movement part, because a direction has no position.
- L22: the same point as the lamp sees it, for shadows.
- L23: the final screen position. Read it right to left: world → camera (`view`) → screen (`projection`).

### lighting.frag, runs once per pixel

**Set-up (L4–90):** the inputs, the light structs and the uniforms from C++. The struct names must match the names used in `setLights`.

**main(), step by step**

1. **Cut away walls (L99–105).** Used by the Front, Side and Top views so you can see into the room. `discard` means "don't draw this pixel". In normal play `cutPoint` is 1000, so nothing is cut. *(A teammate's part.)*

2. **Read the texture (L107–111).** `texture()` gets the color at this spot. Almost invisible pixels are skipped, such as the empty area around a blood splat. Glass uses a smaller limit so it stays visible.

3. **Grey, except blood (L113–116).**
   - `gray` is the brightness. The eye sees green best, so green counts most (0.587).
   - `redness` is how much more red there is than green or blue.
   - The color moves toward grey, but less for red things.

4. **Directions (L118–122).**
   - `norm` is the surface direction and `viewDir` points to the camera.
   - If the surface faces away from us, flip the normal. This lights the back of thin things like curtains.

5. **Add all the lights (L124–130).** Light adds up, so we use `+=`: moon + lamps + spotlight + flashlight + event light.

6. **Glowing parts (L133–134).** Screens and lamp rings have a glow texture. It's added after the lighting, so it shows in the dark.

7. **Fog (L136–138).**
   - Formula: `fog = e^(-(distance × density)²)`
   - 1 means fully visible and 0 means black.
   - At normal density 0.10: 78% visible at 5 units, 37% at 10 units.

8. **Glow on usable objects (L141–142).** `rim` is strong at the edges of an object, where the surface turns away from the camera. It's added after the fog, so it shows from far away.

9. **Vignette, dark edges (L144–147).**
   - `uv` is the position on screen from 0 to 1.
   - `edge` is 0 in the middle and about 1 in the corners. The distance to a corner is 0.707, and × 1.414 makes it 1.
   - `smoothstep` gives a soft start instead of a hard line.

10. **Grain, film noise (L150–152).**
    - `fract(sin(...) * 43758.5453)` is a common trick to make a random-looking number, because shaders have no random function.
    - `floor(time * grainFps)` changes it 24 times a second.
    - `noise - 0.5` makes some pixels brighter and some darker.

11. **Output (L154).** `tint` colors or darkens the object, for example during fades. Alpha is 1 (solid), except for glass.

### The light functions: Phong lighting

**Phong = ambient + diffuse + specular.** All three functions share these lines:

```glsl
vec3 lightDir = normalize(light.position - fragPos);          // from the point to the light
float diff = max(dot(normal, lightDir), 0.0);                 // facing the light = bright
vec3 reflectDir = reflect(-lightDir, normal);                 // light bouncing off the surface
float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);  // bounce reaches the camera = shiny spot
```

- `max(..., 0.0)` stops negative light when the surface faces away.
- `pow(..., shininess)` makes the spot small. A higher shininess gives a smaller, sharper spot.
- Specular isn't multiplied by the texture color, so highlights have the light's color.

**CalcDirLight (L157):** only Phong. It uses `-light.direction` because it needs the direction *toward* the light. It doesn't fade with distance.

**CalcPointLight (L170):** Phong, plus fading with distance:

```
attenuation = 1 / (constant + linear × d + quadratic × d²)
```

Example: a lobby screen (0.7 and 1.8) has 29% strength at 1 unit and 10% at 2 units.

**CalcSpotLight (L186):** a point light, plus the cone:
- `theta` (L196) is the cos of the angle between the cone's center and this point.
- `intensity` (L198) is 1 inside the inner angle, 0 outside the outer angle, and blends in between.
- A **bigger angle has a smaller cos**. That's why `cutOff` (inner) is a bigger number than `outerCutOff`.
- L207: the shadow removes diffuse and specular.

### CalcShadow (L210–238)

Returns 0 (lit) to 1 (fully in shadow).

- L212: shadows are off, so return 0.
- L215: divide by `w`. OpenGL does this by itself for the screen position, but here we must do it ourselves.
- L216: change from −1..1 to 0..1, because textures use 0..1. Now `proj.xy` is where to look in the map, and `proj.z` is this point's depth.
- L219: behind the lamp or too far away, so not in shadow.
- L223: the **bias**. The map has limited detail, so a surface can wrongly shadow itself and show stripes (**shadow acne**). Subtracting a small number fixes it. Tilted surfaces need more.
- L227: the size of one shadow map pixel.
- L228–236: check 9 pixels (3 × 3) instead of 1. This is called **PCF** and gives softer edges.
- L233: the actual test: is this point farther than the closest surface?
- L237: the average of the 9 results.

---

## 6. The other shaders

**shadow.vert:** moves each vertex into the lamp's view. It doesn't need normals, because there's no lighting.

**shadow.frag:** writes no color, because OpenGL saves the depth by itself. It only skips see-through pixels, so a blood splat doesn't cast a square shadow.

**ui.vert and ui.frag:** draw the controls button and list.
- `vertex.xy` is a corner of a 1 × 1 square and `vertex.zw` is the texture position.
- `offset + vertex.xy * size` places and sizes the square, in pixels.
- If the button is active, its color is mixed with red.

**message.vert and message.frag:** draw messages such as "It's locked".
- They use screen coordinates (−1 to 1) directly, so there's no projection.
- `alpha` makes the message fade.

*The UI and message shaders were mostly written by teammates. We added the `activeColor`, `activeMix` and `activeAlpha` uniforms to `ui.frag`.*

---

## 7. horror.h

### Two patterns used everywhere

**A timer** makes something happen every few seconds:

```cpp
timer -= dt;                          // count down
if (timer <= 0.0f)
{
    // do the thing
    timer = randomRange(3.0f, 6.0f);  // wait a random time
}
```

**A sine wave** moves something back and forth:

```cpp
value = size * sin(speed * time);     // goes between -size and +size
```

### The variables (L15–35)

- `horrorOn`: is it on?
- `horrorTime`: seconds since it was turned on.
- `horrorAmount`: goes from 0 to 1 over 2 seconds, so effects fade in.
- `lightningAge = 99` and `flashDeadAge = 99`: "it happened long ago", so nothing plays now.

### randomRange (L37–40)

`rand() / RAND_MAX` gives 0 to 1. Multiply by the range and add the start, and you get a number between a and b.

### Moving objects (L42–117)

- `HorrorObject` stores which object moves, how, how far, how fast, its sound and its **starting position, rotation and scale**.
- `initHorror` (L70) sets every lamp to normal, adds 7 objects and saves where each one starts. They cover all three types: rotate, translate and scale.
- L92: checks that the object number exists, so a wrong number can't crash the game.
- `resetHorrorObjects` (L105) puts everything back.

### toggleHorror (L119–157), the H key

- **On:** reset the timers and play the sound.
- **Off:** set every effect back to "no effect", put the objects back and restore the TV picture.

### lightningCurve (L160–169)

Gives the brightness `t` seconds after a strike:

| Time | Brightness |
|---|---|
| 0 – 0.08 s | 1 (first flash) |
| 0.08 – 0.18 s | 0 (gap) |
| 0.18 – 0.6 s | 0.8 fading to 0 (second flash) |
| after | 0 |

### updateHorror (L171–304), every frame

- **L173:** if horror is off, do nothing.
- **Flicker (L181–190):** pick a random brightness, hold it for a short random time, then pick again. There's a 15% chance of an almost total blackout.
- **Each lamp (L192–207):** the same idea, with a separate timer per lamp. When horror starts, the lamps go out one after another: lamp `i` goes dark at `0.5 + 0.6 × i` seconds, for 0.8 seconds.
- **Lightning (L209–223):** strikes every 10–25 seconds. For about a second after it, the lights drop to 15%, so the dark feels darker.
- **Flashlight (L226–242):** two sine waves multiplied give an uneven wobble. Every 6–14 seconds it dies:
  - 0 – 0.4 s: it stutters. `fmod` gives the remainder, so this repeats every 0.1 s.
  - 0.4 – 1.4 s: it's off.
  - 1.4 – 1.6 s: it's weak, then back to normal.
- **Red and darker (L244–245):** `mix` goes from white to red as `horrorAmount` grows.
- **Grey and grain (L247–248):** also grow with `horrorAmount`.
- **Heartbeat (L249–254):**
  - `phase` goes from 0 to 1 during each beat (0.857 s = 70 beats per minute).
  - `exp(-x²)` is a smooth bump (a bell curve).
  - There are two bumps, "lub" and a weaker "dub" a moment later. They darken the screen edges in red.
- **Lamp swing (L256):** one wave for x and one for z, at different speeds, so it doesn't look like a simple line.
- **Jolt (L258–266):** every 3–6 seconds `joltStrength` jumps to 1, then falls to 0 in 0.3 s.
- **TVs (L268–275):** switch between two screen objects by showing one and hiding the other.
- **Moving objects (L277–303):**
  - L283–288: skip an object if the player is using it, so the two animations don't fight.
  - L289: `sin` starts at 0, so nothing jumps when horror starts.
  - L292–295: play the sound each time the object changes direction, but only in the room you're in. The wave turns around once every π, and `floor` detects when we pass that point.
  - L297–302: new value = **start value + amount × wave**. Scale multiplies instead.

### horrorShake (L307–320)

- Returns a matrix that moves the view a little. If horror is off it returns the **identity matrix**, which changes nothing.
- It adds three things: a small constant shake, the strong jolt, and slow breathing.
- It's used as `view = horrorShake() * view`. Being on the **left** means it moves along the camera's own left/right and up/down.

---

## 8. Questions you may be asked

**What lighting model do you use?**
Phong: ambient + diffuse + specular, calculated per pixel in the fragment shader.

**Is it Phong or Blinn-Phong?**
Phong, because we use `reflect()`. Blinn-Phong would use a halfway vector between the light and the camera.

**What light types do you have?**
One directional (moon), up to 16 point lights (lamps and screens) plus one event light, and two spotlights (surgical or desk lamp, and the flashlight).

**What's the difference between them?**
Directional has only a direction and doesn't fade. Point has a position, shines everywhere and fades. Spot is like a point light, but only inside a cone.

**Why do you send the cos of the angle?**
The dot product already gives a cos, so we can compare directly without the slower `acos`.

**How do shadows work?**
Draw the depth from the lamp first. Then, when drawing normally, a point is in shadow if it's farther from the lamp than the saved depth.

**What is shadow acne and how did you fix it?**
Stripes from a surface shadowing itself. We subtract a small bias.

**What is PCF?**
Averaging 9 shadow map pixels to soften the shadow's edge.

**Why does only the spotlight have shadows?**
Each light needs its own extra pass. A point light would need six, one for each direction. The lamp is where shadows are most visible.

**Why a perspective projection for the shadow map?**
A spotlight's rays spread from one point. An orthographic one fits a directional light.

**What is the normal matrix for?**
It keeps normals correct when an object is scaled unevenly, like the surgery room (5.7, 7, 5.7).

**Why multiply by deltaTime?**
So animations run at the same speed on fast and slow computers.

**How does the horror effect change the lights?**
horror.h changes variables in lights.h, and `setLights` sends them to the shader.

**How do objects return to their place?**
We save their transform at the start and put it back when horror is turned off.

**Why is everything in the same shader?**
The screen effects only need the pixel's position (`gl_FragCoord`), so we didn't need an extra post-processing pass.

**What happens if you set a uniform the shader doesn't have?**
OpenGL ignores it. This is why the same draw function works with both the lighting and the shadow shader.

### Small changes you may be asked to make

| Request | Where |
|---|---|
| Make it darker | `FOG_DENSITY` up (config.h, section 8) |
| Change the lamp color | `sceneLampColors` |
| Wider flashlight | `FLASH_INNER_DEG` and `FLASH_OUTER_DEG` up |
| Sharper shadows | `SHADOW_SIZE` up, e.g. 4096 |
| Faster heartbeat | `HEARTBEAT` down |
| Less camera shake | `SHAKE_X1`, `SHAKE_X2`, `SHAKE_Y`, `JOLT_X`, `JOLT_Y` down |
| Stronger red in horror | Lower the 2nd and 3rd numbers of `HORROR_COLOR` |

---

## 9. One-page summary

- **config.h:** the settings. No logic.
- **lights.h:** variables, plus 3 functions that send them to the shader.
- **shadows.h:** draw depth from the lamp, then compare distances.
- **lighting.vert:** world position, normal, lamp position, screen position.
- **lighting.frag:** texture → grey → add lights → glow → fog → highlight → vignette → grain.
- **horror.h:** timers and sine waves that change the variables in lights.h.

**Three formulas to remember**

| What | Formula |
|---|---|
| Diffuse | `max(dot(normal, lightDir), 0)` |
| Fade with distance | `1 / (constant + linear·d + quadratic·d²)` |
| Shadow test | `depth − bias > closestDepth` |
