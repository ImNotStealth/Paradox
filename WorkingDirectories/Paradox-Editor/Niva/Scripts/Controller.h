#pragma once

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

class Controller : public Paradox::EntityScript
{
public:
	PX_BODY(Controller);

	void OnCreate() override;
	void OnUpdate(float deltaTime) override;

#ifdef PX_INCLUDE_IMGUI
	void OnImGuiRender(float deltaTime) override;
#endif

private:
	PX_PROPERTY(float, m_RotationSpeed, 1.f);
	PX_PROPERTY(glm::vec2, m_MovementSpeed, glm::vec2(1.f, 1.f));
	PX_PROPERTY(glm::vec4, m_StartColor, glm::vec4(1.f, 0.f, 1.f, 1.f));
	PX_PROPERTY(std::string, m_SceneHandle, "");
};