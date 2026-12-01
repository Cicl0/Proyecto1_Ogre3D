#version 120

varying vec2 vUvSky;
varying vec2 vUvLight;
varying float vZoomFactor;

uniform sampler2D skyTex;
uniform sampler2D lightMapTex;
uniform float auxTime;

void main()
{
    vec3 sky = texture2D(skyTex, vUvSky).rgb;
    vec3 light = texture2D(lightMapTex, vUvLight).rgb;

    // Usamos auxTime y vZoomFactor para modular el brillo
    float factor = clamp(vZoomFactor * (0.85 + 0.15 * sin(auxTime)), 0.3, 1.8);
    vec3 finalColor = (sky + sky * light) * factor;

    gl_FragColor = vec4(finalColor, 1.0);
}