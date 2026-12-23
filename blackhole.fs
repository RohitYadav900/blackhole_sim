
#version 330

in vec2 fragTexCoord;
in vec4 fragColor;

out vec4 finalColor;

uniform float iTime;
uniform float iDiskOn;

#define PI 3.14159265359

float hash21(vec2 p)
{
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

float noise(vec2 p)
{
    vec2 i = floor(p);
    vec2 f = fract(p);

    f = f * f * (3.0 - 2.0 * f);

    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));

    return mix(
        mix(a, b, f.x),
        mix(c, d, f.x),
        f.y
    );
}

float fbm(vec2 p)
{
    float value = 0.0;
    float amplitude = 0.5;

    for (int i = 0; i < 5; i++)
    {
        value += noise(p) * amplitude;
        p *= 2.03;
        amplitude *= 0.5;
    }

    return value;
}

void main()
{
    // X: radial disk coordinate
    // Y: angular disk coordinate

    float radius = fragTexCoord.x;
    float angle = fragTexCoord.y * 2.0 * PI;

    float time = iTime;

    // Turbulent gas structures
    float n1 = fbm(vec2(
        angle * 5.0 + time * 0.20,
        radius * 24.0 - time * 0.8
    ));

    float n2 = fbm(vec2(
        angle * 13.0 - time * 0.12,
        radius * 57.0 + time * 0.6
    ));

    float n3 = noise(vec2(
        angle * 32.0 + time * 0.35,
        radius * 115.0
    ));

    float turbulence =
        n1 * 0.48 +
        n2 * 0.34 +
        n3 * 0.18;

    // Spiral structures
    float spiral1 = sin(
        angle * 5.0 - radius * 18.0 + time * 1.4
    );

    float spiral2 = sin(
        angle * 11.0 - radius * 35.0 - time * 0.8
    );

    float spiral3 = sin(
        angle * 17.0 - radius * 53.0 + time * 0.5
    );

    float structure =
        0.72 +
        spiral1 * 0.13 +
        spiral2 * 0.09 +
        spiral3 * 0.04;

    structure *= 0.55 + turbulence * 0.9;

    // Temperature distribution
    float temperature = 1.0 - radius;

    vec3 deepOrange = vec3(0.48, 0.025, 0.002);
    vec3 orange = vec3(1.0, 0.12, 0.008);
    vec3 gold = vec3(1.0, 0.48, 0.10);
    vec3 whiteHot = vec3(1.0, 0.88, 0.65);

    vec3 color = mix(
        deepOrange,
        orange,
        smoothstep(0.02, 0.55, temperature)
    );

    color = mix(
        color,
        gold,
        smoothstep(0.42, 0.82, temperature)
    );

    color = mix(
        color,
        whiteHot,
        smoothstep(0.82, 1.0, temperature)
    );

    // Relativistic-looking Doppler brightness variation
    float doppler = pow(
        clamp(
            1.0 + 0.48 * sin(angle),
            0.22,
            1.8
        ),
        2.6
    );

    // Inner plasma rim
    float innerGlow = exp(-radius * 16.0);

    // Fine bright gas filaments
    float filaments = pow(
        max(
            0.0,
            sin(radius * 170.0 - angle * 8.0 + time * 2.0)
        ),
        10.0
    );

    // Outer turbulence
    float clumps = 0.78 + turbulence * 0.75;

    color *= structure * doppler * clumps;

    color += whiteHot * innerGlow * 0.9;
    color += gold * filaments * 0.25;

    // Emission falls off toward the outer edge
    float brightness =
        0.65 + 0.55 * exp(-radius * 3.0);

    color *= brightness;

    // Emissive HDR-style output
    color *= 2.4;

    // Soft tone mapping
    color = color / (1.0 + color * 0.12);

    finalColor = vec4(color, 1.0) * fragColor * iDiskOn;
}
