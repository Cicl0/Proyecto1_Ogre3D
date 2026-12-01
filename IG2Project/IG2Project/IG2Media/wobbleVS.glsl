#version 120

attribute vec4 vertex;
attribute vec3 normal;
attribute vec2 uv0;

uniform mat4 worldViewProj_matrix;
uniform float time;
uniform float amp;
uniform float freq;

varying vec2 vUv0;

void main()
{
    vec3 n = normalize(normal);
    float phase = freq * time + dot(vertex.xyz, vec3(2.0, 1.7, 2.3));
    vec3 offset = n * amp * sin(phase);

    vec4 displacedPos = vec4(vertex.xyz + offset, vertex.w);
    gl_Position = worldViewProj_matrix * displacedPos;

    vUv0 = uv0;
}