#include "Controller.h"

#include <Paradox.h>
#include <glm/gtx/color_space.hpp>

#ifdef PX_INCLUDE_IMGUI
#include <imgui.h>
#endif

using namespace Paradox;

void Controller::OnCreate()
{
	SpriteComponent& comp = m_Self.GetOrAddComponent<SpriteComponent>();
	comp.color = m_StartColor;

#ifdef PX_INCLUDE_IMGUI
	ImGui::SetCurrentContext((ImGuiContext*)Application::Get().GetImGuiContext());
#endif
}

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
	if (Input::IsKeyPressed(Keyboard::Q))
		rotation++;
	if (Input::IsKeyPressed(Keyboard::E))
		rotation--;

	TransformComponent& transform = m_Self.GetComponent<TransformComponent>();
	transform.position += direction * glm::vec3(m_MovementSpeed.x, m_MovementSpeed.y, 0.f) * deltaTime;
	transform.rotation.z += rotation * m_RotationSpeed * deltaTime;

	SpriteComponent& comp = m_Self.GetComponent<SpriteComponent>();

	glm::vec3 rgb(comp.color.r, comp.color.g, comp.color.b);
	glm::vec3 hsv = glm::hsvColor(rgb);

	hsv.x = std::fmod(hsv.x + deltaTime * 60.0f, 360.0f);

	comp.color = glm::vec4(glm::rgbColor(hsv), 1.f);

	if (Input::IsKeyPressed(Keyboard::Space) && !m_SceneHandle.empty())
		SceneManager::Get().SetSceneByHandle(UUID(m_SceneHandle));
}

#ifdef PX_INCLUDE_IMGUI
void Controller::OnImGuiRender(float deltaTime)
{
	ImGui::Begin("Controller");
	if (ImGui::Button("Switch Scene"))
	{
		if (!m_SceneHandle.empty())
			SceneManager::Get().SetSceneByHandle(UUID(m_SceneHandle));
	}
	ImGui::End();
}
#endif