# Vapour Wave Solar System

<img width="957" height="565" alt="image" src="https://github.com/user-attachments/assets/24073c65-7b21-46ec-9b26-78252da68dee" />

## What it is

A small OpenGL program written in C++. It opens a window called **"Vapour Wave Galaxy"** and shows a strange solar system:

- A **sun** spins in the middle.
- **Planets** orbit it on tilted, oval paths: Mercury, Mars, Earth, a night-side Earth, a cloud layer, Jupiter, Neptune and Uranus.
- **Odd extras** orbit too: Rishi, a rose, a pair of meme glasses and Knuckles.
- A large **vapourwave** backdrop sits far behind everything.
- **Background music** plays from `music.wav`.

## Files

| File | What it does |
|---|---|
| `main.cpp` | The whole program: opens the window, loads shaders and models, moves every object around its orbit each frame, and reads the keyboard. |
| `load_model_meshes.h` | The `Model` class. It loads an `.obj` file with Assimp, loads its textures with stb_image, and uploads everything to the graphics card (VAO/VBO/EBO). |
| `shader_configure.h` | The `Shader` class. It reads a vertex and a fragment shader from text files, then compiles and links them. It prints any errors to the console. |
| `shader_glsl.vert` | Vertex shader. It positions each vertex using the `animate`, `view` and `projection` matrices and passes normals and texture coordinates on. |
| `glad.c` | Generated code that loads the OpenGL 4.2 core functions. |
| `stb_image.h` | Single-file library for loading `.jpg` and `.png` images. |

## Libraries it needs

- **OpenGL 4.2**: comes with your graphics driver.
- **GLFW**: opens the window and reads input.
- **GLAD**: loads OpenGL (`glad.c` is here; `glad.h` and `KHR/khrplatform.h` are needed too).
- **GLM**: maths for vectors and matrices.
- **Assimp**: loads the `.obj` models.
- **irrKlang**: plays the music.
- **stb_image**: loads images.

## Controls

| Key | Action |
|---|---|
| W / S | Move forward / back (along the Z axis) |
| A / D | Move left / right |
| E / Q | Move up / down |
| Left Shift | Meant to move faster. |

To quit, close the window.

## How it works (main.cpp in short)

1. **Set up the window**: start GLFW, create a window at 75% of the screen size, and load OpenGL with GLAD.
2. **Load the shaders**: read `shader_glsl.vert` and `shader_glsl.frag`, and start the music.
3. **Prepare the skybox**: build a cube and a cubemap from the six images. The skybox is never actually drawn.
4. **Load the models**: create one `Model` for each `.obj` file.
5. **Main loop**: every frame, it:
   - works out `sine_var` and `cos_var` from the elapsed time,
   - builds a translate × rotate matrix for each object (its orbit and spin),
   - sends that matrix to the shader as `animate`,
   - draws the object's meshes.
6. **Clean up**: when the window closes, delete the shader program and shut GLFW down.

## Known issues

- The skybox is set up but never drawn.
- Left Shift doesn't change the speed.
- The camera can only move. It can't turn.


