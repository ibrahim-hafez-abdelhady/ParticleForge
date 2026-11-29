# ParticleForge
<<<<<<< HEAD

Real-time GPU particle system in C++ and OpenGL 4.3. Every particle is updated by compute shaders and never leaves the GPU.

Four effects in one program: a water fountain, fire, smoke, and an SPH fluid simulation.

| Water fountain | Fire |
|---|---|
| ![Fountain](screenshots/win_fountain.png) | ![Fire](screenshots/win_fire.png) |
| **Smoke** | **SPH fluid** |
| ![Smoke](screenshots/win_smoke.png) | ![SPH fluid](screenshots/win_fluid.png) |

## Features

- **GPU-only simulation:** all particles live in one Shader Storage Buffer (SSBO), and compute shaders update them in parallel.
- **Water fountain:** gravity, floor collision with bounce, and color by speed (100,000 particles).
- **Fire:** buoyancy, turbulence, a color ramp by age, and additive blending.
- **Smoke:** slow rise, air drag, growing soft particles, and wind.
- **SPH fluid:** Smoothed Particle Hydrodynamics with a uniform-grid neighbor search (counting sort with `atomicAdd` and a prefix sum), pressure and viscosity forces, and a dam-break scene you can tilt and splash.
- **Point-sprite rendering:** shaded spheres for water, soft glowing sprites for fire and smoke.
- **No helper libraries:** the vector and matrix math, camera, shader loader and BMP screenshot writer are written from scratch. The only libraries are GLFW (window and input) and GLAD (OpenGL loader).

## Performance

Tested on a laptop with an NVIDIA GeForce RTX 4060:

| Effect | Particles | FPS |
|---|---|---|
| Water fountain | 100,000 | 60 |
| Fire | 25,000 | 60 |
| Smoke | 30,000 | 60 |
| SPH fluid | 16,384 | 60 |

60 FPS is the V-Sync limit. Use `+` / `-` to change the particle count (up to 2 million for the fountain, 32,768 for the fluid).

## How it works

```
 SSBO (particles)  ->  compute shader  ->  memory barrier  ->  vertex shader  ->  fragment shader
                       (update)                                (reads SSBO)       (round sprite)
```

Each particle is 80 bytes: position, velocity, color, size and lifetime, plus the SPH density, pressure and force. The fountain, fire and smoke recycle particles when they die, so the particle count stays constant and no memory is allocated at runtime.

The SPH fluid runs 7 compute passes per sub-step, with 4 fixed sub-steps of 1/240 s per frame:

| Pass | Work |
|---|---|
| 0 | Clear grid cell counters |
| 1 | Count particles per cell (`atomicAdd`) |
| 2 | Prefix sum, giving the start index of each cell |
| 3 | Sort particle indices by cell |
| 4 | Density (poly6 kernel) and pressure |
| 5 | Pressure (spiky kernel) and viscosity forces |
| 6 | Integrate and collide with the tank walls |

## Getting started

**Requirements:** Windows, Visual Studio 2022, and a GPU with OpenGL 4.3 support.

1. Clone the repo.
2. Open `ParticleProject.sln`.
3. Select **Release | x64** and press **F5**.

GLFW and GLAD are already included in `external/`, so there is nothing else to install.

On a laptop with two GPUs, the program asks the driver for the dedicated GPU. If the window title shows low FPS, set `ParticleProject.exe` to **High performance** in *Windows Settings → System → Display → Graphics*.

A CMake build is also included:

```bash
cmake -B build
cmake --build build --config Release
```

## Controls

| Key | Action |
|---|---|
| `1` `2` `3` `4` | Fountain / Fire / Smoke / SPH fluid |
| `+` / `-` | More / fewer particles |
| `W` | Toggle wind |
| `P` | Pause |
| `R` | Restart the current effect |
| `C` | Reset the camera |
| Arrow keys | Tilt gravity (fluid) |
| `Space` | Splash (fluid) |
| `F12` | Save a screenshot |
| Mouse drag / wheel | Rotate / zoom |

## Project structure

```
src/
  main.cpp              window, input, main loop
  MathLib.h             Vec3, Mat4, perspective, lookAt
  Camera.*              orbit camera
  Shader.*              shader loading and compiling
  ParticleSystem.*      GPU buffers and compute dispatch
  Scene.*               floor grid and tank outline
  Screenshot.*          BMP writer
shaders/
  particles_update.comp fountain, fire, smoke
  sph.comp              SPH fluid
  particle.vert/.frag   particle rendering
  line.vert/.frag       grid and box lines
external/
  glfw/  glad/
```

## Future work

- Screen-space fluid surface rendering instead of spheres
- Foam and spray secondary particles
- Obstacles inside the fluid
- Fire and smoke combined in one scene

## Team

- Ibrahim Hafez Abdelhady


## References

1. Zhang et al. (2024). Screen-space rendering for multiphase fluids.
2. Waseem & Hong (2025). Large-scale SPH in Unity 3D using compute shaders.
3. SPH with CUDA Dynamic Parallelism. *Results in Engineering* (2025).
4. Yoo & Kim (2025). Matrix-free implicit viscosity solvers for GPU SPH.
5. Waseem & Hong (2026). Two-way fluid–rigid body interaction with SPH.
6. Müller, Charypar & Gross (2003). Particle-based fluid simulation for interactive applications.
=======
Real-time GPU particle system in C++ and OpenGL 4.3 compute shaders: water fountain, fire, smoke, and an SPH fluid simulation with grid-based neighbor search. No physics or math libraries, just GLFW and GLAD.
>>>>>>> ea85b978e0eba85d38b15769b248309cf69b8c59
