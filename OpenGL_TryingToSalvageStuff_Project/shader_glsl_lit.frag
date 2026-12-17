#version 420 core

// ============================================================================================
// shader_glsl_lit.frag  (NEW - a new fragment shader written
// to match the outputs of your shader_glsl.vert. Your old shader_glsl.frag is not touched.)
// --------------------------------------------------------------------------------------------
// Colours every pixel of every model:
//   1. Look up the texture colour.
//   2. Light it from the Sun (which sits at the centre, 0,0,0) using simple "Blinn-Phong"
//      lighting: ambient (a little light everywhere) + diffuse (faces turned to the sun are
//      brighter) + specular (a shiny highlight).
//   3. If "vapour_mode" is on (press V), tint everything pink/cyan with a glowing rim.
// ============================================================================================

in vec3 vert_pos_varying;      // Untransformed model-space position (not used, kept from the original).
in vec3 vert_pos_transformed;  // World-space position of this pixel.
in vec3 vertex_normal;         // World-space normal (which way the surface faces).
in vec2 texture_coordinates;

out vec4 fragment_colour;

uniform sampler2D image;           // The model's texture (texture unit 0).
uniform vec3 camera_position;
uniform vec3 light_position;       // Where the Sun is.
uniform bool is_emissive;          // true for the Sun: it glows instead of being lit.
uniform bool vapour_mode;          // Press V in the app to toggle.
uniform float time;                // Seconds, used to animate the vapour colours.

void main()
{
	vec4 tex_colour = texture(image, texture_coordinates);
	vec3 colour = tex_colour.rgb;

	if (!is_emissive && length(vertex_normal) > 0.0)
	{
		vec3 normal = normalize(vertex_normal);
		vec3 to_light = normalize(light_position - vert_pos_transformed);
		vec3 to_camera = normalize(camera_position - vert_pos_transformed);
		vec3 halfway = normalize(to_light + to_camera);

		float ambient = 0.18;
		float diffuse = max(dot(normal, to_light), 0.0);
		float specular = pow(max(dot(normal, halfway), 0.0), 32.0) * 0.35;

		colour = colour * (ambient + diffuse) + vec3(specular);
	}

	if (vapour_mode)
	{
		// Pink at the bottom, cyan at the top, slowly scrolling with time.
		float wave = 0.5 + 0.5 * sin(vert_pos_transformed.y * 0.02 + time);
		vec3 tint = mix(vec3(1.0, 0.35, 0.85), vec3(0.25, 0.95, 1.0), wave);

		// "Rim light": edges facing away from the camera glow.
		float rim = 0.0;
		if (length(vertex_normal) > 0.0)
		{
			vec3 to_camera = normalize(camera_position - vert_pos_transformed);
			rim = pow(1.0 - max(dot(normalize(vertex_normal), to_camera), 0.0), 3.0);
		}
		colour = mix(colour, colour * tint * 1.6, 0.6) + tint * rim * 0.8;
	}

	fragment_colour = vec4(colour, tex_colour.a); // Alpha is kept, so GL_BLEND transparency still works.
}
