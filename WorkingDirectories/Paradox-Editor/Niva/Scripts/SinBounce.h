#pragma once

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

class SinBounce : public Paradox::EntityScript
{
public:
	void OnCreate() override;
	void OnUpdate(float deltaTime) override;

private:
	float m_Time = 0.f;
};

PX_SCRIPT(SinBounce);