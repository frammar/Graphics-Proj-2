#version 430 core
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D image;
uniform float alpha;   // 1 = fully visible, fades to 0

void main()
{
    vec4 c = texture(image, TexCoords);
    FragColor = vec4(c.rgb, c.a * alpha);
}
