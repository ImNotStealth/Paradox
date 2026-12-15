#pragma once

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

class SinBounce : public Paradox::EntityScript
{
	PX_BODY(SinBounce);

public:
	void OnCreate() override;
	void OnUpdate(float deltaTime) override;

private:
	PX_PROPERTY(float, m_Frequency, 2.f);
	PX_PROPERTY(float, m_Amplitude, 1.f);
	PX_PROPERTY(float, m_Spread, 1.0f);

	float m_Time = 0.f;
	float m_StartY = 0.f;
};