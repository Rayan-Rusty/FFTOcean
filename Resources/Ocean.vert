#version 430


in vec3 vertexPosition;
in vec2 vertexTexCoord;
uniform mat4 mvp;
uniform mat4 matModel;
uniform sampler2D heightMaps[3];
uniform sampler2D dispMaps[3];
uniform float u_patchSizes[3];
uniform int u_cascadeCount;
uniform float u_heightScale;
uniform int u_useDisp;
out float vHeight;
out vec2 vWorldXZ;
out vec3 fragPosition;


void main() {
    vec2 worldXZ = (matModel * vec4(vertexPosition, 1.0)).xz;

    float h = 0.0;
    vec2 d = vec2(0.0);
    for (int i = 0; i < u_cascadeCount; ++i) {
        vec2 uv = worldXZ / u_patchSizes[i];
        h += textureLod(heightMaps[i], uv, 0.0).r;
        if (u_useDisp != 0) d += textureLod(dispMaps[i], uv, 0.0).rg;
    }

    vec3 pos = vertexPosition + vec3(d.x, h * u_heightScale, d.y);

    vHeight = h * u_heightScale;
    vWorldXZ = worldXZ;
    fragPosition = (matModel * vec4(pos, 1.0)).xyz;
    gl_Position = mvp * vec4(pos, 1.0);

}