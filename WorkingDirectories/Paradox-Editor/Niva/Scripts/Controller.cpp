#include "Controller.h"

#include <Paradox.h>
#include <glm/gtx/color_space.hpp>
#include <imgui.h>

using namespace Paradox;

void Controller::OnCreate()
{
	PX_WARN("On Create!");
	SpriteComponent& comp = m_Self.GetOrAddComponent<SpriteComponent>();
	comp.color = glm::vec4(1.f, 0.f, 1.f, 1.f);
	ImGui::SetCurrentContext((ImGuiContext*)Application::Get().GetImGuiContext());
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

	TransformComponent& transform = m_Self.GetComponent<TransformComponent>();
	transform.position += direction * deltaTime;

	SpriteComponent& comp = m_Self.GetComponent<SpriteComponent>();

	glm::vec3 rgb(comp.color.r, comp.color.g, comp.color.b);
	glm::vec3 hsv = glm::hsvColor(rgb);

	hsv.x = std::fmod(hsv.x + deltaTime * 60.0f, 360.0f);

	comp.color = glm::vec4(glm::rgbColor(hsv), 1.f);
}
