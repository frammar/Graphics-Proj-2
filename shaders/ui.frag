#version 430 core
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D image;   // the button picture
uniform int isActive;      // 1 = this button's view is on
uniform vec3 activeColor;  // look of the button that is on (config.h, section 13)
uniform float activeMix;
uniform float activeAlpha;

void main()
{
    vec4 c = texture(image, TexCoords);
    if (isActive == 1)
    {
        // the button that is on: red and not see-through
        c.rgb = mix(c.rgb, activeColor, activeMix);
        c.a = activeAlpha;
    }
    FragColor = c;
}
