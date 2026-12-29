#version 430

layout( location = 0 ) in vec3 inputObjectSpacePosition;
layout( location = 1 ) in vec3 inputObjectSpaceNormal;
layout( location = 2 ) in vec2 inputTextureCoords;
layout( location = 3 ) in vec3 inputInstanceTranslation;

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 textureCoords;

uniform mat4 world;
uniform mat4 worldInvTransp;
uniform mat4 viewProj;

void main()
{
    vec4 objectSpacePosition = vec4(inputObjectSpacePosition + inputInstanceTranslation, 1);
    gl_Position = viewProj * world * objectSpacePosition;
    worldPosition  = (world * objectSpacePosition).xyz;
    worldNormal = (worldInvTransp * vec4(inputObjectSpaceNormal, 0)).xyz;

    textureCoords = inputTextureCoords;
}