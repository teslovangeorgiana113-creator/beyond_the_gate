#version 410 core

in vec3 fNormal;//nromala in eye space
in vec4 fPosEye;//pozitia fragmentului in eye space
in vec2 fTexCoords;
in vec4 fragPosLightSpace;

out vec4 fColor;

//lighting (directional)
uniform	vec3 lightDir;//directia care indica spre sursa de lumina (sens opus propagarii razelor)
uniform	vec3 lightColor;//culoarea si intensitatea RGB

//lighting kitchen, hallway, bedroom (point)
const int POINT_LIGHT_COUNT = 3;
uniform vec3 pointLightPositionEye[POINT_LIGHT_COUNT];
uniform vec3 pointLightColor[POINT_LIGHT_COUNT];
uniform bool pointLightOn[POINT_LIGHT_COUNT];

//texture
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;

//material
uniform vec3 materialDiffuse;//culoarea de baza a suprafetei
uniform vec3 materialSpecular;//culoarea si intensitatea contributiei speculare
uniform float materialShininess;//exponentul care controleaza concentrarea reflexului

uniform bool hasDiffuseTexture;
uniform bool hasSpecularTexture;

//shadowMap
uniform sampler2D shadowMap;

//fog
uniform bool fogEnabled;
uniform float fogDensity;
uniform vec3 fogColor;

vec3 ambient;
float ambientStrength = 0.2f;
vec3 diffuse;
vec3 specular;
float specularStrength = 0.5f;

//Calculam iluminarea in eye space (sistemul camerei)
void computeLightComponents()
{		
	vec3 cameraPosEye = vec3(0.0f);//in eye coordinates, the viewer is situated at the origin
	
	//transform normal
	//OBS! vertex shader -> interpolare -> fragment shader, dar interpolarea nu garanteaza un vector de lungime 1 -> normalizam iar
	vec3 normalEye = normalize(fNormal);	
	
	//compute light direction
	vec3 lightDirN = normalize(lightDir);
	
	//compute view direction -> de la fragment la camera
	vec3 viewDirN = normalize(cameraPosEye - fPosEye.xyz);//normalize(-fPosEye.xyz)
		
	//compute ambient light -> nivel de iluminare de baza
	ambient = ambientStrength * lightColor;
	
	//compute diffuse light -> depinde de orientarea suprafetei de lumina
	//produsul scalar ne spune cat de bine e orientata suprafata spre sursa de lumina
	diffuse = max(dot(normalEye, lightDirN), 0.0f) * lightColor;
	
	//compute specular light -> produce reflexul luminos, depinde si de observator
	//reflect asteapta directia incidenta -> de la lumina la suprafata
	//R = I - 2(dot(N,I)*N)
	vec3 reflection = reflect(-lightDirN, normalEye);
	//s = max(dot(V,R),0)^n, unde n = exponentul de luciu
	float specCoeff = pow(max(dot(viewDirN, reflection),0.0f),
			max(materialShininess, 1.0f));	
	specular = specularStrength * specCoeff * lightColor;
}

float computeShadow()
{
    //coords NDC in intervalul [-1,1]
    vec3 coords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    //mutam coords in [0,1] -> coords.xy ne indica locul de citire din harta, coords.z adancimea fragmentului
    coords = coords * 0.5 + 0.5;

    if (coords.x < 0.0 || coords.x > 1.0 ||
        coords.y < 0.0 || coords.y > 1.0 ||
        coords.z < 0.0 || coords.z > 1.0) {
        return 0.0;
    }

    float ndotl = max(
        dot(normalize(fNormal), normalize(lightDir)),
        0.0
    );

    //scadem un bias (toleranta mica aplicata comparatiei), pentru a evita shadow acnee
    float bias = max(0.00007 * (1.0 - ndotl), 0.00015);//suprafetele obilce au toleranta mai mare
    //pasul UV corespunzator unui texel
    vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));

    float shadow = 0.0;

    //Percentage-Closer Filtering (pt o vecinatate de 5 x 5 texeli)
    //mediem rezultatele comparatiilor, NU adancimile inainte de comparatie
    for (int x = -2; x <= 2; ++x) {
        for (int y = -2; y <= 2; ++y) {
            float depth = texture(
                shadowMap,
                coords.xy + vec2(x, y) * texelSize
            ).r;

            shadow += coords.z - bias > depth ? 1.0 : 0.0;
        }
    }

    return shadow / 25.0;
}

vec3 computePointLight(int i, vec3 diffuseColor, vec3 specularColor) {
    if (!pointLightOn[i]) {
        return vec3(0.0f);
    }

    vec3 normalEye = normalize(fNormal);

    vec3 toLight = pointLightPositionEye[i] - fPosEye.xyz;
    float distanceToLight = length(toLight);

    vec3 lightDirN = toLight / max(distanceToLight, 0.0001f);
    vec3 viewDirN = normalize(-fPosEye.xyz);

    float diffuseFactor = max(dot(normalEye, lightDirN), 0.0f);

    float specularFactor = 0.0f;
    //Daca suprafata e orientata spre sursa, doar atunci calculam si speculara
    if (diffuseFactor > 0.0f) {
        vec3 reflection = reflect(-lightDirN, normalEye);

        specularFactor = pow(
            max(dot(viewDirN, reflection), 0.0f),
            max(materialShininess, 1.0f)
        );
    }
    //atenuarea reduce lumina cu distanta
    float attenuation = 1.0f / (
        1.0f
        + 0.14f * distanceToLight
        + 0.07f * distanceToLight * distanceToLight
    );

    vec3 pointDiffuse =
        diffuseFactor * diffuseColor * pointLightColor[i];

    vec3 pointSpecular =
        specularStrength * specularFactor
        * specularColor * pointLightColor[i];
    //contributia fixa a unui bec
    float intensity = 2.0f;

    return intensity * attenuation
        * (pointDiffuse + pointSpecular);
}

float computeFog()
{
    //Camera se afla in centru in coordonatele camerei, vrem distanta de la ea la fragment
    float fragmentDistance = length(fPosEye.xyz);

    float fogFactor = exp(
        -pow(fragmentDistance * fogDensity, 2.0)
    );

    return clamp(fogFactor, 0.0, 1.0);
}

void main()
{
    computeLightComponents();

    // Fara imagine, folosim culoarea materialului din MTL
    vec3 diffuseColor = materialDiffuse;

    if (hasDiffuseTexture) {
	//Esantioneaza textura difuza la coordonatele UV ale fragmentului curent
    	vec4 textureColor = texture(diffuseTexture, fTexCoords);
    //Daca transaprenta e mai mica decat 0.5, eliminam fragmentul, inclusiv scrierea lui in z-buffer
    if (textureColor.a < 0.5f) {
        discard;
    }

    diffuseColor = textureColor.rgb;
   }

    vec3 specularColor = materialSpecular;

    if (hasSpecularTexture) {
        specularColor = texture(specularTexture, fTexCoords).rgb;
    }

    // Lumina ambientă o foloseste aceeasi culoare de baza
    ambient *= diffuseColor;//C_amb = 0.2*C_lumina*C_suprafata
    diffuse *= diffuseColor;//C_difuz = max(dot(N,L),0)*C_lumina*C_suprafata
    specular *= specularColor;//C_spec = 0.5 * max(dot(V,R),0)^n * C_lumina * C_specMaterial 

    float shadow = computeShadow();
    
    //factorul de umbra atenueaza difuzul si specularul soarelui
    vec3 color = ambient
    + (1.0f - shadow) * (diffuse + specular);
    
    //culoarea pt fiecare bec
    //daca 2 becuri influenteaza acelasi fragment, contributiile se insumeaza
    for (int i = 0; i < POINT_LIGHT_COUNT; i++) {
    	color += computePointLight(i, diffuseColor, specularColor);
    }

    //Limitam superior fiecare canal RGB
    vec3 finalColor = min(color, vec3(1.0));

    if (fogEnabled) {
    	float fogFactor = computeFog();

    	finalColor = mix(
        	fogColor,
        	finalColor,
        	fogFactor
    	);
     }
     //C_final = (1-f)C_fog+f*C_obiect
     fColor = vec4(finalColor, 1.0);
}