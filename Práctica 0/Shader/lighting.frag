#version 330 core

#define NUMBER_OF_POINT_LIGHTS 1

struct Material
{
    // TU CODIGO C++ ENVIA "texture_diffuse1", NO "diffuse"
    sampler2D texture_diffuse1;  // <--- CORREGIDO (Nombre coincidente con Model.h)
    sampler2D texture_specular1; // <--- CORREGIDO
    float shininess;
};

struct DirLight
{
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight
{
    vec3 position;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct SpotLight
{
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

out vec4 color;

uniform vec3 viewPos;
uniform DirLight dirLight;
uniform PointLight pointLights[NUMBER_OF_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform Material material;
uniform int transparency;

// Function prototypes
vec3 CalcDirLight( DirLight light, vec3 normal, vec3 viewDir );
vec3 CalcPointLight( PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir );
vec3 CalcSpotLight( SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir );

void main( )
{
    // --- MODO DEPRUACIÓN: SOLO TEXTURA ---
    // Ignoramos luces y normales. Solo pintamos el pixel de la imagen.
    vec4 texColor = texture(material.texture_diffuse1, TexCoords);
    
    // Si la textura es (0,0,0) [negra], pintaremos MAGENTA brillante para avisar.
    if(texColor.r == 0.0 && texColor.g == 0.0 && texColor.b == 0.0)
    {
         color = vec4(1.0, 0.0, 1.0, 1.0); // Magenta de ERROR
    }
    else
    {
         color = vec4(texColor.rgb, 1.0); // Color real de la imagen
    }
}

//void main( )
//{
//    vec3 norm = normalize( Normal );
//    vec3 viewDir = normalize( viewPos - FragPos );
    
    // Directional lighting
//    vec3 result = CalcDirLight( dirLight, norm, viewDir );

    // Point lights
//    for ( int i = 0; i < NUMBER_OF_POINT_LIGHTS; i++ )
//    {
//        result += CalcPointLight( pointLights[i], norm, FragPos, viewDir );
//    }
    
    // Spot light
//    result += CalcSpotLight( spotLight, norm, FragPos, viewDir );

    // CORREGIDO: El alpha debe ser 1.0 o tomarse del canal alpha de la textura (.a)
    // Antes tenias .rgb en el segundo parametro, lo cual es incorrecto para un vec4.
//    color = vec4( result, 1.0 ); // <--- CORREGIDO (Alpha sólido para evitar errores)
    
    // Si usas transparencia real, cambia la linea de arriba por:
    // color = vec4( result, texture(material.texture_diffuse1, TexCoords).a );

//    if(color.a < 0.1 && transparency==1)
//        discard;
//}

vec3 CalcDirLight( DirLight light, vec3 normal, vec3 viewDir )
{
    vec3 lightDir = normalize( -light.direction );
    // Diffuse shading
    float diff = max( dot( normal, lightDir ), 0.0 );
    // Specular shading
    vec3 reflectDir = reflect( -lightDir, normal );
    float spec = pow( max( dot( viewDir, reflectDir ), 0.0 ), material.shininess );
    
    // Combine results (USANDO EL NUEVO NOMBRE texture_diffuse1)
    vec3 ambient = light.ambient * vec3( texture( material.texture_diffuse1, TexCoords ) ); // <--- CORREGIDO
    vec3 diffuse = light.diffuse * diff * vec3( texture( material.texture_diffuse1, TexCoords ) ); // <--- CORREGIDO
    vec3 specular = light.specular * spec * vec3( texture( material.texture_specular1, TexCoords ) ); // <--- CORREGIDO
    
    return ( ambient + diffuse + specular );
}

vec3 CalcPointLight( PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir )
{
    vec3 lightDir = normalize( light.position - fragPos );
    // Diffuse shading
    float diff = max( dot( normal, lightDir ), 0.0 );
    // Specular shading
    vec3 reflectDir = reflect( -lightDir, normal );
    float spec = pow( max( dot( viewDir, reflectDir ), 0.0 ), material.shininess );
    // Attenuation
    float distance = length( light.position - fragPos );
    float attenuation = 1.0f / ( light.constant + light.linear * distance + light.quadratic * ( distance * distance ) );
    
    // Combine results
    vec3 ambient = light.ambient * vec3( texture( material.texture_diffuse1, TexCoords ) ); // <--- CORREGIDO
    vec3 diffuse = light.diffuse * diff * vec3( texture( material.texture_diffuse1, TexCoords ) ); // <--- CORREGIDO
    vec3 specular = light.specular * spec * vec3( texture( material.texture_specular1, TexCoords ) ); // <--- CORREGIDO
    
    ambient *= attenuation;
    diffuse *= attenuation;
    specular *= attenuation;
    
    return ( ambient + diffuse + specular );
}

vec3 CalcSpotLight( SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir )
{
    vec3 lightDir = normalize( light.position - fragPos );
    // Diffuse shading
    float diff = max( dot( normal, lightDir ), 0.0 );
    // Specular shading
    vec3 reflectDir = reflect( -lightDir, normal );
    float spec = pow( max( dot( viewDir, reflectDir ), 0.0 ), material.shininess );
    // Attenuation
    float distance = length( light.position - fragPos );
    float attenuation = 1.0f / ( light.constant + light.linear * distance + light.quadratic * ( distance * distance ) );
    // Spotlight intensity
    float theta = dot( lightDir, normalize( -light.direction ) );
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp( ( theta - light.outerCutOff ) / epsilon, 0.0, 1.0 );
    
    // Combine results
    vec3 ambient = light.ambient * vec3( texture( material.texture_diffuse1, TexCoords ) ); // <--- CORREGIDO
    vec3 diffuse = light.diffuse * diff * vec3( texture( material.texture_diffuse1, TexCoords ) ); // <--- CORREGIDO
    vec3 specular = light.specular * spec * vec3( texture( material.texture_specular1, TexCoords ) ); // <--- CORREGIDO
    
    ambient *= attenuation * intensity;
    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;
    
    return ( ambient + diffuse + specular );
}