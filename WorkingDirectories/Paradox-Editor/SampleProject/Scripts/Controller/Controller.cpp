#include "Controller.h"

#include <Paradox.h>

void Controller::OnUpdate(float deltaTime)
{
	PX_PROFILE_FUNCTION();

	glm::vec3 direction = glm::vec3(0.f);
	if (Input::IsKeyPressed(Keyboard::D))
		direction.x++;
	if (Input::IsKeyPressed(Keyboard::A))
		direction.x--;

	if (Input::IsKeyPressed(Keyboard::W))
		direction.y++;
	if (Input::IsKeyPressed(Keyboard::S))
		direction.y--;

	float rotation = 0.f;
	if (m_ControlZAxis)
	{
		if (Input::IsKeyPressed(Keyboard::Q))
			direction.z++;
		if (Input::IsKeyPressed(Keyboard::E))
			direction.z--;
	}
	else
	{
		if (Input::IsKeyPressed(Keyboard::Q))
			rotation++;
		if (Input::IsKeyPressed(Keyboard::E))
			rotation--;
	}


	TransformComponent& transform = m_Self.GetComponent<TransformComponent>();
	transform.position += direction * glm::vec3(m_MovementSpeed.x, m_MovementSpeed.y, m_MovementSpeed.z) * deltaTime;
	transform.rotation.z += rotation * m_RotationSpeed * deltaTime;
}