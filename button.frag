#version 430 core
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D buttonTexture; // the button's label image
uniform bool selected;           // the button of the current view is highlighted

void main()
{
    vec3 color = vec3(texture(buttonTexture, TexCoords));
    if (selected)
        color = color * vec3(1.0, 0.35, 0.35) + vec3(0.35, 0.0, 0.0); // red highlight
    FragColor = vec4(color, 1.0);
}
