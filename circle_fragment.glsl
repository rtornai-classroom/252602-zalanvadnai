#version 330 core
in vec2 LocalPos;
out vec4 FragColor;
uniform vec3 u_centerColor;
uniform vec3 u_borderColor;

void main() {
    float dist = length(LocalPos);
    if (dist > 1.0) discard;
    vec3 finalColor = mix(u_centerColor, u_borderColor, dist);
    FragColor = vec4(finalColor, 1.0);
}