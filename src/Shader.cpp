// Shader.cpp
#include "Shader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>

// Looks for the file in "shaders/" next to the working directory, then one and two folders up.
// This way it works when run from Visual Studio and when the .exe is run directly.
std::string Shader::readFile(const std::string& fileName) {
    const char* searchDirs[] = { "shaders/", "../shaders/", "../../shaders/", "../../../shaders/" };
    for (const char* dir : searchDirs) {
        std::ifstream file(std::string(dir) + fileName, std::ios::in | std::ios::binary);
        if (file) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            return buffer.str();
        }
    }
    std::cerr << "[Shader] Could not find shader file: " << fileName << "\n";
    return std::string();
}

GLuint Shader::compile(GLenum type, const std::string& source, const std::string& fileName) {
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> log(logLength + 1, 0);
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        std::cerr << "[Shader] Compile error in " << fileName << ":\n" << log.data() << "\n";
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool Shader::link(GLuint program, const std::string& label) {
    glLinkProgram(program);
    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> log(logLength + 1, 0);
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        std::cerr << "[Shader] Link error in " << label << ":\n" << log.data() << "\n";
        return false;
    }
    return true;
}

bool Shader::loadGraphics(const std::string& vertexFile, const std::string& fragmentFile) {
    std::string vsSource = readFile(vertexFile);
    std::string fsSource = readFile(fragmentFile);
    if (vsSource.empty() || fsSource.empty()) return false;

    GLuint vs = compile(GL_VERTEX_SHADER, vsSource, vertexFile);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fsSource, fragmentFile);
    if (!vs || !fs) return false;

    id = glCreateProgram();
    glAttachShader(id, vs);
    glAttachShader(id, fs);
    bool ok = link(id, vertexFile + " + " + fragmentFile);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return ok;
}

bool Shader::loadCompute(const std::string& computeFile) {
    std::string source = readFile(computeFile);
    if (source.empty()) return false;

    GLuint cs = compile(GL_COMPUTE_SHADER, source, computeFile);
    if (!cs) return false;

    id = glCreateProgram();
    glAttachShader(id, cs);
    bool ok = link(id, computeFile);
    glDeleteShader(cs);
    return ok;
}

GLint Shader::location(const char* name) {
    auto it = locationCache.find(name);
    if (it != locationCache.end()) return it->second;
    GLint loc = glGetUniformLocation(id, name);
    locationCache[name] = loc;
    return loc;
}

void Shader::setInt(const char* name, int value)        { glUniform1i(location(name), value); }
void Shader::setUInt(const char* name, unsigned value)  { glUniform1ui(location(name), value); }
void Shader::setFloat(const char* name, float value)    { glUniform1f(location(name), value); }
void Shader::setVec3(const char* name, const pm::Vec3& v) { glUniform3f(location(name), v.x, v.y, v.z); }
void Shader::setIVec3(const char* name, int x, int y, int z) { glUniform3i(location(name), x, y, z); }
void Shader::setMat4(const char* name, const pm::Mat4& m) { glUniformMatrix4fv(location(name), 1, GL_FALSE, m.m); }
