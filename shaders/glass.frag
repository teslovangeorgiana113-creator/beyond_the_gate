#version 410 core

in vec3 fragmentPosEye;

out vec4 fColor;

uniform vec3 glassColor;
uniform float glassOpacity;

uniform bool fogEnabled;
uniform float fogDensity;
uniform vec3 fogColor;

float computeFog()
{
    float fragmentDistance = length(fragmentPosEye);

    float fogFactor = exp(
        -pow(fragmentDistance * fogDensity, 2.0)
    );

    return clamp(fogFactor, 0.0, 1.0);
}

void main()
{
    vec3 surfaceColor = glassColor;

    if (fogEnabled) {
        surfaceColor = mix(
            fogColor,
            surfaceColor,
            computeFog()
        );
    }

    fColor = vec4(surfaceColor, glassOpacity);
}