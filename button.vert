#version 430 core
// Draws the on-screen view buttons as flat 2D rectangles.
// Positions are already in screen space (-1..1), so no matrices are needed.
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoords;

out vec2 TexCoords;

uniform vec2 offset; // where this button sits on the screen
uniform vec2 size;   // how big it is

void main()
{
    TexCoords = aTexCoords;
    gl_Position = vec4(offset + aPos * size, 0.0, 1.0);
}
