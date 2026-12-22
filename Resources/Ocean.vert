#version 430


in vec3 vertexPosition;
in vec2 vertexTexCoord;
uniform mat4 mvp;

uniform sampler2D texture0;
uniform sampler2D dispTex;
uniform sampler2D slopeTex;

uniform float u_heightScale;
uniform float u_patchSize;
out float vHeight;
out vec2 vUV;
out vec3 fragPosition;


void main() {

    vec2 uv = vertexPosition.xz / u_patchSize;
    //sample signed height
    float h = textureLod(texture0 , uv , 0.0).r;
    vec2 d = textureLod(dispTex, uv, 0.0 ).rg;


    vec3 pos = vertexPosition;
    pos.x += d.x;
    pos.z += d.y;
    pos.y += h * u_heightScale;

    vHeight = h;
    vUV = uv;
    fragPosition = pos;
    gl_Position = mvp * vec4(pos, 1.0);

}