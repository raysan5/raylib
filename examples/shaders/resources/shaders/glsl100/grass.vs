#version 100

attribute vec3 vertexPosition;
attribute vec2 vertexTexCoord;
attribute vec3 vertexNormal;
attribute vec4 vertexColor;

uniform mat4 mvp;
uniform float time;
uniform vec4 rootColor;

// Inputs of the default fragment shader
varying vec2 fragTexCoord;
varying vec4 fragColor;

void main()
{
    float height = vertexTexCoord.y;

    // Wind depends on position, otherwise all the blades would move together
    // Gusts are slow and cross the whole field, flutter is a fast and small movement
    float gust = sin(time*1.8 - vertexPosition.x*0.9 - vertexPosition.z*0.5);
    float flutter = sin(time*5.0 + vertexPosition.x*4.0 + vertexPosition.z*7.0);
    float bend = 0.10 + 0.10*gust + 0.02*flutter;

    // Only tips move, they also drop a little in Y, otherwise bending would stretch the blades
    vec3 position = vertexPosition + vec3(bend, -0.3*bend, 0.5*bend)*height;

    // Blades are only a few pixels wide, so light per vertex looks almost the same as per pixel
    vec3 lightDir = normalize(vec3(0.8, 0.7, 0.3));
    float light = 0.45 + 0.75*max(dot(vertexNormal, lightDir), 0.0);

    // Dark roots look like shadows between the blades
    fragColor = vec4(mix(rootColor.rgb, vertexColor.rgb*light, height), 1.0);
    fragTexCoord = vertexTexCoord;

    gl_Position = mvp*vec4(position, 1.0);
}
