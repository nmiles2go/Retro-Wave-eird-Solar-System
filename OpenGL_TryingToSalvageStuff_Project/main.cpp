#include <glad/glad.h> // GLAD: https://github.com/Dav1dde/glad ... GLAD 2 also works via the web-service: https://gen.glad.sh/ (leaving all checkbox options unchecked)
#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// OpenGL Mathematics(GLM) ... https://github.com/g-truc/glm/blob/master/manual.md
// ------------------------------------
// GLM Headers
// ------------------
#include <glm/glm.hpp> // Include all GLM core.
	// #include <glm/ext.hpp> // Include all GLM extensions.
#include <glm/gtc/matrix_transform.hpp> // Specific extensions.
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <vector>
#include <iostream>
#include <fstream> // Used in "shader_configure.h" to read the shader text files.
#include<chrono>

#include "load_model_meshes.h"
#include "shader_configure.h" // Used to create the shaders.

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



namespace InputKeys {
	static glm::vec3 camera_position(0.0f, 0.0f, 10.0f); // -z is into the screen.	
	static glm::vec3 camera_front(0.0f, 0.0f, -1.0f);
	static glm::vec3 camera_target(0.0f, 0.0f, 0.0f);
	static glm::vec3 camera_up(0.0f, 1.0f, 0.0f);


}


void Inputs(GLFWwindow* window);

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

	const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());

	int monitor_width = mode->width; // Monitor's width.
	int monitor_height = mode->height;

	int window_width = (int)(monitor_width * 0.75f); // Window size will be 75% the monitor's size...
	int window_height = (int)(monitor_height * 0.75f); // ... Cast is simply to silence the compiler warning.

	GLFWwindow* window = glfwCreateWindow(window_width, window_height, "Vapour Wave Galaxy", NULL, NULL);
	// GLFWwindow* window = glfwCreateWindow(window_width, window_height, "Assimp Model Loading - Blender Object Files", glfwGetPrimaryMonitor(), NULL); // Full Screen Mode ("Alt" + "F4" to Exit!)

	if (!window)
	{
		glfwTerminate();
		exit(EXIT_FAILURE);
	}

	glfwMakeContextCurrent(window); // Set the window to be used and then centre that window on the monitor. 
	glfwSetWindowPos(window, (monitor_width - window_width) / 2, (monitor_height - window_height) / 2);

	glfwSwapInterval(1); // Set VSync rate 1:1 with monitor's refresh rate.

	// (2) GLAD: Load OpenGL Function Pointers
	// -------------------------------------------------------
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) // For GLAD 2 use the following instead: gladLoadGL(glfwGetProcAddress)
	{
		glfwTerminate();
		exit(EXIT_FAILURE);
	}

	glEnable(GL_DEPTH_TEST); // Enabling depth testing allows rear faces of 3D objects to be hidden behind front faces.
	glEnable(GL_MULTISAMPLE); // Anti-aliasing
	glEnable(GL_BLEND); // GL_BLEND for OpenGL transparency which is further set within the fragment shader. 
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	// (3) Compile Shaders Read from Text Files
	// ------------------------------------------------------
	const char* vert_shader = "shader_glsl.vert";
	const char* frag_shader = "shader_glsl.frag";

	

	Shader main_shader(vert_shader, frag_shader);

	
	main_shader.use();
;

	unsigned int view_matrix_loc = glGetUniformLocation(main_shader.ID, "view");
	unsigned int projection_matrix_loc = glGetUniformLocation(main_shader.ID, "projection");
	unsigned int camera_position_loc = glGetUniformLocation(main_shader.ID, "camera_position");

	irrklang::ISoundEngine* soundEngine = irrklang::createIrrKlangDevice();
	soundEngine->play2D("music.wav");

	//glm::vec3 camera_position(0.0f, 0.0f, 200.0f); // -z is into the screen.	
	//glm::vec3 camera_front(0.0f, 0.0f, -1.0f);
	//glm::vec3 camera_target(0.0f, 0.0f, 0.0f);
	//glm::vec3 camera_up(0.0f, 1.0f, 0.0f);

	glUniform3f(camera_position_loc, InputKeys::camera_position.x, InputKeys::camera_position.y, InputKeys::camera_position.z);

	glm::mat4 view = glm::lookAt(InputKeys::camera_position, InputKeys::camera_position + InputKeys::camera_front, InputKeys::camera_up);
	glUniformMatrix4fv(view_matrix_loc, 1, GL_FALSE, glm::value_ptr(view)); // Uniform: Transfer view matrix to vertex shader.

	glm::mat4 projection = glm::perspective(glm::radians(55.0f), (float)window_width / (float)window_height, 0.1f, 10000.0f);
	glUniformMatrix4fv(projection_matrix_loc, 1, GL_FALSE, glm::value_ptr(projection));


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
	// This might help with seams on some systems
	//glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

	// Cycles through all the textures and attaches them to the cubemap object
	for (unsigned int i = 0; i < 6; i++)
	{
		int width, height, nrChannels;
		unsigned char* data = stbi_load(facesCubemap[i].c_str(), &width, &height, &nrChannels, 0);
		if (data)
		{
			stbi_set_flip_vertically_on_load(false);
			glTexImage2D
			(
				GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
				0,
				GL_RGB,
				width,
				height,
				0,
				GL_RGB,
				GL_UNSIGNED_BYTE,
				data
			);
			stbi_image_free(data);
		}
		else
		{
			std::cout << "Failed to load texture: " << facesCubemap[i] << std::endl;
			stbi_image_free(data);
		}
	}
	
	

	// (4) Enter the Main-Loop
	// --------------------------------
	srand((unsigned)time(NULL)); // Initialise random seed.

	float x_spin =  (rand() % 10 + 1); // Generate random number between 1 and 10
	float y_spin =  (rand() % 10 + 1);
	float z_spin =  (rand() % 10 + 1);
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

	//float sun_rotation = 0;

	while (!glfwWindowShouldClose(window)) // Main-Loop
	{
		// (5) Randomise the Model's Spinning Speed & Axis
		// ------------------------------------------------------------------

		view = glm::lookAt(InputKeys::camera_position, InputKeys::camera_position + InputKeys::camera_front, InputKeys::camera_up);
		glUniformMatrix4fv(view_matrix_loc, 1, GL_FALSE, glm::value_ptr(view)); // Uniform: Transfer view matrix to vertex shader.


		glm::mat4 spinning_mat;// (1.0f);
		//spinning_mat = glm::translate(spinning_mat, glm::vec3(1.0, 1.0f, 0.0f));
		glm::mat4 spinning_mat_earth;// (1.0f);
		glm::mat4 spinning_mat_mercury;// (1.0f);
		glm::mat4 spinning_mat_jupiter;// (1.0f);
		glm::mat4 spinning_mat_neptune;// (1.0f);
		glm::mat4 spinning_mat_uranus;// (1.0f);
		glm::mat4 spinning_mat_mars;// (1.0f);
		glm::mat4 spinning_mat_earthnight;// (1.0f);
		glm::mat4 spinning_mat_clouds;// (1.0f);
		
		
		glm::mat4 spinning_mat_Rose;// (1.0f);
		glm::mat4 spinning_mat_memeglasses;// (1.0f);
		glm::mat4 spinning_mat_knuckles;// (1.0f);
		glm::mat4 spinning_mat_rishi;// (1.0f);
		glm::mat4 spinning_mat_vapourwave;// (1.0f);

	


		//spinning_mat_earth = glm::translate(spinning_mat_earth, glm::vec3(10.0, 10.0f, 0.0f));
		static auto startTime = std::chrono::high_resolution_clock::now();


		auto currentTime = std::chrono::high_resolution_clock::now();
		float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

		spinning_mat = glm::mat4(1.0f);
		spinning_mat = glm::rotate(glm::mat4(1.0f), time * glm::radians(10.0f), glm::vec3(1.0f, 1.0f, 1.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat)); // Pass rotation matrix to vertex shader.
		
		// (6) Clear the Screen & Draw Model Meshes
		// ---------------------------------------------------------
		glClearColor(0.30f, 0.55f, 0.65f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		for (unsigned int i = 0; i < sun.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, sun.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(sun.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)sun.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

		

		spin_vary += 0.05f * spin_dir;

		if (spin_vary > 6 || spin_vary < 0)
		{
			spin_dir = -spin_dir; // Reverse the spinning direction.

			x_spin = 1.0f / (rand() % 10 + 1);
			y_spin = 1.0f / (rand() % 10 + 1);
			z_spin = 1.0f / (rand() % 10 + 1);
			spin_speed = (float)(rand() % 50 + 1) / 20;
			//std::cout << "\n   Spin speed: " << spin_speed;
		}

		sine_var = glm::sin(glm::radians(time * 15));
		cos_var = glm::cos(glm::radians(time * 15));
		float a = 2.0f; // ellipse orbit
		float b = 5.0f; // ellipse orbit

		// std::cout << "sine and cosine" << sine_var << "," << cos_var;

		//spinning_mat_earth = glm::rotate(time * glm::radians(90.0f), glm::vec3(100.0f, 100.0f, 0.0f)) * glm::translate(glm::mat4(1.0f), glm::vec3(10.0f, 10.0f, 0.0f));
		spinning_mat_mercury = glm::translate(glm::mat4(1.0f), glm::vec3(40.0f * sine_var ,10.0f, 60.0f * cos_var))* glm::rotate(time * glm::radians(90.0f), glm::vec3(100.0f, 100.0f, 100.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_mercury)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < mercury.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D,mercury.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(mercury.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)mercury.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

		spinning_mat_mars = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 50.0f * cos_var, 50.0f * sine_var)) * glm::rotate(time * glm::radians(90.0f), glm::vec3(10.0f, 10.0f, 10.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_mars)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < mars.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, mars.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(mars.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)mars.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

		spinning_mat_earth = glm::translate(glm::mat4(1.0f), glm::vec3(80.0f * cos_var, 80.0f * sine_var, 0.0f)) * glm::rotate(time * glm::radians(90.0f), glm::vec3(10.0f, 10.0f, 10.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_earth)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < earth.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, earth.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(earth.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)earth.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

		spinning_mat_earthnight = glm::translate(glm::mat4(1.0f), glm::vec3(100.0f * cos_var, 150.0f * sine_var, 100.0f * cos_var)) * glm::rotate(time * glm::radians(90.0f), glm::vec3(10.0f, 10.0f, 10.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_earthnight)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < earthnight.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, earthnight.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(earthnight.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)earthnight.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

		spinning_mat_clouds = glm::translate(glm::mat4(1.0f), glm::vec3(-100.0f * cos_var, -100.0f * cos_var, 100.0f * sine_var)) * glm::rotate(time * glm::radians(90.0f), glm::vec3(10.0f, 10.0f, 10.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_clouds)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < clouds.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, clouds.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(clouds.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)clouds.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

		spinning_mat_jupiter = glm::translate(glm::mat4(1.0f), glm::vec3(-150.0f * cos_var, 190.0f * sine_var, -180.0f * sine_var)) * glm::rotate(time * glm::radians(10.0f), glm::vec3(1.0f, 1.0f, 1.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_jupiter)); // Pass rotation matrix to vertex shader.
		//glUniformMatrix4fv(rotate_loc, 1, GL_FALSE, );
		for (unsigned int i = 0; i < jupiter.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, jupiter.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(jupiter.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)jupiter.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}


		spinning_mat_neptune = glm::translate(glm::mat4(1.0f), glm::vec3(150.0f * cos_var, -190.0f * sine_var, 180.0f * sine_var)) * glm::rotate(time * glm::radians(40.0f), glm::vec3(1.0f, 1.0f, 0.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_neptune)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < neptune.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, neptune.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(neptune.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)neptune.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

		spinning_mat_uranus = glm::translate(glm::mat4(1.0f), glm::vec3(-120.0f * cos_var, -100.0f * sine_var, 60.0f * cos_var)) * glm::rotate(time * glm::radians(110.0f), glm::vec3(10.0f, 0.0f, 10.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_uranus)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < uranus.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, uranus.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(uranus.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)uranus.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

		

		
		
		spinning_mat_rishi = glm::translate(glm::mat4(1.0f), glm::vec3(10.0f * cos_var, 30.0f * sine_var, -30.0f)); //, glm::vec3(10.0f, 10.0f, 10.0f);
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_rishi)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < rishi.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, rishi.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(rishi.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)rishi.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

		spinning_mat_Rose = glm::translate(glm::mat4(1.0f), glm::vec3(120.0f * cos_var, 50.0f * sine_var, 60.0f * cos_var)) * glm::rotate(time * glm::radians(110.0f), glm::vec3(10.0f, 0.0f, 10.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_Rose)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < Rose.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, Rose.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(Rose.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)Rose.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}
		
		spinning_mat_memeglasses = glm::translate(glm::mat4(1.0f), glm::vec3(200.0f * cos_var, 300.0f * sine_var, 150.0f * cos_var)) * glm::rotate(time * glm::radians(110.0f), glm::vec3(0.0f, 0.0f, 10.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_memeglasses)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < memeglasses.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, memeglasses.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(memeglasses.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)memeglasses.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}
		
		spinning_mat_knuckles = glm::translate(glm::mat4(1.0f), glm::vec3(400.0f * cos_var, 400.0f * sine_var, 150.0f)) * glm::rotate(time * glm::radians(110.0f), glm::vec3(0.0f, 0.0f, 10.0f));
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_knuckles)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < knuckles.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, knuckles.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(knuckles.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)knuckles.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

		
		
		spinning_mat_vapourwave = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -1000.0f)); //, glm::vec3(10.0f, 10.0f, 10.0f);
		glUniformMatrix4fv(animate_loc, 1, GL_FALSE, glm::value_ptr(spinning_mat_vapourwave)); // Pass rotation matrix to vertex shader.
		for (unsigned int i = 0; i < vapourwave.num_meshes; ++i)
		{
			glBindTexture(GL_TEXTURE_2D, vapourwave.mesh_list[i].tex_handle); // Bind texture for the current mesh.	

			glBindVertexArray(vapourwave.mesh_list[i].VAO);
			glDrawElements(GL_TRIANGLES, (GLsizei)vapourwave.mesh_list[i].vert_indices.size(), GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}
		Inputs(window);
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	// (7) Exit the Application
	// ------------------------------
	glDeleteProgram(main_shader.ID); // This OpenGL function call is talked about in: shader_configure.h

	/* glfwDestroyWindow(window) // Call this function to destroy a specific window */
	glfwTerminate(); // Destroys all remaining windows and cursors, restores modified gamma ramps, and frees resources.

	exit(EXIT_SUCCESS); // Function call: exit() is a C/C++ function that performs various tasks to help clean up resources.
}

void Inputs(GLFWwindow* window)
{

	float lastTime = 0.0f;


	float speed = 7.0f;
	float sensitivity = 100.0f;

	float deltaTime = 0.0166;
	// handles key inputs
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
	{
		InputKeys::camera_position += deltaTime * speed * -glm::vec3(0.0f, 0.0f, 1.0f);
	}

	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
	{
		InputKeys::camera_position += deltaTime * speed * glm::vec3(-1.0f, 0.0f, 0.0f);
	}

	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
	{
		InputKeys::camera_position += deltaTime * speed * glm::vec3(0.0f, 0.0f, 1.0f);
		
	}

	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
	{
		InputKeys::camera_position += deltaTime * speed * glm::vec3(1.0f, 0.0f, 0.0f);
	}

	if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
	{
		InputKeys::camera_position += deltaTime * speed * InputKeys::camera_up;
	}

	if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
	{
		InputKeys::camera_position += deltaTime * speed * -InputKeys::camera_up;
	}

	if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
	{
		speed = 30.0f;
	}

	else if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_RELEASE)
	{
		speed = 15.0f;
	}

}


