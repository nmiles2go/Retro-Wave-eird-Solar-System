// =============================================================================================
// Vapour Wave Galaxy  -  a weird solar system in OpenGL
// ---------------------------------------------------------------------------------------------
// Visual Studio drop-in version. Replace main.cpp, camera.h, load_model_meshes.h and
// shader_configure.h in your existing project with these, and copy the 3 new shader files next to
// your other shader. Comments that start with "NEW:", "UPDATED:" or "FIX:" mark what changed from
// the original main.cpp. The orbit formulas for every planet are the same as before.
// =============================================================================================

#include <glad/glad.h> // GLAD: https://github.com/Dav1dde/glad ... GLAD 2 also works via the web-service: https://gen.glad.sh/ (leaving all checkbox options unchecked)
#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// OpenGL Mathematics(GLM) ... https://github.com/g-truc/glm/blob/master/manual.md
// ------------------------------------
// GLM Headers
// ------------------
#define GLM_ENABLE_EXPERIMENTAL // NEW: newer GLM versions refuse to compile glm/gtx/... headers without this.
#include <glm/glm.hpp> // Include all GLM core.
	// #include <glm/ext.hpp> // Include all GLM extensions.
#include <glm/gtc/matrix_transform.hpp> // Specific extensions.
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <vector>
#include <string>
#include <iostream>
#include <fstream> // Used in "shader_configure.h" to read the shader text files.
#include <chrono>
#include <cstdlib>    // NEW: exit(), rand(), srand()
#include <ctime>      // NEW: time()
#include <cmath>      // NEW: std::abs()
#include <cstdio>     // NEW: snprintf()

#include "load_model_meshes.h"
#include "shader_configure.h" // Used to create the shaders.
#include "camera.h"           // NEW: the fly-through / follow camera.

#include <irrKlang/irrKlang.h>

float skyboxVertices[] =
{
	//   Coordinates
	-1.0f, -1.0f,  1.0f,//        7--------6
	 1.0f, -1.0f,  1.0f,//       /|       /|
	 1.0f, -1.0f, -1.0f,//      4--------5 |
	-1.0f, -1.0f, -1.0f,//      | |      | |
	-1.0f,  1.0f,  1.0f,//      | 3------|-2
	 1.0f,  1.0f,  1.0f,//      |/       |/
	 1.0f,  1.0f, -1.0f,//      0--------1
	-1.0f,  1.0f, -1.0f
};

unsigned int skyboxIndices[] =
{
	// Right
	1, 2, 6,
	6, 5, 1,
	// Left
	0, 4, 7,
	7, 3, 0,
	// Top
	4, 5, 6,
	6, 7, 4,
	// Bottom
	0, 3, 2,
	2, 1, 0,
	// Back
	0, 1, 5,
	5, 4, 0,
	// Front
	3, 7, 6,
	6, 2, 3
};


// UPDATED: everything the keyboard/mouse can change lives in this namespace.
// "static" here means "only visible inside main.cpp".
namespace InputKeys {
	static Camera camera(glm::vec3(0.0f, 0.0f, 10.0f)); // NEW: replaces camera_position/front/up. -z is into the screen.

	static bool paused = false;      // NEW: P pauses the orbits.
	static float time_scale = 1.0f;  // NEW: [ and ] slow down / speed up time.
	static bool vapour_mode = false; // NEW: V toggles the vapour wave colours.
	static bool music_on = true;     // NEW: M toggles the music.
	static int follow_index = -1;    // NEW: -1 = free camera, otherwise which object we follow.
	static int follow_count = 0;     // How many objects can be followed (set in main).
	static std::vector<bool> object_loaded; // Tab skips objects whose .obj file didn't load.

	static bool mouse_looking = false;   // NEW: true while the right mouse button is held.
	static double last_mouse_x = 0.0, last_mouse_y = 0.0;

	static int window_width = 1280, window_height = 720; // Updated when the window is resized.
}


// Function declarations ("prototypes"): they tell the compiler these functions exist further down.
void Inputs(GLFWwindow* window, float delta_time);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);       // NEW
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);       // NEW
void cursor_position_callback(GLFWwindow* window, double x_pos, double y_pos);           // NEW
void scroll_callback(GLFWwindow* window, double x_offset, double y_offset);              // NEW
void framebuffer_size_callback(GLFWwindow* window, int width, int height);              // NEW
void print_controls();                                                                  // NEW


// NEW: every planet used to have its own copy of this loop. Now there's one function that
// draws any model with any matrix, and each planet just calls it.
// "Model& model" is a *reference*: the function uses the real model instead of copying it.
void draw_model(Model& model, const glm::mat4& model_matrix, unsigned int animate_loc, unsigned int white_texture)
{
	glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(model_matrix)); // Pass rotation matrix to vertex shader.

	for (unsigned int i = 0; i < model.num_meshes; ++i)
	{
		unsigned int texture = model.mesh_list[i].tex_handle;
		if (texture == 0)
			texture = white_texture; // NEW: meshes with no image are drawn plain white instead of black.

		glBindTexture(GL_TEXTURE_2D, texture); // Bind texture for the current mesh.

		glBindVertexArray(model.mesh_list[i].VAO);
		glDrawElements(GL_TRIANGLES, (GLsizei)model.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);
	}
}


// NEW: a list entry for the "follow camera" (Tab / number keys).
struct SpaceObject
{
	std::string name;
	Model* model;     // A *pointer* to the model (its address), so we can check whether it loaded.
	glm::mat4 matrix; // Filled in every frame, so we know where the object currently is.
};


int main()
{
	// (1) GLFW: Initialise & Configure
	// -----------------------------------------
	if (!glfwInit())
		exit(EXIT_FAILURE);

	glfwWindowHint(GLFW_SAMPLES, 4); // Anti-aliasing
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // macOS only supports up to OpenGL 4.1, so this won't run there anyway.
#endif

	const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());

	int monitor_width = mode->width; // Monitor's width.
	int monitor_height = mode->height;

	int window_width = (int)(monitor_width * 0.75f); // Window size will be 75% the monitor's size...
	int window_height = (int)(monitor_height * 0.75f); // ... Cast is simply to silence the compiler warning.

	GLFWwindow* window = glfwCreateWindow(window_width, window_height, "Vapour Wave Galaxy", NULL, NULL);
	// GLFWwindow* window = glfwCreateWindow(window_width, window_height, "Assimp Model Loading - Blender Object Files", glfwGetPrimaryMonitor(), NULL); // Full Screen Mode ("Alt" + "F4" to Exit!)

	if (!window)
	{
		std::cout << "Could not create an OpenGL 4.2 window. Is your graphics driver up to date?\n"; // NEW: say why.
		glfwTerminate();
		exit(EXIT_FAILURE);
	}

	glfwMakeContextCurrent(window); // Set the window to be used and then centre that window on the monitor.
	glfwSetWindowPos(window, (monitor_width - window_width) / 2, (monitor_height - window_height) / 2);

	glfwSwapInterval(1); // Set VSync rate 1:1 with monitor's refresh rate.

	// NEW: tell GLFW which of our functions to call when keys/mouse/window events happen.
	glfwSetKeyCallback(window, key_callback);
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	glfwSetCursorPosCallback(window, cursor_position_callback);
	glfwSetScrollCallback(window, scroll_callback);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	// (2) GLAD: Load OpenGL Function Pointers
	// -------------------------------------------------------
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) // For GLAD 2 use the following instead: gladLoadGL(glfwGetProcAddress)
	{
		glfwTerminate();
		exit(EXIT_FAILURE);
	}

	// NEW: use the real drawable size (it can differ from the window size on high-DPI screens).
	glfwGetFramebufferSize(window, &InputKeys::window_width, &InputKeys::window_height);
	glViewport(0, 0, InputKeys::window_width, InputKeys::window_height);

	glEnable(GL_DEPTH_TEST); // Enabling depth testing allows rear faces of 3D objects to be hidden behind front faces.
	glEnable(GL_MULTISAMPLE); // Anti-aliasing
	glEnable(GL_BLEND); // GL_BLEND for OpenGL transparency which is further set within the fragment shader.
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS); // UPDATED: switched on (was commented out). Hides seams between skybox faces.

	// (3) Compile Shaders Read from Text Files
	// ------------------------------------------------------
	const char* vert_shader = "shader_glsl.vert";
	const char* frag_shader = "shader_glsl_lit.frag"; // UPDATED: new shader with sun lighting + vapour mode. Change back to "shader_glsl.frag" to use your old one.

	Shader main_shader(vert_shader, frag_shader);
	Shader skybox_shader("skybox.vert", "skybox.frag"); // NEW: the skybox needs its own shader.

	main_shader.use();

	unsigned int view_matrix_loc = glGetUniformLocation(main_shader.ID, "view");
	unsigned int projection_matrix_loc = glGetUniformLocation(main_shader.ID, "projection");
	unsigned int camera_position_loc = glGetUniformLocation(main_shader.ID, "camera_position");
	unsigned int light_position_loc = glGetUniformLocation(main_shader.ID, "light_position"); // NEW (lighting)
	unsigned int is_emissive_loc = glGetUniformLocation(main_shader.ID, "is_emissive");       // NEW (the Sun glows)
	unsigned int vapour_mode_loc = glGetUniformLocation(main_shader.ID, "vapour_mode");       // NEW (V key)
	unsigned int time_loc = glGetUniformLocation(main_shader.ID, "time");                     // NEW

	glUniform3f(light_position_loc, 0.0f, 0.0f, 0.0f); // The Sun sits at the centre of the galaxy.

	// UPDATED: we check the engine was actually created before using it, and keep a handle so M can pause the music.
	irrklang::ISoundEngine* soundEngine = irrklang::createIrrKlangDevice();
	irrklang::ISound* music = nullptr;
	if (soundEngine)
		music = soundEngine->play2D("music.wav", true, false, true); // Loop forever, and give us a handle so M can pause it.
	else
		std::cout << "irrKlang: could not start the sound engine, carrying on without music.\n";

	// UPDATED: the view and projection matrices are now calculated every frame inside the main loop
	// (the camera moves, and the window can be resized), so the one-off set-up that was here is gone.

	// Create VAO, VBO, and EBO for the skybox
	unsigned int skyboxVAO, skyboxVBO, skyboxEBO;
	glGenVertexArrays(1, &skyboxVAO);
	glGenBuffers(1, &skyboxVBO);
	glGenBuffers(1, &skyboxEBO);
	glBindVertexArray(skyboxVAO);
	glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, skyboxEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(skyboxIndices), &skyboxIndices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	std::string facesCubemap[6] =
	{
		"Right.jpg",
		"Left.jpg",
		"Top.jpg",
		"Bottom.jpg",
		"Front.jpg",
		"Back.jpg"
	};

	// Creates the cubemap texture object
	unsigned int cubemapTexture;
	glGenTextures(1, &cubemapTexture);
	glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	// These are very important to prevent seams
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

	bool skybox_loaded = true; // NEW: if any face is missing we skip drawing the skybox.

	stbi_set_flip_vertically_on_load(false); // FIX: moved before the loop. It used to run after the first image was already loaded.

	// Cycles through all the textures and attaches them to the cubemap object
	for (unsigned int i = 0; i < 6; i++)
	{
		int width, height, nrChannels;
		unsigned char* data = stbi_load(facesCubemap[i].c_str(), &width, &height, &nrChannels, 0);
		if (data)
		{
			GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB; // FIX: PNGs with transparency have 4 channels, not 3.
			glPixelStorei(GL_UNPACK_ALIGNMENT, 1);                // FIX: image rows whose width isn't a multiple of 4 no longer come out skewed.
			glTexImage2D
			(
				GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
				0,
				format,
				width,
				height,
				0,
				format,
				GL_UNSIGNED_BYTE,
				data
			);
			stbi_image_free(data);
		}
		else
		{
			std::cout << "Failed to load texture: " << facesCubemap[i] << std::endl;
			skybox_loaded = false;
		}
	}

	skybox_shader.use();
	glUniform1i(glGetUniformLocation(skybox_shader.ID, "skybox"), 1); // NEW: the skybox uses texture unit 1, the models use unit 0.
	unsigned int skybox_view_loc = glGetUniformLocation(skybox_shader.ID, "view");
	unsigned int skybox_projection_loc = glGetUniformLocation(skybox_shader.ID, "projection");
	main_shader.use();

	// NEW: a 1x1 white texture for meshes that have no image of their own.
	unsigned int white_texture;
	unsigned char white_pixel[4] = { 255, 255, 255, 255 };
	glGenTextures(1, &white_texture);
	glBindTexture(GL_TEXTURE_2D, white_texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white_pixel);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	// (4) Enter the Main-Loop
	// --------------------------------
	srand((unsigned)time(NULL)); // Initialise random seed.

	// Note: x_spin, y_spin, z_spin and spin_speed are randomised below but nothing uses them yet.
	// They're kept so you can plug them into a rotation if you want a planet to tumble randomly.
	float x_spin = (float)(rand() % 10 + 1); // Generate random number between 1 and 10
	float y_spin = (float)(rand() % 10 + 1);
	float z_spin = (float)(rand() % 10 + 1);
	float spin_speed = 0.1f; //(float)(rand() % 5 + 1); // Cast is simply to silence the compiler warning.

	float spin_vary = 1.0f;
	int spin_dir = 1;
	float sine_var, cos_var;

	unsigned int animate_loc = glGetUniformLocation(main_shader.ID, "animate");


	// https://www.turbosquid.com/Search/3D-Models/free/commercial (Free Models)
	// ----------------------------------------------------------------------------------------
	Model sun("sun.obj");

	Model mercury("mercury.obj");
	Model mars("mars.obj");
	Model earth("earth.obj");
	Model earthnight("earthnight.obj");
	Model clouds("clouds.obj");
	Model jupiter("jupiter.obj");
	Model neptune("neptune.obj");
	Model uranus("uranus.obj");


	Model rishi("rishi.obj");
	Model Rose("Rose.obj");
	Model memeglasses("memeglasses.obj");
	Model knuckles("knuckles.obj");
	Model vapourwave("vapourwave.obj");


	glActiveTexture(GL_TEXTURE0); // Reusing the same texture unit for each model mesh.
	unsigned int image_sampler_loc = glGetUniformLocation(main_shader.ID, "image");
	glUniform1i(image_sampler_loc, 0);

	// NEW: the list of things the follow camera can jump to (Tab / 1-9). The order matters:
	// key 1 = sun, key 2 = mercury, and so on. The matrices are filled in every frame.
	std::vector<SpaceObject> objects = {
		{ "Sun", &sun, glm::mat4(1.0f) }, { "Mercury", &mercury, glm::mat4(1.0f) }, { "Mars", &mars, glm::mat4(1.0f) },
		{ "Earth", &earth, glm::mat4(1.0f) }, { "Earth (night)", &earthnight, glm::mat4(1.0f) }, { "Clouds", &clouds, glm::mat4(1.0f) },
		{ "Jupiter", &jupiter, glm::mat4(1.0f) }, { "Neptune", &neptune, glm::mat4(1.0f) }, { "Uranus", &uranus, glm::mat4(1.0f) },
		{ "Rishi", &rishi, glm::mat4(1.0f) }, { "Rose", &Rose, glm::mat4(1.0f) }, { "Meme glasses", &memeglasses, glm::mat4(1.0f) },
		{ "Knuckles", &knuckles, glm::mat4(1.0f) }
	};
	for (const SpaceObject& object : objects) // NEW: tell the key callback which objects actually loaded.
		InputKeys::object_loaded.push_back(object.model->num_meshes > 0);
	InputKeys::follow_count = (int)objects.size();

	print_controls(); // NEW

	// UPDATED: two clocks now. "real_time" is used for frame timing; "sim_time" is the galaxy's own
	// clock, which can be paused, sped up or slowed down. The orbits use sim_time.
	auto last_frame_time = std::chrono::high_resolution_clock::now();
	float real_time = 0.0f;
	float sim_time = 0.0f;
	int last_title_follow = -2; float last_title_scale = -1.0f; bool last_title_paused = false;

	while (!glfwWindowShouldClose(window)) // Main-Loop
	{
		// NEW: delta_time = seconds since the last frame (about 0.0166 at 60 FPS).
		auto current_frame_time = std::chrono::high_resolution_clock::now();
		float delta_time = std::chrono::duration<float, std::chrono::seconds::period>(current_frame_time - last_frame_time).count();
		last_frame_time = current_frame_time;
		if (delta_time > 0.1f) delta_time = 0.1f; // Don't jump if the window was dragged / the PC stalled.

		real_time += delta_time;
		if (!InputKeys::paused)
			sim_time += delta_time * InputKeys::time_scale;

		float time = sim_time; // The orbit code below was written using "time", so we keep the name.

		glfwPollEvents();
		Inputs(window, delta_time); // UPDATED: moved before drawing so movement shows up the same frame.

		// (5) Randomise the Model's Spinning Speed & Axis
		// ------------------------------------------------------------------
		spin_vary += 0.05f * spin_dir;

		if (spin_vary > 6 || spin_vary < 0)
		{
			spin_dir = -spin_dir; // Reverse the spinning direction.

			x_spin = 1.0f / (rand() % 10 + 1);
			y_spin = 1.0f / (rand() % 10 + 1);
			z_spin = 1.0f / (rand() % 10 + 1);
			spin_speed = (float)(rand() % 50 + 1) / 20;
		}

		sine_var = glm::sin(glm::radians(time * 15));
		cos_var = glm::cos(glm::radians(time * 15));

		// Work out every object's matrix first (same formulas as the original)...
		// -------------------------------------------------------------------------------
		glm::mat4 spinning_mat = glm::rotate(glm::mat4(1.0f), time * glm::radians(10.0f), glm::vec3(1.0f, 1.0f, 1.0f));

		glm::mat4 spinning_mat_mercury = glm::translate(glm::mat4(1.0f), glm::vec3(40.0f * sine_var, 10.0f, 60.0f * cos_var)) * glm::rotate(time * glm::radians(90.0f), glm::vec3(100.0f, 100.0f, 100.0f));
		glm::mat4 spinning_mat_mars = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 50.0f * cos_var, 50.0f * sine_var)) * glm::rotate(time * glm::radians(90.0f), glm::vec3(10.0f, 10.0f, 10.0f));
		glm::mat4 spinning_mat_earth = glm::translate(glm::mat4(1.0f), glm::vec3(80.0f * cos_var, 80.0f * sine_var, 0.0f)) * glm::rotate(time * glm::radians(90.0f), glm::vec3(10.0f, 10.0f, 10.0f));
		glm::mat4 spinning_mat_earthnight = glm::translate(glm::mat4(1.0f), glm::vec3(100.0f * cos_var, 150.0f * sine_var, 100.0f * cos_var)) * glm::rotate(time * glm::radians(90.0f), glm::vec3(10.0f, 10.0f, 10.0f));
		glm::mat4 spinning_mat_clouds = glm::translate(glm::mat4(1.0f), glm::vec3(-100.0f * cos_var, -100.0f * cos_var, 100.0f * sine_var)) * glm::rotate(time * glm::radians(90.0f), glm::vec3(10.0f, 10.0f, 10.0f));
		glm::mat4 spinning_mat_jupiter = glm::translate(glm::mat4(1.0f), glm::vec3(-150.0f * cos_var, 190.0f * sine_var, -180.0f * sine_var)) * glm::rotate(time * glm::radians(10.0f), glm::vec3(1.0f, 1.0f, 1.0f));
		glm::mat4 spinning_mat_neptune = glm::translate(glm::mat4(1.0f), glm::vec3(150.0f * cos_var, -190.0f * sine_var, 180.0f * sine_var)) * glm::rotate(time * glm::radians(40.0f), glm::vec3(1.0f, 1.0f, 0.0f));
		glm::mat4 spinning_mat_uranus = glm::translate(glm::mat4(1.0f), glm::vec3(-120.0f * cos_var, -100.0f * sine_var, 60.0f * cos_var)) * glm::rotate(time * glm::radians(110.0f), glm::vec3(10.0f, 0.0f, 10.0f));

		glm::mat4 spinning_mat_rishi = glm::translate(glm::mat4(1.0f), glm::vec3(10.0f * cos_var, 30.0f * sine_var, -30.0f));
		glm::mat4 spinning_mat_Rose = glm::translate(glm::mat4(1.0f), glm::vec3(120.0f * cos_var, 50.0f * sine_var, 60.0f * cos_var)) * glm::rotate(time * glm::radians(110.0f), glm::vec3(10.0f, 0.0f, 10.0f));
		glm::mat4 spinning_mat_memeglasses = glm::translate(glm::mat4(1.0f), glm::vec3(200.0f * cos_var, 300.0f * sine_var, 150.0f * cos_var)) * glm::rotate(time * glm::radians(110.0f), glm::vec3(0.0f, 0.0f, 10.0f));
		glm::mat4 spinning_mat_knuckles = glm::translate(glm::mat4(1.0f), glm::vec3(400.0f * cos_var, 400.0f * sine_var, 150.0f)) * glm::rotate(time * glm::radians(110.0f), glm::vec3(0.0f, 0.0f, 10.0f));
		glm::mat4 spinning_mat_vapourwave = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -1000.0f));

		// ...then store them so the follow camera knows where everything is.
		glm::mat4 all_matrices[] = { spinning_mat, spinning_mat_mercury, spinning_mat_mars, spinning_mat_earth,
			spinning_mat_earthnight, spinning_mat_clouds, spinning_mat_jupiter, spinning_mat_neptune, spinning_mat_uranus,
			spinning_mat_rishi, spinning_mat_Rose, spinning_mat_memeglasses, spinning_mat_knuckles };
		for (size_t i = 0; i < objects.size(); ++i)
			objects[i].matrix = all_matrices[i];

		// NEW: follow camera. The 4th column of a matrix (matrix[3]) holds its position.
		Camera& camera = InputKeys::camera;
		if (InputKeys::follow_index >= 0)
			camera.follow(glm::vec3(objects[InputKeys::follow_index].matrix[3]));

		// NEW: show what's happening in the window's title bar (only when it changes).
		if (InputKeys::follow_index != last_title_follow || InputKeys::time_scale != last_title_scale || InputKeys::paused != last_title_paused)
		{
			std::string title = "Vapour Wave Galaxy  |  ";
			title += (InputKeys::follow_index >= 0) ? "Following: " + objects[InputKeys::follow_index].name : std::string("Free camera");
			char speed_text[32];
			snprintf(speed_text, sizeof(speed_text), "  |  Time x%g", InputKeys::time_scale); // %g prints 0.125 as "0.125" and 2 as "2".
			title += speed_text;
			if (InputKeys::paused) title += "  (PAUSED)";
			glfwSetWindowTitle(window, title.c_str());
			last_title_follow = InputKeys::follow_index; last_title_scale = InputKeys::time_scale; last_title_paused = InputKeys::paused;
		}

		// UPDATED: view and projection are recalculated every frame now.
		float aspect = (InputKeys::window_height > 0) ? (float)InputKeys::window_width / (float)InputKeys::window_height : 1.0f;
		glm::mat4 view = camera.get_view_matrix();
		glm::mat4 projection = glm::perspective(glm::radians(camera.fov), aspect, 0.1f, 10000.0f);

		// (6) Clear the Screen & Draw Model Meshes
		// ---------------------------------------------------------
		glClearColor(0.30f, 0.55f, 0.65f, 1.0f); // Only visible if the skybox images are missing.
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// NEW: draw the skybox first, without writing depth, so everything else draws on top of it.
		if (skybox_loaded)
		{
			glDepthMask(GL_FALSE);
			glDepthFunc(GL_LEQUAL); // The skybox sits exactly at the far plane (depth 1.0), and the default GL_LESS would reject it.
			skybox_shader.use();
			glUniformMatrix4fv(skybox_view_loc, 1, GL_FALSE, glm::value_ptr(view));
			glUniformMatrix4fv(skybox_projection_loc, 1, GL_FALSE, glm::value_ptr(projection));
			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
			glBindVertexArray(skyboxVAO);
			glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
			glActiveTexture(GL_TEXTURE0);
			glDepthFunc(GL_LESS);
			glDepthMask(GL_TRUE);
		}

		main_shader.use();
		glUniformMatrix4fv(view_matrix_loc, 1, GL_FALSE, glm::value_ptr(view)); // Uniform: Transfer view matrix to vertex shader.
		glUniformMatrix4fv(projection_matrix_loc, 1, GL_FALSE, glm::value_ptr(projection));
		glUniform3fv(camera_position_loc, 1, glm::value_ptr(camera.position)); // FIX: was only sent once, before the camera moved.
		glUniform1i(vapour_mode_loc, InputKeys::vapour_mode ? 1 : 0);
		glUniform1f(time_loc, real_time);

		glUniform1i(is_emissive_loc, 1); // The Sun (and the vapourwave backdrop) light themselves.
		draw_model(sun, spinning_mat, animate_loc, white_texture);
		draw_model(vapourwave, spinning_mat_vapourwave, animate_loc, white_texture);

		glUniform1i(is_emissive_loc, 0); // Everything else is lit by the Sun.
		draw_model(mercury, spinning_mat_mercury, animate_loc, white_texture);
		draw_model(mars, spinning_mat_mars, animate_loc, white_texture);
		draw_model(earth, spinning_mat_earth, animate_loc, white_texture);
		draw_model(earthnight, spinning_mat_earthnight, animate_loc, white_texture);
		draw_model(clouds, spinning_mat_clouds, animate_loc, white_texture);
		draw_model(jupiter, spinning_mat_jupiter, animate_loc, white_texture);
		draw_model(neptune, spinning_mat_neptune, animate_loc, white_texture);
		draw_model(uranus, spinning_mat_uranus, animate_loc, white_texture);

		draw_model(rishi, spinning_mat_rishi, animate_loc, white_texture);
		draw_model(Rose, spinning_mat_Rose, animate_loc, white_texture);
		draw_model(memeglasses, spinning_mat_memeglasses, animate_loc, white_texture);
		draw_model(knuckles, spinning_mat_knuckles, animate_loc, white_texture);

		if (music)
			music->setIsPaused(!InputKeys::music_on); // NEW: M key.

		glfwSwapBuffers(window);
	}

	// (7) Exit the Application
	// ------------------------------
	if (music) music->drop();             // NEW: give irrKlang's memory back.
	if (soundEngine) soundEngine->drop();
	glDeleteProgram(main_shader.ID); // This OpenGL function call is talked about in: shader_configure.h
	glDeleteProgram(skybox_shader.ID);

	/* glfwDestroyWindow(window) // Call this function to destroy a specific window */
	glfwTerminate(); // Destroys all remaining windows and cursors, restores modified gamma ramps, and frees resources.

	exit(EXIT_SUCCESS); // Function call: exit() is a C/C++ function that performs various tasks to help clean up resources.
}

// Keys that are *held down* (movement). Checked every frame.
// UPDATED: movement now follows where the camera is looking, uses the real frame time, and
// Left-Shift actually works (before, "speed" was set *after* moving, then reset next frame).
void Inputs(GLFWwindow* window, float delta_time)
{
	float forward = 0.0f, right = 0.0f, up = 0.0f;

	// handles key inputs
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) forward += 1.0f;
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) forward -= 1.0f;
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) right += 1.0f;
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) right -= 1.0f;
	if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) up += 1.0f;
	if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) up -= 1.0f;

	bool boost = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;

	// Pressing any movement key leaves "follow" mode and gives you back the free camera.
	if ((forward != 0.0f || right != 0.0f || up != 0.0f) && InputKeys::follow_index >= 0)
		InputKeys::follow_index = -1;

	InputKeys::camera.move(forward, right, up, delta_time, boost);
}

// NEW: keys that do something *once* when pressed (toggles). GLFW calls this for us.
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action != GLFW_PRESS)
		return; // Ignore key releases and key-repeat.

	switch (key)
	{
	case GLFW_KEY_ESCAPE:
		glfwSetWindowShouldClose(window, GLFW_TRUE);
		break;
	case GLFW_KEY_P:
		InputKeys::paused = !InputKeys::paused;
		break;
	case GLFW_KEY_RIGHT_BRACKET: // ]
	case GLFW_KEY_EQUAL:         // = / +
	case GLFW_KEY_KP_ADD:
		if (std::abs(InputKeys::time_scale) < 32.0f) // std::abs so this also works when time is reversed (negative).
			InputKeys::time_scale *= 2.0f;
		break;
	case GLFW_KEY_LEFT_BRACKET:  // [
	case GLFW_KEY_MINUS:
	case GLFW_KEY_KP_SUBTRACT:
		if (std::abs(InputKeys::time_scale) > 0.125f)
			InputKeys::time_scale /= 2.0f;
		break;
	case GLFW_KEY_R: // Reverse time: the planets orbit backwards. Weird solar system, after all.
		InputKeys::time_scale = -InputKeys::time_scale;
		break;
	case GLFW_KEY_V:
		InputKeys::vapour_mode = !InputKeys::vapour_mode;
		break;
	case GLFW_KEY_M:
		InputKeys::music_on = !InputKeys::music_on;
		break;
	case GLFW_KEY_TAB: // Cycle through the objects (Shift+Tab goes backwards), skipping any that failed to load.
	{
		int step = (mods & GLFW_MOD_SHIFT) ? -1 : 1;
		int index = InputKeys::follow_index;
		for (int tries = 0; tries < InputKeys::follow_count; ++tries)
		{
			index = (index + step + InputKeys::follow_count) % InputKeys::follow_count; // "%" wraps around to 0 at the end.
			if (InputKeys::object_loaded[index])
			{
				InputKeys::follow_index = index;
				break;
			}
		}
		break;
	}
	case GLFW_KEY_0:
	case GLFW_KEY_F:
		InputKeys::follow_index = -1; // Free camera.
		break;
	case GLFW_KEY_H:
		print_controls();
		break;
	default:
		if (key >= GLFW_KEY_1 && key <= GLFW_KEY_9 && (key - GLFW_KEY_1) < InputKeys::follow_count
			&& InputKeys::object_loaded[key - GLFW_KEY_1])
			InputKeys::follow_index = key - GLFW_KEY_1; // 1 = Sun, 2 = Mercury, ...
		break;
	}
	(void)scancode; // Not used. "(void)" tells the compiler that's on purpose.
}

// NEW: hold the right mouse button to look around.
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
	if (button == GLFW_MOUSE_BUTTON_RIGHT)
	{
		InputKeys::mouse_looking = (action == GLFW_PRESS);
		glfwSetInputMode(window, GLFW_CURSOR, InputKeys::mouse_looking ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
		glfwGetCursorPos(window, &InputKeys::last_mouse_x, &InputKeys::last_mouse_y); // Avoid a big jump on the first move.
	}
	(void)mods;
}

void cursor_position_callback(GLFWwindow* window, double x_pos, double y_pos)
{
	if (InputKeys::mouse_looking)
	{
		float x_offset = (float)(x_pos - InputKeys::last_mouse_x);
		float y_offset = (float)(InputKeys::last_mouse_y - y_pos); // Reversed: screen y goes down, but pitch goes up.
		InputKeys::camera.turn(x_offset, y_offset);
	}
	InputKeys::last_mouse_x = x_pos;
	InputKeys::last_mouse_y = y_pos;
	(void)window;
}

// NEW: mouse wheel zooms (free camera) or moves closer/further (follow camera).
void scroll_callback(GLFWwindow* window, double x_offset, double y_offset)
{
	if (InputKeys::follow_index >= 0)
		InputKeys::camera.change_follow_distance((float)y_offset);
	else
		InputKeys::camera.zoom((float)y_offset);
	(void)window; (void)x_offset;
}

// NEW: keep the picture the right shape when the window is resized.
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	InputKeys::window_width = width;
	InputKeys::window_height = height;
	glViewport(0, 0, width, height);
	(void)window;
}

void print_controls()
{
	std::cout <<
		"\n=========== Vapour Wave Galaxy - Controls ===========\n"
		"  W / A / S / D     Move forward / left / back / right\n"
		"  E / Q             Move up / down\n"
		"  Left Shift        Move faster\n"
		"  Right mouse       Hold and drag to look around\n"
		"  Mouse wheel       Zoom (or distance, when following)\n"
		"  Tab / Shift+Tab   Follow the next / previous object\n"
		"  1 - 9             Follow Sun, Mercury, Mars, Earth, ...\n"
		"  0 or F            Back to the free camera\n"
		"  P                 Pause / resume the orbits\n"
		"  ] or +            Speed time up (x2)\n"
		"  [ or -            Slow time down (/2)\n"
		"  R                 Reverse time\n"
		"  V                 Vapour wave colour mode\n"
		"  M                 Music on / off\n"
		"  H                 Show this list again\n"
		"  Esc               Quit\n"
		"=====================================================\n\n";
}
