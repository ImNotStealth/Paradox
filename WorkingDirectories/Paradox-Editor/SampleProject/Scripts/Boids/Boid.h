#pragma once

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

using namespace Paradox;

class Boid : public EntityScript
{
	PX_BODY(Boid);

public:
	void OnCreate() override;
	void OnUpdate(float deltaTime) override;

private:
	void Flock();

public:
	PX_PROPERTY(glm::vec2, m_Velocity, glm::vec2());
	PX_PROPERTY(glm::vec2, m_Acceleration, glm::vec2());
	int m_Index = -1;
};