#version 430 core
// Used for everything drawn flat on the screen: the view buttons, the "E" prompt,
// the captions and the crosshair.
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D buttonTexture; // the image to draw
uniform bool selected;           // the button of the current view is highlighted

void main()
{
    vec4 image = texture(buttonTexture, TexCoords);
    vec3 color = image.rgb;
    if (selected)
        color = color * vec3(1.0, 0.45, 0.45) + vec3(0.35, 0.0, 0.0); // red highlight
    FragColor = vec4(color, image.a); // alpha: the see-through parts stay see-through
}
