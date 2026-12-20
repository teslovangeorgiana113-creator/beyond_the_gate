#version 410 core
in vec2 fTexCoords;
uniform sampler2D diffuseTexture;
uniform bool hasDiffuseTexture;
void main() {
    //Same leaf/grass cutout as the color pass: no rectangular shadows
    if (hasDiffuseTexture && texture(diffuseTexture, fTexCoords).a < 0.5) {
        discard;
    }
}
