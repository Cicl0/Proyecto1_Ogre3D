#version 120

varying vec2 vUv0;

uniform sampler2D lavaTex;

void main()
{
    vec3 texColor = texture2D(lavaTex, vUv0).rgb;
    gl_FragColor = vec4(texColor, 1.0);
}