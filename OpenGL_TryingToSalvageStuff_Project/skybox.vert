#version 420 core

// NEW: the skybox cube was set up in main.cpp but never drawn because it had no shader.
// The cube is drawn around the camera with only the camera's *rotation* (not its position),
// so the stars always look infinitely far away.

layout (location = 0) in vec3 aPos;

out vec3 texture_direction;

uniform mat4 view;
uniform mat4 projection;

void main()
{
	texture_direction = vec3(aPos.x, aPos.y, -aPos.z); // Cubemaps use a left-handed system, so flip Z.
	mat4 rotation_only = mat4(mat3(view));             // Remove the translation part of the view matrix.
	vec4 pos = projection * rotation_only * vec4(aPos, 1.0);
	gl_Position = pos.xyww;                            // z = w means "as far away as possible".
}
