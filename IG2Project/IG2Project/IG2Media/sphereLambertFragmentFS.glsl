#version 120

varying vec3 vWorldPos;
varying vec3 vWorldNormal;
varying vec2 vUv0;

uniform sampler2D lavaTex;
uniform sampler2D rockTex;
uniform vec3 lightDir;
uniform vec3 lightDiffuse;
uniform vec3 lightAmbient;

void main()
{
    vec3 baseColor;
    vec3 N;

    if (gl_FrontFacing)
    {
        baseColor = texture2D(lavaTex, vUv0).rgb;
        N = normalize(vWorldNormal);
    }
    else
    {
        baseColor = texture2D(rockTex, vUv0).rgb;
        N = -normalize(vWorldNormal);
    }

    // Descarta los fragmentos con componente roja mayor que 0.85 para generar huecos
    if (baseColor.r > 0.85)
    {
        discard;
    }

    // lightDir es la dirección de propagación de la luz (0, -1, 0.2);
    // el vector hacia la luz es -normalize(lightDir)
    vec3 L = normalize(-lightDir);
    float ndotl = max(dot(N, L), 0.0);

    vec3 litColor = baseColor * (lightAmbient + lightDiffuse * ndotl);
    gl_FragColor = vec4(litColor, 1.0);
}
