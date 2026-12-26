#version 430 core
in vec4 vColor;
out vec4 fragColor;

uniform int uStyle;

void main() {
    vec2  c  = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(c, c);
    if (r2 > 1.0) discard;

    if (uStyle == 1) {
        vec3  n     = vec3(c.x, -c.y, sqrt(1.0 - r2));
        vec3  light = normalize(vec3(0.4, 0.7, 0.6));
        float diff  = max(dot(n, light), 0.0);
        float spec  = pow(max(dot(reflect(-light, n), vec3(0.0, 0.0, 1.0)), 0.0), 32.0);
        vec3  col   = vColor.rgb * (0.35 + 0.65 * diff) + vec3(spec * 0.5);
        fragColor = vec4(col, vColor.a);
    } else {
        float soft = 1.0 - r2;
        fragColor = vec4(vColor.rgb, vColor.a * soft * soft);
    }
}
