#version 430

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 textureCoords;

out vec4 outputColor;

uniform sampler2D textureImage;

uniform vec3 cameraPosition;

vec4 lightPosition = vec4( 50.0, 50.0, 50.0, 0.0);
vec3 La = vec3(0.0, 0.0, 0.0 );
vec3 Ld = vec3(1.0, 1.0, 1.0 );
vec3 Ls = vec3(1.0, 1.0, 1.0 );
float lightConstantAttenuation    = 1.0;
float lightLinearAttenuation      = 0.0;
float lightQuadraticAttenuation   = 0.0;
vec3 Ka = vec3( 1.0 );
vec3 Kd = vec3( 1.0 );
vec3 Ks = vec3( 1.0 );

float Shininess = 20.0;

float indicatorFactor   = 0.0;
vec3  indicatorColor    = vec3(1.0,0.0,1.0);
bool  isIndicatorLocal  = false;
vec2  indicatorPosition = vec2(0.5,0.5);
float indicatorR        = 0.25;

struct LightProperties
{
    vec4 pos;
    vec3 La;
    vec3 Ld;
    vec3 Ls;
    float constantAttenuation;
    float linearAttenuation;
    float quadraticAttenuation;
};

struct MaterialProperties
{
    vec3 Ka;
    vec3 Kd;
    vec3 Ks;
    float Shininess;
};

vec3 lighting(LightProperties light, vec3 position, vec3 normal, MaterialProperties material)
{
    
    vec3 ToLight;
    float Attenuation = 1.0;
    
    if ( light.pos.w == 0.0 )
    {
        ToLight    = light.pos.xyz;

    }
    else
    {
        ToLight    = light.pos.xyz - position;
        
        float LightDistance = length(ToLight);
        
        Attenuation = 1.0 / ( light.constantAttenuation + light.linearAttenuation * LightDistance + light.quadraticAttenuation * LightDistance * LightDistance);
    }
    ToLight = normalize(ToLight);
    
    vec3 Ambient = light.La * material.Ka;

    float DiffuseFactor = max(dot(ToLight,normal), 0.0) * Attenuation;
    vec3 Diffuse = DiffuseFactor * light.Ld * material.Kd;
    
    vec3 viewDir = normalize( cameraPosition - position ); // Direction from the fragment to the camera.
    vec3 reflectDir = reflect( -ToLight, normal ); // Perfect reflection direction.
    
    float SpecularFactor = pow(max( dot( viewDir, reflectDir) ,0.0), material.Shininess) * Attenuation;
    vec3 Specular = SpecularFactor * light.Ls * material.Ks;

    return Ambient + Diffuse + Specular;
}

void main()
{
    vec3 normal = normalize( worldNormal );

    LightProperties light;
    light.pos = lightPosition;
    light.La = La;
    light.Ld = Ld;
    light.Ls = Ls;
    light.constantAttenuation = lightConstantAttenuation;
    light.linearAttenuation = lightLinearAttenuation;
    light.quadraticAttenuation = lightQuadraticAttenuation;

    MaterialProperties material;
    material.Ka = Ka;
    material.Kd = Kd;
    material.Ks = Ks;
    material.Shininess = Shininess;

    vec3 shadedColor = lighting(light, worldPosition, normal, material);
    outputColor = vec4(shadedColor, 1) * texture(textureImage, textureCoords);
}