#version 100

precision mediump float;

varying vec3 fragPosition;
varying vec2 fragTexCoord;
varying vec3 fragNormal;

uniform vec3 viewPos;

void main()
{
    vec3 normal = normalize(fragNormal);
    vec3 viewDir = normalize(viewPos - fragPosition);
    vec3 lightDir = normalize(vec3(-0.36, 0.42, -1.0));

    // Tint the crests and reflect more sky at grazing angles
    float height = smoothstep(-0.65, 0.85, fragPosition.y);
    vec3 water = mix(vec3(0.005, 0.14, 0.32), vec3(0.025, 0.79, 0.76), height);
    float fresnel = pow(1.0 - clamp(dot(normal, viewDir), 0.0, 1.0), 3.0);
    float specular = pow(max(dot(reflect(-lightDir, normal), viewDir), 0.0), 160.0);
    vec3 color = mix(water, vec3(0.70, 0.90, 1.0), fresnel) + specular;

    // Fade distant waves into the sky
    float visibility = smoothstep(0.0, 0.60, fragTexCoord.y);
    gl_FragColor = vec4(mix(vec3(0.86, 0.94, 0.99), color, visibility), 1.0);
}
