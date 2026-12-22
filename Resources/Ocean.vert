#version 430


in vec3 vertexPosition;
in vec2 vertexTexCoord;
uniform mat4 mvp;

uniform sampler2D heightMaps[3];
uniform sampler2D dispMaps[3];
uniform float u_patchSizes[3];

uniform float u_heightScale;
out float vHeight;
out vec2 vWorldXZ;
out vec3 fragPosition;


void main() {

    float h = 0.0;
    vec2 d = vec2(0.0);
    for (int i = 0; i < 3; ++i) {
        vec2 uv = vertexPosition.xz / u_patchSizes[i];
        h += textureLod(heightMaps[i], uv, 0.0).r;
        d += textureLod(dispMaps[i], uv, 0.0).rg;
    }


    vec3 pos = vertexPosition;
    pos.x += d.x;
    pos.z += d.y;
    pos.y += h * u_heightScale;

    vHeight = h;
    vWorldXZ = vertexPosition.xz;
    fragPosition = pos;
    gl_Position = mvp * vec4(pos, 1.0);

}