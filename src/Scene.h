// Scene.h
// Static helper geometry: a floor grid and the outline of the fluid box.
#pragma once
#include <glad/gl.h>
#include "MathLib.h"
#include "Shader.h"

class Scene {
public:
    bool init(const pm::Vec3& boxMin, const pm::Vec3& boxMax);
    void shutdown();
    void draw(const pm::Mat4& viewProj, bool showBox);

private:
    Shader lineShader;
    GLuint gridVao = 0, gridVbo = 0;
    GLuint boxVao  = 0, boxVbo  = 0;
    int gridVertexCount = 0;
    int boxVertexCount  = 0;

    static void uploadLines(GLuint& vao, GLuint& vbo, const float* data, int floatCount);
};
