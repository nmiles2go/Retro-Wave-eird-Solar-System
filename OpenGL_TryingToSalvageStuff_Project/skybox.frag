#version 420 core

in vec3 texture_direction;
out vec4 fragment_colour;

uniform samplerCube skybox;

void main()
{
	fragment_colour = texture(skybox, texture_direction);
}
