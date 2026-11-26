#version 330 core
#define MAX_LIGHTS 20

in vec2 v_uv;
in vec3 v_normal;
in vec3 v_fragPos;
in vec3 v_worldPos;

out vec4 fragColor;

// ===== MATERIAL =====
uniform int       u_materialType;   // 0=texture,1=ambient,2=diffuse,3=specular
uniform sampler2D u_texture;
uniform vec3      u_color;

// ===== PERLIN (procedural, evaluated in world space like the ray tracer) =====
// u_perlinType is the PerlinClassType value (0 NOISE, 1 TURBULENCE, 2 MARBLE, 3 WOOD,
// 8 WARPED) or -1 when the material is not a supported Perlin texture.
// The tables are the same ones the ray tracer's Perlin object uses.
uniform int       u_perlinType;
uniform float     u_perlinScale;
uniform sampler2D u_perlinGrad;   // 256x1 RGB32F, gradient vectors
uniform sampler2D u_perlinPerm;   // 256x1 RGB32F, permutations x/y/z (as floats)
uniform float     u_shininess;

// ===== LIGHTS =====
uniform vec3  uLightPositions[MAX_LIGHTS];
uniform vec3  uLightColors[MAX_LIGHTS];
uniform float uLightIntensities[MAX_LIGHTS];
uniform int   uNbLights;

// ===== CAMERA =====
uniform vec3 u_viewPos;

// ===== GLOBAL =====
uniform float uAmbient;

uniform bool  uSelected;
uniform vec3  uSelectionTint;


// ===== PERLIN NOISE (port of assets/perlin.cpp) =====
vec3 perlinGrad(int idx) {
    return texelFetch(u_perlinGrad, ivec2(idx, 0), 0).rgb;
}

int perlinHash(ivec3 c) {
    int px = int(texelFetch(u_perlinPerm, ivec2(c.x & 255, 0), 0).r + 0.5);
    int py = int(texelFetch(u_perlinPerm, ivec2(c.y & 255, 0), 0).g + 0.5);
    int pz = int(texelFetch(u_perlinPerm, ivec2(c.z & 255, 0), 0).b + 0.5);
    return px ^ py ^ pz;
}

float perlinNoise(vec3 p) {
    vec3 f = floor(p);
    vec3 w = p - f;
    ivec3 i = ivec3(f);
    vec3 s = w * w * (3.0 - 2.0 * w);   // Hermite cubic

    float accum = 0.0;
    for (int di = 0; di < 2; di++)
    for (int dj = 0; dj < 2; dj++)
    for (int dk = 0; dk < 2; dk++) {
        vec3 g  = perlinGrad(perlinHash(i + ivec3(di, dj, dk)));
        vec3 wv = w - vec3(di, dj, dk);
        float wt = (di == 1 ? s.x : 1.0 - s.x)
                 * (dj == 1 ? s.y : 1.0 - s.y)
                 * (dk == 1 ? s.z : 1.0 - s.z);
        accum += wt * dot(g, wv);
    }
    return accum;
}

float perlinTurbulence(vec3 p, int depth) {
    float accum = 0.0;
    float weight = 1.0;
    for (int i = 0; i < depth; i++) {
        accum += weight * perlinNoise(p);
        weight *= 0.5;
        p *= 2.0;
    }
    return abs(accum);
}

// Linear color of the pattern, same formulas as PerlinTexture::sample
vec3 perlinColor(int type, vec3 p) {
    if (type == 0) {                                   // NOISE
        return vec3(0.5 * (1.0 + perlinNoise(p)));
    } else if (type == 1) {                            // TURBULENCE
        return vec3(perlinTurbulence(p, 7));
    } else if (type == 2) {                            // MARBLE
        return vec3(0.5 * (1.0 + sin(p.z + 10.0 * perlinTurbulence(p, 7))));
    } else if (type == 3) {                            // WOOD
        float r = sqrt(p.x * p.x + p.z * p.z);
        float rings = sin(r * 10.0 + 4.0 * perlinTurbulence(p, 7));
        float val = 0.5 * (1.0 + rings);
        vec3 dark_grain = vec3(0.25, 0.12, 0.04);
        vec3 light_wood = vec3(0.70, 0.45, 0.20);
        return dark_grain + (light_wood - dark_grain) * val;
    } else if (type == 8) {                            // WARPED
        vec3 q = p + 0.5 * vec3(perlinNoise(p),
                                perlinNoise(p + vec3(5.0)),
                                perlinNoise(p + vec3(10.0)));
        return vec3(0.5 * (1.0 + perlinNoise(q)));
    }
    return vec3(0.0);
}

void main() {

    // ===== BASE COLOR =====
    vec3 baseColor;
    if (u_materialType == 0 && u_perlinType >= 0) {
        // Same as Color::toRGB(): gamma 2.2 encode (the 2D texture path stores encoded values)
        vec3 lin = perlinColor(u_perlinType, v_worldPos * u_perlinScale);
        baseColor = pow(clamp(lin, 0.0, 1.0), vec3(1.0 / 2.2));
    } else if (u_materialType == 0) {
        baseColor = texture(u_texture, v_uv).rgb;
    } else {
        baseColor = u_color;
    }

    // ===== AMBIENT ONLY (NO LIGHTING) =====
    if (u_materialType == 1) {
        fragColor = vec4(baseColor * uAmbient, 1.0);
        return;
    }

    // ===== COMMON VECTORS =====
    vec3 N = normalize(v_normal);
    vec3 V = normalize(u_viewPos - v_fragPos);

    vec3 result = vec3(0.0);

    // ===== MULTI-LIGHT LOOP =====
    for (int i = 0; i < uNbLights; i++) {

        vec3 L = normalize(uLightPositions[i] - v_fragPos);
        float dist  = length(uLightPositions[i] - v_fragPos);

        // attenuation
        float atten = 1.0 / (1.0 + 0.02 * dist + 0.005 * dist * dist);
        float inten = uLightIntensities[i] * atten;

        // ===== DIFFUSE =====
        float diff = max(dot(N, L), 0.0);
        vec3 diffuse = diff * uLightColors[i] * inten;

        vec3 specular = vec3(0.0);

        // ===== SPECULAR ONLY IF ENABLED =====
        if (u_materialType == 3) {
            vec3 R = reflect(-L, N);
            float spec = pow(max(dot(V, R), 0.0), u_shininess);
            specular = spec * uLightColors[i] * inten;
        }

        result += diffuse + specular;
    }

    // ===== FINAL COLOR =====
    vec3 ambient    = uAmbient * baseColor;
    vec3 finalColor = ambient + baseColor * (uNbLights == 0 ? vec3(1.0) : result);

    // ===== SELECTION TINT =====
    if (uSelected)
        finalColor = mix(finalColor, uSelectionTint, 0.3);

    fragColor = vec4(finalColor, 1.0);
}