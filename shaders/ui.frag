#version 430 core
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D image;   // the button picture
uniform int isActive;      // 1 = this button's view is on

void main()
{
    vec4 c = texture(image, TexCoords);
    if (isActive == 1)
    {
        // the button that is on: red and not see-through
        c.rgb = mix(c.rgb, vec3(0.75, 0.05, 0.05), 0.5);
        c.a = 0.95;
    }
    FragColor = c;
}
