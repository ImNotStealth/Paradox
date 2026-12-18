#pragma once

#include "Boids/SpatialGrid.h"

#include <Paradox/Scene/Scripts/EntityScript.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

using namespace Paradox;

class BoidManager : public EntityScript
{
	PX_BODY(BoidManager);

public:
	void OnCreate() override;
	void OnUpdate(float deltaTime) override;
#ifdef PX_INCLUDE_IMGUI
	void OnImGuiRender(float deltaTime) override;
#endif

	const glm::vec2& GetPosition(int i) const { return m_Positions[i]; }
	const glm::vec2& GetVelocity(int i) const { return m_Velocities[i]; }

	template<typename Fn>
	void ForEachNearby(const glm::vec2& p, Fn&& fn) const { m_Grid.ForEachNearby(p, fn); }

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

	static constexpr float s_WorldWidth = 200.f;
	static constexpr float s_WorldHeight = 100.f;

private:
	std::vector<Entity> m_Boids;
	std::vector<glm::vec2> m_Positions, m_Velocities;
	SpatialGrid m_Grid;

	static BoidManager* s_Instance;
};