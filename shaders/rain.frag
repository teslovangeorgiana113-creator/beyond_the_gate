#version 410 core

in vec3 fragmentPosEye;

out vec4 fColor;

uniform bool fogEnabled;
uniform float fogDensity;
uniform vec3 fogColor;

void main()
{
    vec3 rainColor = vec3(0.65, 0.75, 0.85);
    float opacity = 0.45;

    if (fogEnabled) {
        float fragmentDistance = length(fragmentPosEye);

        float fogFactor = exp(
            -pow(fragmentDistance * fogDensity, 2.0)
        );

        fogFactor = clamp(fogFactor, 0.0, 1.0);

        rainColor = mix(fogColor, rainColor, fogFactor);

        // Picaturile indepartate devin si mai discrete.
        opacity *= fogFactor;
    }

    fColor = vec4(rainColor, opacity);
}