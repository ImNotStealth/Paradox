#include "BoidManager.h"

#include "Boids/Boid.h"

BoidManager* BoidManager::s_Instance = nullptr;

void BoidManager::OnCreate()
{
    s_Instance = this;

	m_Boids.reserve(m_BoidCount);
    for (int i = 0; i < m_BoidCount; i++)
    {
        std::string name = "Boid_" + std::to_string(i);
        Entity& entity = m_Scene->CreateEntity(name);

        ScriptComponent& script = entity.AddComponent<ScriptComponent>();
        script.AddScript("Boid");

        m_Boids.emplace_back(entity);
    }
}

void BoidManager::OnUpdate(float deltaTime)
{
	const int count = (int)m_Boids.size();
	m_Positions.resize(count);
	m_Velocities.resize(count);

	for (int i = 0; i < count; ++i)
	{
		m_Positions[i] = glm::vec2(m_Boids[i].GetComponent<TransformComponent>().position);

		Boid* boid = m_Boids[i].GetComponent<ScriptComponent>().GetScript<Boid>("Boid");
		if (boid)
		{
			boid->m_Index = i;
			m_Velocities[i] = boid->m_Velocity;
		}
		else
			m_Velocities[i] = glm::vec2(0.f);
	}

	const float maxRadius = std::max({ m_RadiusSeparation, m_RadiusAlignment, m_RadiusCohesion });
	m_Grid.Configure(s_WorldWidth, s_WorldHeight, maxRadius);
	m_Grid.Rebuild(m_Positions);
}