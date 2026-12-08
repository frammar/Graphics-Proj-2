#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;    // this point's position in the world (to measure distance/direction to the lights)
out vec3 Normal;     // which way the surface faces, in world space
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    // normal matrix: keeps normals pointing the right way even when a model is scaled unevenly
    // (the surgery room is scaled 5.7 x 7 x 5.7)
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoords = aTexCoords;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
