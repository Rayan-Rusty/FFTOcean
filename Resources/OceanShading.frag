#version 430
const float PI = 3.14159265;

const vec3 lightDir   = vec3(-0.5, 0.8, -0.3);   // surface -> sun
const vec3 lightColor = vec3(0.8);
const vec3 sunColor   = vec3(1.0, 0.95, 0.8);
const vec3 skyColor   = vec3(0.5, 0.65, 0.85);

const vec3  ambient             = vec3(0.01, 0.04, 0.07);
const vec3  diffuseReflectance  = vec3(0.03, 0.2, 0.35);
const vec3  specularReflectance = vec3(1.0);
const vec3  tipColor            = vec3(0.1, 0.25, 0.22);
const float shininess       = 200.0;
const float fresnelBias     = 0.02;
const float fresnelStrength = 1.0;
const float fresnelPower    = 5.0;
const float tipAttenuation  = 3.0;


const float normalStrength         = 1.0;
const float fresnelNormalStrength  = 0.5;
const float specularNormalStrength = 0.5;


in float vHeight;
in vec2  vWorldXZ;
in vec3  fragPosition;

uniform sampler2D slopeMaps[3];
uniform float u_patchSizes[3];
uniform vec3 u_viewPosition;

out vec4 finalColor;

//Diffuse lighting

float DotClamped(vec3 a, vec3 b)
{
    return clamp(dot(a,b), 0.0 , 1.0);
}

float Diffuse(vec3 normal , vec3 lightDirection)
{
    vec3 norm = normalize(normal);
    vec3 rayDir = normalize(lightDirection);

    float diff = max(dot(norm, rayDir) , 0.0);


    return  diff;
}

vec3 Specular(vec3 normal ,vec3 viewRay , vec3 lightDirection , float specularStrength)
{
    vec3 norm = normalize(normal);
    vec3 L = normalize(lightDirection);
    vec3 reflectDir = reflect(-L, norm);

    float spec = pow(max(dot(viewRay, reflectDir), 0.0), 32);
    vec3 specular = specularStrength * spec * lightColor;
    return specular;
}

vec3 ScaleNormal(vec3 n, float strength) {
    n.xz *= strength;
    return normalize(n);
}

vec3 SkyColor(vec3 dir) {
    vec3 horizon = vec3(0.69, 0.584, 0.40);   // his fog color
    vec3 zenith  = vec3(0.25, 0.4, 0.65);     // my guess
    return mix(horizon, zenith, pow(clamp(dir.y, 0.0, 1.0), 0.5));
}


void main() {

    //PBR
    //lambert diffuse
    vec2 S = vec2(0.0);
    for(int i = 0; i < 3; i++)
            S+= texture(slopeMaps[i] , vWorldXZ / u_patchSizes[i]).rg;


    vec3 N = ScaleNormal(normalize(vec3(-S.x, 1.0, -S.y)), normalStrength);
    vec3 V = normalize(u_viewPosition - fragPosition);
    vec3 L = normalize(lightDir);
    vec3 H = normalize(L + V);

    //lambert diffuse -> subsurface scattering

    //Wi = L
    //Wo = V
    //Wn = N
    // (K1H(Wi * -W0)^4 (0.5 - 0.5(Wi * Wn))^3 -> how much scarttering happens because of wave height
    // rewritten K1 * H (L * - V)^4 * (0.5 - 0.5(L * N))^3
    // K2 * (W0 * Wn)^2 -> how visible the normal is to the camera
    // K2 * (V * N) ^2
    // K3(Wi * Wn) -> lamber cosine law
    // K3 * (L * N)
    // K4Pf -> ambient
    //all is multiplied with scatter color, sun color and bubble color (amvient)



    float ndotl = DotClamped(N,L);
    vec3 diff = lightColor * Diffuse(N,L) *  (diffuseReflectance / PI);

    //shlick Fresnel
    vec3 fresnelNormal = ScaleNormal(N, fresnelNormalStrength);
    float exponential = pow(1.0 - DotClamped(V, fresnelNormal), fresnelPower);
    float R = (exponential + fresnelBias * (1.0 - exponential)) * fresnelStrength;



    //sky and sun reflection
    vec3 reflectDir = reflect(-V , N);
    vec3 sun = sunColor * pow(DotClamped(reflectDir, L) , 500.0);
    vec3 fresnel = (SkyColor(reflectDir) + sun) * R;

    //specular with fresnel
    vec3 specNormal = ScaleNormal(N, specularNormalStrength);
    float spec = pow(DotClamped(specNormal, H) , shininess) * ndotl;
    vec3 specular = lightColor * specularReflectance * spec;

    exponential = pow(1.0 - DotClamped(V, H) , 5.0);
    specular *= exponential + fresnelBias * (1.0 - exponential);


    float height = clamp(vHeight * 0.1, 0.0, 1.0);   // 0.1 depends on your wave height
    vec3 tip = tipColor * pow(height, tipAttenuation);

    vec3 color = ambient + diff + specular + fresnel + tip;
    finalColor = vec4(color, 1.0);



}