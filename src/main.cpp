// main.cpp
// Real-time Particle Systems & Fluid Approximation (OpenGL 4.3, compute shaders)
//
// Controls
//   1 / 2 / 3 / 4   fountain / fire / smoke / SPH fluid
//   + / -           double / halve the number of particles
//   W               toggle wind
//   P               pause
//   R               restart the current effect
//   C               reset the camera
//   Arrow keys      tilt gravity (fluid mode)
//   Space           splash (fluid mode)
//   F12             save a screenshot
//   Mouse drag      rotate camera, mouse wheel = zoom
//   Esc             quit

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#include "MathLib.h"
#include "Camera.h"
#include "ParticleSystem.h"
#include "Scene.h"
#include "Screenshot.h"

// Ask laptops with two graphics cards to run this program on the fast one
// (NVIDIA Optimus / AMD PowerXpress) instead of the integrated GPU.
#ifdef _WIN32
extern "C" {
    __declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

struct App {
    OrbitCamera    camera;
    ParticleSystem particles;
    Scene          scene;

    int    width = 1280, height = 720;
    bool   dragging = false;
    double lastMouseX = 0.0, lastMouseY = 0.0;
    bool   paused = false;
    int    screenshotNumber = 0;
    bool   screenshotRequested = false;
};

static App app;

// Every effect has its own nice starting view.
static void resetCamera() {
    switch (app.particles.mode()) {
        case EffectMode::Fountain: app.camera.set(pm::Vec3(0.0f, 2.0f, 0.0f), 11.0f, 0.6f, 0.25f); break;
        case EffectMode::Fire:     app.camera.set(pm::Vec3(0.0f, 1.2f, 0.0f),  5.0f, 0.4f, 0.15f); break;
        case EffectMode::Smoke:    app.camera.set(pm::Vec3(0.0f, 2.8f, 0.0f), 10.0f, 0.4f, 0.10f); break;
        case EffectMode::Fluid:    app.camera.set(pm::Vec3(0.0f, 0.7f, 0.0f),  4.0f, 0.5f, 0.45f); break;
    }
}

static void switchMode(EffectMode mode) {
    app.particles.setMode(mode);
    resetCamera();
}

// ------------------------------------------------------------------ GLFW callbacks

static void onFramebufferSize(GLFWwindow*, int w, int h) {
    app.width  = w;
    app.height = h;
    glViewport(0, 0, w, h);
}

static void onMouseButton(GLFWwindow* window, int button, int action, int) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        app.dragging = (action == GLFW_PRESS);
        glfwGetCursorPos(window, &app.lastMouseX, &app.lastMouseY);
    }
}

static void onCursorPos(GLFWwindow*, double x, double y) {
    if (app.dragging) {
        app.camera.rotate((float)(x - app.lastMouseX), (float)(y - app.lastMouseY));
    }
    app.lastMouseX = x;
    app.lastMouseY = y;
}

static void onScroll(GLFWwindow*, double, double yOffset) {
    app.camera.zoom((float)yOffset);
}

static void onKey(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    switch (key) {
        case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
        case GLFW_KEY_1: switchMode(EffectMode::Fountain); break;
        case GLFW_KEY_2: switchMode(EffectMode::Fire);     break;
        case GLFW_KEY_3: switchMode(EffectMode::Smoke);    break;
        case GLFW_KEY_4: switchMode(EffectMode::Fluid);    break;
        case GLFW_KEY_EQUAL: case GLFW_KEY_KP_ADD:      app.particles.increaseCount(); break;
        case GLFW_KEY_MINUS: case GLFW_KEY_KP_SUBTRACT: app.particles.decreaseCount(); break;
        case GLFW_KEY_W: app.particles.toggleWind(); break;
        case GLFW_KEY_P: app.paused = !app.paused;   break;
        case GLFW_KEY_R: app.particles.reset();      break;
        case GLFW_KEY_C: resetCamera();              break;
        case GLFW_KEY_SPACE: app.particles.splash(); break;
        case GLFW_KEY_LEFT:  app.particles.tiltGravity(-0.05f, 0.0f); break;
        case GLFW_KEY_RIGHT: app.particles.tiltGravity( 0.05f, 0.0f); break;
        case GLFW_KEY_UP:    app.particles.tiltGravity(0.0f, -0.05f); break;
        case GLFW_KEY_DOWN:  app.particles.tiltGravity(0.0f,  0.05f); break;
        case GLFW_KEY_F12:   app.screenshotRequested = true; break;
        default: break;
    }
}

static void printControls() {
    std::cout <<
        "\n=== Real-time Particle Systems & Fluid Approximation ===\n"
        "  1 / 2 / 3 / 4   fountain / fire / smoke / SPH fluid\n"
        "  + / -           more / fewer particles\n"
        "  W               wind on/off\n"
        "  P               pause      R  restart      C  reset camera\n"
        "  Arrow keys      tilt gravity (fluid)\n"
        "  Space           splash (fluid)\n"
        "  F12             screenshot\n"
        "  Mouse drag      rotate      Wheel  zoom\n"
        "  Esc             quit\n\n";
}

// ------------------------------------------------------------------ main

int main(int argc, char** argv) {
    // Optional automatic capture, used for the report:
    //   ParticleProject --capture <mode 1-4> <seconds> <file.bmp>
    bool captureMode = false;
    int captureEffect = 1;
    float captureSeconds = 3.0f;
    std::string captureFile = "capture.bmp";
    if (argc >= 5 && std::strcmp(argv[1], "--capture") == 0) {
        captureMode    = true;
        captureEffect  = std::atoi(argv[2]);
        captureSeconds = (float)std::atof(argv[3]);
        captureFile    = argv[4];
    }

    if (!glfwInit()) {
        std::cerr << "Failed to initialise GLFW\n";
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(app.width, app.height, "Particle Systems", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create an OpenGL 4.3 window. Update your graphics driver.\n";
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);

    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cerr << "Failed to load OpenGL functions\n";
        return 1;
    }
    std::cout << "OpenGL " << glGetString(GL_VERSION) << "  |  " << glGetString(GL_RENDERER) << "\n";

    glfwSetFramebufferSizeCallback(window, onFramebufferSize);
    glfwSetMouseButtonCallback(window, onMouseButton);
    glfwSetCursorPosCallback(window, onCursorPos);
    glfwSetScrollCallback(window, onScroll);
    glfwSetKeyCallback(window, onKey);
    glfwSwapInterval(captureMode ? 0 : 1);
    glfwGetFramebufferSize(window, &app.width, &app.height);
    glViewport(0, 0, app.width, app.height);

    if (!app.particles.init() || !app.scene.init(app.particles.boxMin, app.particles.boxMax)) {
        std::cerr << "Initialisation failed (see shader errors above).\n";
        glfwTerminate();
        return 1;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    switchMode(captureMode ? (EffectMode)(captureEffect - 1) : EffectMode::Fountain);
    printControls();

    double lastTime  = glfwGetTime();
    int    fpsFrames = 0;
    float  simulatedTime = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = (float)(now - lastTime);
        lastTime = now;
        if (dt > 0.05f) dt = 0.05f;           // avoid huge jumps after a pause or window drag
        if (captureMode) dt = 1.0f / 60.0f;   // fixed step so captures are repeatable

        if (!app.paused) {
            app.particles.update(dt);
            simulatedTime += dt;
        }

        // ---- render
        glClearColor(0.05f, 0.06f, 0.09f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float aspect = app.height > 0 ? (float)app.width / (float)app.height : 1.0f;
        pm::Mat4 projection = pm::perspective(pm::radians(50.0f), aspect, 0.05f, 200.0f);
        pm::Mat4 view       = app.camera.viewMatrix();

        app.scene.draw(projection * view, app.particles.mode() == EffectMode::Fluid);
        app.particles.draw(view, projection, app.height);

        if (app.screenshotRequested) {
            std::string name = "screenshot_" + std::to_string(app.screenshotNumber++) + ".bmp";
            if (saveScreenshotBMP(name, app.width, app.height)) std::cout << "Saved " << name << "\n";
            app.screenshotRequested = false;
        }
        if (captureMode && simulatedTime >= captureSeconds) {
            glFinish();
            saveScreenshotBMP(captureFile, app.width, app.height);
            std::cout << "Captured " << captureFile << "\n";
            break;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();

        // ---- FPS in the window title
        fpsFrames++;
        static double titleTimer = now;
        if (now - titleTimer >= 0.5) {
            double fps = fpsFrames / (now - titleTimer);
            char title[256];
            std::snprintf(title, sizeof(title),
                          "Particle Systems  |  %s  |  %u particles  |  %.0f FPS  |  wind %s%s",
                          app.particles.modeName(), app.particles.count(), fps,
                          app.particles.wind() ? "on" : "off", app.paused ? "  |  PAUSED" : "");
            glfwSetWindowTitle(window, title);
            titleTimer = now;
            fpsFrames  = 0;
        }
    }

    app.particles.shutdown();
    app.scene.shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
