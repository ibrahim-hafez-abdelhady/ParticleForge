// ParticleSystem.h
// GPU particle system. All particles live in one Shader Storage Buffer (SSBO) on the GPU.
// Compute shaders update them every frame, and the same buffer is drawn as point sprites,
// so particle data never travels back to the CPU.
#pragma once
#include <glad/gl.h>
#include "MathLib.h"
#include "Shader.h"

enum class EffectMode { Fountain = 0, Fire = 1, Smoke = 2, Fluid = 3 };

// Must match the 'Particle' struct in the shaders (std430 layout, 80 bytes).
struct GpuParticle {
    float pos[4];    // xyz = position, w = remaining life (seconds)
    float vel[4];    // xyz = velocity, w = total life
    float color[4];  // rgba
    float data[4];   // x = size, y = density (SPH), z = pressure (SPH) / random seed, w = spawn delay
    float force[4];  // xyz = acceleration computed by the SPH force pass
};

class ParticleSystem {
public:
    bool init();
    void shutdown();

    void setMode(EffectMode mode);
    void reset();
    void update(float dt);
    void draw(const pm::Mat4& view, const pm::Mat4& projection, int viewportHeight);

    void increaseCount();
    void decreaseCount();
    void toggleWind() { windOn = !windOn; }
    void tiltGravity(float dx, float dz);   // fluid mode: tilt the "container"
    void splash();                          // fluid mode: short push to all particles

    EffectMode mode() const { return currentMode; }
    unsigned   count() const { return particleCount; }
    bool       wind() const { return windOn; }
    const char* modeName() const;

    // Fluid container (also used by the scene to draw the box outline).
    pm::Vec3 boxMin = pm::Vec3(-1.0f, 0.0f, -0.5f);
    pm::Vec3 boxMax = pm::Vec3( 1.0f, 2.0f,  0.5f);

private:
    EffectMode currentMode = EffectMode::Fountain;
    unsigned particleCount = 0;
    unsigned countPerMode[4] = { 100000, 25000, 30000, 16384 };

    // GPU objects
    GLuint particleBuffer  = 0;  // binding 0
    GLuint cellCountBuffer = 0;  // binding 1
    GLuint cellStartBuffer = 0;  // binding 2
    GLuint particleCellBuf = 0;  // binding 3
    GLuint sortedIndexBuf  = 0;  // binding 4
    GLuint emptyVao        = 0;

    Shader emitterProgram;   // fountain / fire / smoke update
    Shader sphProgram;       // fluid passes
    Shader renderProgram;    // point sprite drawing

    float    time  = 0.0f;
    unsigned frame = 0;
    bool     windOn = false;

    // SPH settings
    float sphH          = 0.08f;          // smoothing radius
    float sphSpacing    = 0.04f;          // initial distance between particles (h / 2)
    float sphMass       = 1.0f;           // computed in computeRestDensity()
    float sphRestDensity = 1000.0f;
    float sphStiffness  = 50.0f;
    float sphViscosity  = 8.0f;
    int   gridX = 0, gridY = 0, gridZ = 0;
    unsigned numCells = 0;
    float gravityTiltX = 0.0f, gravityTiltZ = 0.0f;
    float splashTimer  = 0.0f;

    void uploadInitialParticles();
    void buildEmitterParticles(GpuParticle* p, unsigned n);
    void buildFluidParticles(GpuParticle* p, unsigned n);
    void computeRestDensity();
    void allocateGridBuffers();
    void updateEmitters(float dt);
    void updateFluid(float dt);
    void sphPass(int pass, unsigned threads);
};
