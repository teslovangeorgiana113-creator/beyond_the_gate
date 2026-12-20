#version 410 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec3 fragmentPosEye;

out vec4 fColor;

uniform samplerCube skybox;

uniform vec3 cameraPosition;
uniform vec3 waterColor;
uniform float waterOpacity;
uniform float reflectionStrength;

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
    vec3 N = normalize(worldNormal);

    // Directia incidenta: de la camera spre suprafata
    vec3 I = normalize(worldPosition - cameraPosition);

    // Orientam normala spre partea din care privim (alegem o normala opusa directiei incidente)
    if (dot(N, I) > 0.0) {
        N = -N;
    }
    //R = I - 2(dot(N,I)) * N -> inverseaza componenta vectorului perpendiculara pe suprafata si pastreaza componenta paralela cu ea
    vec3 reflectedDirection = reflect(I, N);
    //reflexia cerului -> Culoarea mediului din directia reflectata
    vec3 reflectedColor = texture(
        skybox,
        reflectedDirection
    ).rgb;

    //culoarea apei
    vec3 surfaceColor = mix(
        waterColor,
        reflectedColor,
        reflectionStrength
    );
   //ceata
   if (fogEnabled) {
        surfaceColor = mix(
           fogColor,
           surfaceColor,
           computeFog()
       );
   }
    //transparenta prin blending cu waterOpacity
    //C_rez = opacity_srs * C_srs + (1-opacity_srs) * C_dest, unde sursa e fragmentul desenat acum, iar destinatia e culoarea deja existenta in fragment -> de aceea e imp sa desenam intai obiectele opace
    fColor = vec4(surfaceColor, waterOpacity);
}