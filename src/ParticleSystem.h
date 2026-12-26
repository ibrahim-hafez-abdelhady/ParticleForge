#pragma once
#include <glad/gl.h>
#include "MathLib.h"
#include "Shader.h"

enum class EffectMode { Fountain = 0, Fire = 1, Smoke = 2, Fluid = 3 };

struct GpuParticle {
    float pos[4];
    float vel[4];
    float color[4];
    float data[4];
    float force[4];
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
    void tiltGravity(float dx, float dz);
    void splash();

    EffectMode mode() const { return currentMode; }
    unsigned   count() const { return particleCount; }
    bool       wind() const { return windOn; }
    const char* modeName() const;

    pm::Vec3 boxMin = pm::Vec3(-1.0f, 0.0f, -0.5f);
    pm::Vec3 boxMax = pm::Vec3( 1.0f, 2.0f,  0.5f);

private:
    EffectMode currentMode = EffectMode::Fountain;
    unsigned particleCount = 0;
    unsigned countPerMode[4] = { 100000, 25000, 30000, 16384 };

    GLuint particleBuffer  = 0;
    GLuint cellCountBuffer = 0;
    GLuint cellStartBuffer = 0;
    GLuint particleCellBuf = 0;
    GLuint sortedIndexBuf  = 0;
    GLuint emptyVao        = 0;

    Shader emitterProgram;
    Shader sphProgram;
    Shader renderProgram;

    float    time  = 0.0f;
    unsigned frame = 0;
    bool     windOn = false;

    float sphH          = 0.08f;
    float sphSpacing    = 0.04f;
    float sphMass       = 1.0f;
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
