#pragma once // Instead of using include guards.

// ============================================================================================
// camera.h  (NEW - this file was empty in the original project)
// --------------------------------------------------------------------------------------------
// A "fly-through" camera. In the original main.cpp the camera only slid along the world X/Y/Z
// axes. This camera remembers which way it is *looking* (yaw = left/right, pitch = up/down),
// so W always moves you forward in the direction you are facing, like in a game.
//
// It can also "follow" a planet: every frame main.cpp tells it where the planet is, and the
// camera parks itself a little way behind it and looks at it.
// ============================================================================================

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera
{
public:
	glm::vec3 position;
	glm::vec3 front;     // The direction the camera is looking (always length 1).
	glm::vec3 up;        // "Up" for the camera itself.
	glm::vec3 right;     // Points out of the camera's right-hand side.
	glm::vec3 world_up;  // "Up" for the whole galaxy: (0, 1, 0).

	float yaw;   // Left/right angle in degrees. -90 means "looking down -Z" (into the screen).
	float pitch; // Up/down angle in degrees. Clamped so you can't flip upside-down.

	float fov = 55.0f;             // Field of view in degrees (same as the original projection).
	float move_speed = 15.0f;      // Units per second.
	float boost_multiplier = 4.0f; // Holding Left-Shift makes you this many times faster.
	float mouse_sensitivity = 0.1f;

	float follow_distance = 40.0f; // How far behind a planet we sit when following it.

	// Constructor: the ": position(start_position), ..." part is called an "initialiser list".
	// It sets the member variables before the body { } runs.
	Camera(glm::vec3 start_position, float start_yaw = -90.0f, float start_pitch = 0.0f)
		: position(start_position), front(0.0f, 0.0f, -1.0f), up(0.0f, 1.0f, 0.0f),
		  right(1.0f, 0.0f, 0.0f), world_up(0.0f, 1.0f, 0.0f), yaw(start_yaw), pitch(start_pitch)
	{
		update_vectors();
	}

	// The view matrix moves the whole world so that it looks like it is seen from the camera.
	// "const" at the end means this function promises not to change the camera.
	glm::mat4 get_view_matrix() const
	{
		return glm::lookAt(position, position + front, up);
	}

	// Called with how far to move along each of the camera's own axes this frame.
	// forward_amount > 0 is forwards, right_amount > 0 is to the right, up_amount > 0 is up.
	void move(float forward_amount, float right_amount, float up_amount, float delta_time, bool boost)
	{
		float speed = move_speed * delta_time; // delta_time makes movement the same speed on fast and slow PCs.
		if (boost)
			speed *= boost_multiplier;

		position += front * forward_amount * speed;
		position += right * right_amount * speed;
		position += world_up * up_amount * speed;
	}

	// The mouse moved by (x_offset, y_offset) pixels.
	void turn(float x_offset, float y_offset)
	{
		yaw += x_offset * mouse_sensitivity;
		pitch += y_offset * mouse_sensitivity;

		if (pitch > 89.0f)  pitch = 89.0f;  // Looking straight up/down would make lookAt() go wrong.
		if (pitch < -89.0f) pitch = -89.0f;

		update_vectors();
	}

	// Mouse wheel: zoom by changing the field of view.
	void zoom(float wheel_amount)
	{
		fov -= wheel_amount * 2.0f;
		if (fov < 10.0f)  fov = 10.0f;
		if (fov > 90.0f)  fov = 90.0f;
	}

	// Park "follow_distance" units behind the target and look at it.
	// Because "front" comes from yaw/pitch, moving the mouse while following swings the camera
	// around the planet (an "orbit camera").
	void follow(glm::vec3 target)
	{
		update_vectors();                              // front = direction from yaw & pitch.
		position = target - front * follow_distance;   // Step backwards from the target.
	}

	// Mouse wheel while following: move closer / further away.
	void change_follow_distance(float wheel_amount)
	{
		follow_distance -= wheel_amount * 5.0f;
		if (follow_distance < 5.0f)    follow_distance = 5.0f;
		if (follow_distance > 1000.0f) follow_distance = 1000.0f;
	}

	// Recalculate front/right/up from yaw and pitch (a bit of trigonometry).
	void update_vectors()
	{
		glm::vec3 new_front;
		new_front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
		new_front.y = sin(glm::radians(pitch));
		new_front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
		front = glm::normalize(new_front);

		right = glm::normalize(glm::cross(front, world_up));
		up = glm::normalize(glm::cross(right, front));
	}
};
