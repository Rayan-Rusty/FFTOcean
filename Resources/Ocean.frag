#version 430

const float PI = 3.14159265;

const vec3 lightDir   = vec3(-0.5, 0.8, -0.3);   // surface -> sun
const vec3 lightColor = vec3(0.8);
const vec3 sunColor   = vec3(1.0, 0.95, 0.8);
const vec3 skyColor   = vec3(0.5, 0.65, 0.85);


//parameters

uniform float normalStrength         = 1.0;
uniform float roughness              = 0.2;

// fresnel
uniform float fresnelStrength        = 1.0;
uniform float fresnelBias            = 0.02;
uniform float fresnelPower           = 5.0;
uniform float fresnelNormalStrength  = 1.0;

// specular
uniform float specularStrength       = 1.0;
uniform float specularNormalStrength = 1.0;

// scatter
uniform float peakScatterStrength    = 4.0;
uniform float scatterStrength        = 0.5;
uniform float tipAttenuation         = 0.0;

// sky
uniform float skyStrength            = 0.2;

in float vHeight;
in vec2  vWorldXZ;
in vec3  fragPosition;

uniform sampler2D slopeMaps[3];
uniform float u_patchSizes[3];
uniform sampler2D foamMaps[3];
uniform int u_cascadeCount = 3;
uniform int u_useNormals = 1;

uniform vec3  u_foamColor = vec3(1.0, 1.0, 1.0);

uniform vec3 u_viewPosition;

out vec4 finalColor;

uniform int   u_debug = 0;
uniform float u_exposure = 1.0;
uniform sampler2D heightMaps[3];
uniform vec3 u_sunDir = vec3(0.252, 0.195, -0.948);

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i),               hash(i + vec2(1, 0)), f.x),
               mix(hash(i + vec2(0, 1)),  hash(i + vec2(1, 1)), f.x), f.y);
}


float DotClamped(vec3 a, vec3 b)
{
    return clamp(dot(a,b), 0.0 , 1.0);
}


vec3 ScaleNormal(vec3 n, float strength) {
    n.xz *= strength;
    return normalize(n);
}

vec3 fresnelSchlick(float cosTheta , vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}


float DistributionGGX(vec3 N , vec3 H , float roughness)
{
    float a      = roughness * roughness;
    float a2     = a * a;
    float NdotH  = max(dot(N,H), 0.0);
    float NDotH2 = NdotH * NdotH;

    float num    = a2;
    float denom  = (NDotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return num / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0);
    float k = (r*r) / 8.0;

    float num   = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return num / denom;
}
float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2  = GeometrySchlickGGX(NdotV, roughness);
    float ggx1  = GeometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}

float SmithBeckmann(vec3 H, vec3 S, float a0) {
    float d = clamp(dot(H, S), 0.001, 0.9999);
    float a = d / (a0 * sqrt(1.0 - d * d));
    return a < 1.6 ? (1.0 - 1.259*a + 0.396*a*a) / (3.535*a + 2.181*a*a) : 0.0;
}
vec3 SkyColor(vec3 dir) {
    vec3 horizon = vec3(0.69, 0.584, 0.40);
    vec3 zenith  = vec3(0.25, 0.4, 0.65);
    return mix(horizon, zenith, pow(clamp(dir.y, 0.0, 1.0), 0.5));
}
void main() {

    //Moving to PBR
    // reference used and explanation (I really reccomed this !! ) -> https://learnopengl.com/PBR/Lighting


    //halfway Vector
    // h = L + V / || L+V ||

    //light turns into refraction and reflection


    //Subsruface scattering as done in SOT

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


    //Render equation  or reflectance equation
    // Lo(p,ωo)=∫Ωfr(p,ωi,ωo)Li(p,ωi)n⋅ωidωi

    //radiant flux

    //solid angle = ω
    //Radiant intensity = I = d * radiant flux / d * ω
    //radiance = d^2 * raidant flux / d* A * d * ω * cos(angle)

    //float cosTheta = dot(lightDir, N);

    //irradience =  Lo(p,ωo)=∫Ωfr(p,ωi,ωo)Li(p,ωi)n⋅ωid



    //BRDF = bidirectional reflective  distribution function
    vec2 sl[3] = vec2[](vec2(0.0), vec2(0.0), vec2(0.0));
    vec2 S              = vec2(0.0);
    for (int i = 0; i < u_cascadeCount; i++) {
        sl[i]           = texture(slopeMaps[i], vWorldXZ / u_patchSizes[i]).rg;
        S               += sl[i];
    }
    vec3 N              = vec3(0.0, 1.0, 0.0);
    if (u_useNormals != 0)
    N               = ScaleNormal(normalize(vec3(-S.x, 1.0, -S.y)), normalStrength);;
    vec3 V              = normalize(u_viewPosition - fragPosition);


    vec3 L              = normalize(u_sunDir);
    vec3 H              = normalize(L + V);
    vec3 sunIrr         = vec3(1.0, 0.694, 0.32);
    vec3 water          = vec3(0.016, 0.0736, 0.16);
    vec3 bubble         = vec3(0.0, 0.02, 0.016);
    float a             = roughness;
    float NdotL         = DotClamped(N, L);
    float lightMask     = SmithBeckmann(H, L, a);
    float G             = 1.0 / (1.0 + lightMask + SmithBeckmann(H, V, a));

    vec3 Nf             = ScaleNormal(N, fresnelNormalStrength);
    float F             = fresnelBias + (1.0 - fresnelBias) * pow(1.0 - DotClamped(Nf, V), fresnelPower * exp(-2.69 * a)) / (1.0 + 22.7 * pow(a, 1.5));
    F                   = clamp(F * fresnelStrength, 0.0, 1.0);

    vec3 Ns             = ScaleNormal(N, specularNormalStrength);
    float nh2           = pow(max(dot(Ns, H), 0.0001), 2.0);
    float D             = exp((nh2 - 1.0) / (a * a * nh2)) / (PI * a * a * nh2 * nh2);
    vec3 specular       = sunIrr * F * G * D / (4.0 * L.y) * DotClamped(Ns, L) * specularStrength;


    float h             = max(vHeight, 0.0);
    h                   *= pow(clamp(h / 3.0, 0.001, 1.0), tipAttenuation);
    float k1            = peakScatterStrength * h * pow(DotClamped(L, -V), 4.0) * pow(0.5 - 0.5 * dot(L, N), 3.0);
    float k2            = scatterStrength * pow(DotClamped(V, N), 2.0);
    vec3 scatter        = (k1 + k2) * water * sunIrr / (1.0 + lightMask) + (0.5 * NdotL * water + bubble) * sunIrr;

    vec3 env            = SkyColor(reflect(-V, N)) * 0.2;

    vec3 spec           = (1.0 - 0.0) * specular;          // sun specular only
    vec3 scat           = (1.0 - F) * scatter;             // scatter only
    vec3 envC           = F * env;                         // sky reflection only
    vec3 color          = scat + spec + envC;

    float foam = 0.0;

    for (int i = 0; i < u_cascadeCount; i++)
    foam += texture(foamMaps[i], vWorldXZ / u_patchSizes[i]).r;
    foam = clamp(foam, 0.0, 1.0);

    float n = 0.65 * noise(vWorldXZ * 1.5) + 0.35 * noise(vWorldXZ * 4.0);
    foam = smoothstep(n, n + 0.2, foam * 1.2);

    foam *= clamp(1.0 - length(u_viewPosition - fragPosition) / 400.0, 0.0, 1.0);

    vec3 foamLit = u_foamColor * (0.3 + 0.7 * NdotL) * sunIrr;
    color = mix(scat + spec * (1.0 - foam) + envC * (1.0 - foam), foamLit, foam);

    float k3            = 0.5 * NdotL;
    vec3 dbg            = color;
    switch (u_debug) {
        case 1:  dbg = N * 0.5 + 0.5; break;                       // normals
        case 2:  dbg = vec3((1.0 - N.y) * 10.0); break;            // slope amount
        case 3:  dbg = vec3(sl[0] * 2.0 + 0.5, 0.5); break;        // cascade 0 slopes
        case 4:  dbg = vec3(sl[1] * 20.0 + 0.5, 0.5); break;          // amplified
        case 5:  dbg = vec3(sl[2] * 20.0 + 0.5, 0.5); break;          // amplified
        case 6:  dbg = u_patchSizes[0] > 0.0 ? vec3(u_patchSizes[0], u_patchSizes[1], u_patchSizes[2]) / 1024.0 : vec3(1.0, 0.0, 1.0); break; // all 3 channels lit = OK
        case 7:  dbg = vec3(vHeight * 0.1 + 0.5); break;           // height
        case 8:  dbg = vec3(F); break;                             // Fresnel
        case 9:  dbg = spec; break;                                // specular only
        case 10: dbg = scat * 5.0; break;                          // scatter only
        case 11: dbg = vec3(k1 * 10.0, k2, k3); break;             // R=k1, G=k2, B=k3
        case 12: dbg = envC; break;                                // sky only
        case 13: dbg = vec3(D * 0.01); break;                      // specular lobe size
        case 14: dbg = vec3(textureLod(slopeMaps[0], vWorldXZ / u_patchSizes[0], 3.0).rg * 2.0 + 0.5, 0.5); break;
        case 15: dbg = vec3(length(sl[0]), length(sl[1]), length(sl[2])) * 2.0; break;                       // N·L
        case 16: { finalColor = vec4(D / 60.0, F, G, 1.0); return; }
        case 17: { finalColor = vec4(max(dot(N, H), 0.0), NdotL, specular.r / (1.0 + specular.r), 1.0); return; }
        case 18: dbg = vec3(foam); break;
    }
    if (u_debug == 0 || u_debug >= 9 && u_debug <= 13)
    dbg = 1.0 - exp(-dbg * u_exposure);   // tonemap the HDR views
    finalColor = vec4(pow(dbg, vec3(1.0 / 2.2)), 1.0);

}