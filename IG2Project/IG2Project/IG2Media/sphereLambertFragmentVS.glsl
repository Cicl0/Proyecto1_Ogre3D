#version 120

attribute vec4 vertex;
attribute vec3 normal;
attribute vec2 uv0;

uniform mat4 worldViewProj_matrix;
uniform mat4 world_matrix;

varying vec3 vWorldPos;
varying vec3 vWorldNormal;
varying vec2 vUv0;

void main()
{
    gl_Position = worldViewProj_matrix * vertex;

    vec4 worldPos = world_matrix * vertex;
    vWorldPos = worldPos.xyz;

    // Transformamos la normal al espacio del mundo
    vWorldNormal = normalize((world_matrix * vec4(normal, 0.0)).xyz);
    vUv0 = uv0;
}