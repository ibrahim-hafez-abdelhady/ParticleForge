// Scene.cpp
#include "Scene.h"
#include <vector>

void Scene::uploadLines(GLuint& vao, GLuint& vbo, const float* data, int floatCount) {
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, floatCount * sizeof(float), data, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);
}

bool Scene::init(const pm::Vec3& bmin, const pm::Vec3& bmax) {
    if (!lineShader.loadGraphics("line.vert", "line.frag")) return false;

    // Floor grid from -10 to 10, one line every metre.
    std::vector<float> grid;
    for (int i = -10; i <= 10; ++i) {
        float f = (float)i;
        grid.insert(grid.end(), { f, 0.0f, -10.0f,   f, 0.0f, 10.0f });
        grid.insert(grid.end(), { -10.0f, 0.0f, f,   10.0f, 0.0f, f });
    }
    gridVertexCount = (int)grid.size() / 3;
    uploadLines(gridVao, gridVbo, grid.data(), (int)grid.size());

    // 12 edges of the fluid box.
    float x0 = bmin.x, y0 = bmin.y, z0 = bmin.z, x1 = bmax.x, y1 = bmax.y, z1 = bmax.z;
    float box[] = {
        x0,y0,z0, x1,y0,z0,  x1,y0,z0, x1,y0,z1,  x1,y0,z1, x0,y0,z1,  x0,y0,z1, x0,y0,z0,
        x0,y1,z0, x1,y1,z0,  x1,y1,z0, x1,y1,z1,  x1,y1,z1, x0,y1,z1,  x0,y1,z1, x0,y1,z0,
        x0,y0,z0, x0,y1,z0,  x1,y0,z0, x1,y1,z0,  x1,y0,z1, x1,y1,z1,  x0,y0,z1, x0,y1,z1
    };
    boxVertexCount = 24;
    uploadLines(boxVao, boxVbo, box, 72);
    return true;
}

void Scene::shutdown() {
    glDeleteVertexArrays(1, &gridVao); glDeleteBuffers(1, &gridVbo);
    glDeleteVertexArrays(1, &boxVao);  glDeleteBuffers(1, &boxVbo);
    glDeleteProgram(lineShader.id);
}

void Scene::draw(const pm::Mat4& viewProj, bool showBox) {
    lineShader.use();
    lineShader.setMat4("uViewProj", viewProj);

    glUniform4f(glGetUniformLocation(lineShader.id, "uColor"), 0.22f, 0.24f, 0.30f, 1.0f);
    glBindVertexArray(gridVao);
    glDrawArrays(GL_LINES, 0, gridVertexCount);

    if (showBox) {
        glUniform4f(glGetUniformLocation(lineShader.id, "uColor"), 0.6f, 0.65f, 0.75f, 1.0f);
        glBindVertexArray(boxVao);
        glDrawArrays(GL_LINES, 0, boxVertexCount);
    }
    glBindVertexArray(0);
}
