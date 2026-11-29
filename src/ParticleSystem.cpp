// ParticleSystem.cpp
#include "ParticleSystem.h"
#include <vector>
#include <cmath>
#include <iostream>

static unsigned groupsFor(unsigned threads) { return (threads + 255u) / 256u; }

// ------------------------------------------------------------------ setup

bool ParticleSystem::init() {
    bool ok = true;
    ok &= emitterProgram.loadCompute("particles_update.comp");
    ok &= sphProgram.loadCompute("sph.comp");
    ok &= renderProgram.loadGraphics("particle.vert", "particle.frag");
    if (!ok) return false;

    glGenBuffers(1, &particleBuffer);
    glGenBuffers(1, &cellCountBuffer);
    glGenBuffers(1, &cellStartBuffer);
    glGenBuffers(1, &particleCellBuf);
    glGenBuffers(1, &sortedIndexBuf);

    // Core profile needs a VAO bound to draw, even though the vertex shader reads the SSBO directly.
    glGenVertexArrays(1, &emptyVao);

    computeRestDensity();
    setMode(EffectMode::Fountain);
    return true;
}

void ParticleSystem::shutdown() {
    GLuint buffers[] = { particleBuffer, cellCountBuffer, cellStartBuffer, particleCellBuf, sortedIndexBuf };
    glDeleteBuffers(5, buffers);
    glDeleteVertexArrays(1, &emptyVao);
    glDeleteProgram(emitterProgram.id);
    glDeleteProgram(sphProgram.id);
    glDeleteProgram(renderProgram.id);
}

const char* ParticleSystem::modeName() const {
    switch (currentMode) {
        case EffectMode::Fountain: return "Water fountain";
        case EffectMode::Fire:     return "Fire";
        case EffectMode::Smoke:    return "Smoke";
        case EffectMode::Fluid:    return "SPH fluid";
    }
    return "?";
}

void ParticleSystem::setMode(EffectMode mode) {
    currentMode = mode;
    reset();
}

void ParticleSystem::reset() {
    particleCount = countPerMode[(int)currentMode];
    gravityTiltX = gravityTiltZ = 0.0f;
    splashTimer = 0.0f;
    uploadInitialParticles();
}

void ParticleSystem::increaseCount() {
    unsigned& c = countPerMode[(int)currentMode];
    unsigned maxCount = (currentMode == EffectMode::Fluid) ? 32768u : 2000000u;
    if (c * 2 <= maxCount) { c *= 2; reset(); }
}

void ParticleSystem::decreaseCount() {
    unsigned& c = countPerMode[(int)currentMode];
    unsigned minCount = (currentMode == EffectMode::Fluid) ? 2048u : 1024u;
    if (c / 2 >= minCount) { c /= 2; reset(); }
}

void ParticleSystem::tiltGravity(float dx, float dz) {
    const float maxTilt = 0.7f;   // about 40 degrees
    gravityTiltX = pm::clampf(gravityTiltX + dx, -maxTilt, maxTilt);
    gravityTiltZ = pm::clampf(gravityTiltZ + dz, -maxTilt, maxTilt);
}

void ParticleSystem::splash() { splashTimer = 0.15f; }

// ------------------------------------------------------------------ initial data

void ParticleSystem::uploadInitialParticles() {
    std::vector<GpuParticle> particles(particleCount);
    if (currentMode == EffectMode::Fluid) {
        buildFluidParticles(particles.data(), particleCount);
        allocateGridBuffers();
    } else {
        buildEmitterParticles(particles.data(), particleCount);
    }

    glBindBuffer(GL_SHADER_STORAGE_BUFFER, particleBuffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, particles.size() * sizeof(GpuParticle), particles.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

// Emitter particles start "dead" with a random delay, so they are born gradually
// instead of all at once (which would look like an explosion on the first frame).
void ParticleSystem::buildEmitterParticles(GpuParticle* p, unsigned n) {
    float maxLife = 3.5f;
    if (currentMode == EffectMode::Fire)  maxLife = 1.5f;
    if (currentMode == EffectMode::Smoke) maxLife = 7.0f;

    pm::Random rng(1234u);
    for (unsigned i = 0; i < n; ++i) {
        GpuParticle& q = p[i];
        for (int k = 0; k < 4; ++k) q.pos[k] = q.vel[k] = q.color[k] = q.data[k] = q.force[k] = 0.0f;
        q.vel[3]  = 1.0f;
        q.data[3] = rng.next() * maxLife;   // spawn delay
    }
}

// Fluid starts as a block of water against the left wall ("dam break").
void ParticleSystem::buildFluidParticles(GpuParticle* p, unsigned n) {
    const float d = sphSpacing;
    int nz = (int)((boxMax.z - boxMin.z - d) / d);         // particles along depth
    int maxLayers = 25;
    int nx = (int)std::ceil((float)n / (float)(nz * maxLayers));
    int maxNx = (int)((boxMax.x - boxMin.x - d) / d);
    if (nx > maxNx) nx = maxNx;

    pm::Random rng(777u);
    for (unsigned i = 0; i < n; ++i) {
        int ix = (int)(i % (unsigned)nx);
        int iz = (int)((i / (unsigned)nx) % (unsigned)nz);
        int iy = (int)(i / (unsigned)(nx * nz));

        GpuParticle& q = p[i];
        for (int k = 0; k < 4; ++k) q.pos[k] = q.vel[k] = q.color[k] = q.data[k] = q.force[k] = 0.0f;
        // Tiny jitter breaks the perfect symmetry of the grid.
        q.pos[0] = boxMin.x + d + ix * d + rng.range(-0.001f, 0.001f);
        q.pos[1] = boxMin.y + d + iy * d + rng.range(-0.001f, 0.001f);
        q.pos[2] = boxMin.z + d + iz * d + rng.range(-0.001f, 0.001f);
        q.pos[3] = 1.0f;
        q.vel[3] = 1.0f;
        q.color[0] = 0.1f; q.color[1] = 0.4f; q.color[2] = 0.9f; q.color[3] = 1.0f;
        q.data[0] = d * 1.1f;            // draw size
        q.data[1] = sphRestDensity;
    }
}

// Chooses the particle mass so that a particle inside a perfect grid with spacing d
// has exactly the rest density. The fluid then starts at rest instead of jumping.
void ParticleSystem::computeRestDensity() {
    const float h = sphH, h2 = h * h, d = sphSpacing;
    const float poly6 = 315.0f / (64.0f * pm::PI * std::pow(h, 9.0f));
    int range = (int)std::ceil(h / d);
    double sum = 0.0;
    for (int x = -range; x <= range; ++x)
        for (int y = -range; y <= range; ++y)
            for (int z = -range; z <= range; ++z) {
                float r2 = (x * x + y * y + z * z) * d * d;
                if (r2 < h2) { double w = h2 - r2; sum += w * w * w; }
            }
    sphMass = (float)(sphRestDensity / (poly6 * sum));
    std::cout << "[SPH] particle mass = " << sphMass << "\n";
}

// The uniform grid used for the neighbour search. Each cell is one smoothing radius wide,
// so all neighbours of a particle are in its own cell or the 26 cells around it.
void ParticleSystem::allocateGridBuffers() {
    gridX = (int)std::ceil((boxMax.x - boxMin.x) / sphH);
    gridY = (int)std::ceil((boxMax.y - boxMin.y) / sphH);
    gridZ = (int)std::ceil((boxMax.z - boxMin.z) / sphH);
    numCells = (unsigned)(gridX * gridY * gridZ);

    glBindBuffer(GL_SHADER_STORAGE_BUFFER, cellCountBuffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, numCells * sizeof(GLuint), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, cellStartBuffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, numCells * sizeof(GLuint), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, particleCellBuf);
    glBufferData(GL_SHADER_STORAGE_BUFFER, particleCount * 2 * sizeof(GLuint), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, sortedIndexBuf);
    glBufferData(GL_SHADER_STORAGE_BUFFER, particleCount * sizeof(GLuint), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

// ------------------------------------------------------------------ simulation

void ParticleSystem::update(float dt) {
    time += dt;
    frame++;
    if (currentMode == EffectMode::Fluid) updateFluid(dt);
    else                                  updateEmitters(dt);
}

void ParticleSystem::updateEmitters(float dt) {
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, particleBuffer);

    emitterProgram.use();
    emitterProgram.setUInt ("uCount",   particleCount);
    emitterProgram.setUInt ("uFrame",   frame);
    emitterProgram.setInt  ("uMode",    (int)currentMode);
    emitterProgram.setFloat("uDt",      dt);
    emitterProgram.setFloat("uTime",    time);
    emitterProgram.setFloat("uGravity", 9.8f);
    emitterProgram.setVec3 ("uEmitter", pm::Vec3(0.0f, 0.0f, 0.0f));
    emitterProgram.setVec3 ("uWind",    windOn ? pm::Vec3(1.5f, 0.0f, 0.3f) : pm::Vec3());

    glDispatchCompute(groupsFor(particleCount), 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void ParticleSystem::sphPass(int pass, unsigned threads) {
    sphProgram.setInt("uPass", pass);
    glDispatchCompute(groupsFor(threads), 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void ParticleSystem::updateFluid(float /*frameDt*/) {
    // The fluid always uses a fixed small time step. Explicit SPH explodes if the step is too big,
    // so on a slow computer it runs in slow motion instead of becoming unstable.
    const int   subSteps = 4;
    const float dt = 1.0f / 240.0f;

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, particleBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, cellCountBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, cellStartBuffer);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, particleCellBuf);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, sortedIndexBuf);

    const float h = sphH;
    pm::Vec3 gravity(std::sin(gravityTiltX) * 9.8f,
                     -std::cos(gravityTiltX) * std::cos(gravityTiltZ) * 9.8f,
                     std::sin(gravityTiltZ) * 9.8f);
    pm::Vec3 impulse = (splashTimer > 0.0f) ? pm::Vec3(8.0f, 14.0f, 0.0f) : pm::Vec3();
    splashTimer -= subSteps * dt;

    sphProgram.use();
    sphProgram.setUInt ("uCount",       particleCount);
    sphProgram.setUInt ("uNumCells",    numCells);
    sphProgram.setIVec3("uGridDim",     gridX, gridY, gridZ);
    sphProgram.setVec3 ("uBoxMin",      boxMin);
    sphProgram.setVec3 ("uBoxMax",      boxMax);
    sphProgram.setFloat("uH",           h);
    sphProgram.setFloat("uMass",        sphMass);
    sphProgram.setFloat("uRestDensity", sphRestDensity);
    sphProgram.setFloat("uStiffness",   sphStiffness);
    sphProgram.setFloat("uViscosity",   sphViscosity);
    sphProgram.setFloat("uPoly6",       315.0f / (64.0f * pm::PI * std::pow(h, 9.0f)));
    sphProgram.setFloat("uSpikyGrad",   45.0f / (pm::PI * std::pow(h, 6.0f)));
    sphProgram.setFloat("uViscLap",     45.0f / (pm::PI * std::pow(h, 6.0f)));
    sphProgram.setFloat("uDt",          dt);
    sphProgram.setVec3 ("uGravity",     gravity);
    sphProgram.setVec3 ("uImpulse",     impulse);
    sphProgram.setFloat("uParticleSize", sphSpacing * 1.1f);

    for (int s = 0; s < subSteps; ++s) {
        sphPass(0, numCells);        // 0: clear cell counters
        sphPass(1, particleCount);   // 1: count particles per cell
        sphPass(2, 256);             // 2: prefix sum -> start index of every cell (one work group)
        sphPass(3, particleCount);   // 3: write particle indices sorted by cell
        sphPass(4, particleCount);   // 4: density and pressure
        sphPass(5, particleCount);   // 5: pressure + viscosity forces
        sphPass(6, particleCount);   // 6: integrate and collide with the box
    }
}

// ------------------------------------------------------------------ drawing

void ParticleSystem::draw(const pm::Mat4& view, const pm::Mat4& projection, int viewportHeight) {
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, particleBuffer);
    glBindVertexArray(emptyVao);

    renderProgram.use();
    renderProgram.setMat4("uView", view);
    renderProgram.setMat4("uProj", projection);
    // Converts a size in world units into pixels: pixels = size * scale / distance.
    renderProgram.setFloat("uPointScale", viewportHeight * projection.at(1, 1) * 0.5f);

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);

    switch (currentMode) {
        case EffectMode::Fire:   // additive: overlapping flames get brighter
            renderProgram.setInt("uStyle", 0);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            glDepthMask(GL_FALSE);
            break;
        case EffectMode::Smoke:  // normal transparency
            renderProgram.setInt("uStyle", 0);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            break;
        default:                 // water: little shaded spheres
            renderProgram.setInt("uStyle", 1);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_TRUE);
            break;
    }

    glDrawArrays(GL_POINTS, 0, (GLsizei)particleCount);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glBindVertexArray(0);
}
