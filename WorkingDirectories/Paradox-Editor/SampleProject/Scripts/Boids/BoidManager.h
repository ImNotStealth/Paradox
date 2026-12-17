#pragma once

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

using namespace Paradox;

class BoidManager : public EntityScript
{
	PX_BODY(BoidManager);

public:
	void OnCreate() override;

	inline const std::vector<Entity>& GetBoids() { return m_Boids; }

	static BoidManager& Get() { PX_ASSERT(s_Instance); return *s_Instance; }

public:
	PX_PROPERTY(int, m_BoidCount, 50);
	PX_PROPERTY(float, m_MaxSpeed, 50.f);
	PX_PROPERTY(float, m_RadiusSeparation, 25.f);
	PX_PROPERTY(float, m_RadiusAlignment, 40.f);
	PX_PROPERTY(float, m_RadiusCohesion, 40.f);
	PX_PROPERTY(float, m_WeightSeparation, 2.f);
	PX_PROPERTY(float, m_WeightAlignment, 1.f);
	PX_PROPERTY(float, m_WeightCohesion, 1.f);
	PX_PROPERTY(float, m_WeightTotal, 200.f);

private:
	std::vector<Entity> m_Boids;

	static BoidManager* s_Instance;
};