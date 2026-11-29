// Shader.h
// Loads GLSL files from disk, compiles and links them, and sets uniforms.
#pragma once
#include <glad/gl.h>
#include <string>
#include <unordered_map>
#include "MathLib.h"

class Shader {
public:
    GLuint id = 0;

    bool loadGraphics(const std::string& vertexFile, const std::string& fragmentFile);
    bool loadCompute(const std::string& computeFile);

    void use() const { glUseProgram(id); }

    void setInt  (const char* name, int value);
    void setUInt (const char* name, unsigned value);
    void setFloat(const char* name, float value);
    void setVec3 (const char* name, const pm::Vec3& v);
    void setIVec3(const char* name, int x, int y, int z);
    void setMat4 (const char* name, const pm::Mat4& m);

    static std::string readFile(const std::string& fileName);

private:
    std::unordered_map<std::string, GLint> locationCache;

    GLint location(const char* name);
    static GLuint compile(GLenum type, const std::string& source, const std::string& fileName);
    static bool   link(GLuint program, const std::string& label);
};
