#version 120

attribute vec4 vertex;
attribute vec2 uv0;

uniform mat4 worldViewProj_matrix;
uniform float sinTime;

varying vec2 vUvSky;
varying vec2 vUvLight;
varying float vZoomFactor;

void main()
{
    gl_Position = worldViewProj_matrix * vertex;

    // sintime_0_2pi está en [-1, 1] -> [0, 1] -> [0.5, 1.0]
    float t = 0.5 * (sinTime + 1.0);
    float zoomFactor = 0.5 + 0.5 * t;
    vZoomFactor = zoomFactor;

    vec2 centered = uv0 - vec2(0.5, 0.5);
    vUvSky = centered * zoomFactor + vec2(0.5, 0.5);
    vUvLight = uv0;
}