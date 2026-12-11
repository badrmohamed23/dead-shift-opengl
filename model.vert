#version 430 core
// Same vertex shader as Lab 5 (6_multiple_lights.cpp), plus uvScale so the
// floor and wall textures can repeat instead of being stretched.
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec2 uvScale; // (1,1) for models, bigger for the floor and walls

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoords = aTexCoords * uvScale;

    gl_Position = projection * view * vec4(FragPos, 1.0);
}
