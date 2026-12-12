#version 430 core
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D image;

uniform int isActive;
uniform vec3 activeColor;  // look of the button that is on (config.h, section 13)
uniform float activeMix;
uniform float activeAlpha;


void main()
{
    vec4 color = texture(image, TexCoords);

    if (isActive == 1)
    {
        color.rgb = mix(color.rgb, activeColor, activeMix);

        color.a = activeAlpha;
    }


    FragColor = color;
}
