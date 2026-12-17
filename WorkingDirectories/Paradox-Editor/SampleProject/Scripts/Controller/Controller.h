#pragma once

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

using namespace Paradox;

class Controller : public EntityScript
{
	PX_BODY(Controller);

public:
	void OnUpdate(float deltaTime) override;

private:
	PX_PROPERTY(float, m_RotationSpeed, 1.f);
	PX_PROPERTY(glm::vec3, m_MovementSpeed, glm::vec3(1.f, 1.f, 1.f));
	PX_PROPERTY(bool, m_ControlZAxis, false);
};