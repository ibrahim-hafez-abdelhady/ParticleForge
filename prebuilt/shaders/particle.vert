#version 430 core
// Reads particles straight from the SSBO (no vertex buffer needed).
struct Particle {
    vec4 pos;
    vec4 vel;
    vec4 color;
    vec4 data;
    vec4 force;
};
layout(std430, binding = 0) readonly buffer Particles { Particle p[]; };

uniform mat4  uView;
uniform mat4  uProj;
uniform float uPointScale;

out vec4 vColor;

void main() {
    Particle q = p[gl_VertexID];
    vColor = q.color;

    if (q.color.a <= 0.003) {               // invisible: move it outside the screen
        gl_Position  = vec4(2.0, 2.0, 2.0, 1.0);
        gl_PointSize = 1.0;
        return;
    }

    vec4 viewPos = uView * vec4(q.pos.xyz, 1.0);
    gl_Position  = uProj * viewPos;
    // Perspective: far particles get smaller sprites.
    gl_PointSize = max(1.0, uPointScale * q.data.x / max(-viewPos.z, 0.01));
}
