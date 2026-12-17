#include "BoidManager.h"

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
