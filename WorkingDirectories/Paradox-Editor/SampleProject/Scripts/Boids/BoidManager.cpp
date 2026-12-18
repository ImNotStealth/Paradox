#include "BoidManager.h"

#include "Boids/Boid.h"

#ifdef PX_INCLUDE_IMGUI
#include <imgui.h>
#endif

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

#ifdef PX_INCLUDE_IMGUI
	ImGui::SetCurrentContext((ImGuiContext*)Application::Get().GetImGuiContext());
#endif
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

#ifdef PX_INCLUDE_IMGUI
void BoidManager::OnImGuiRender(float deltaTime)
{
	ImGui::Begin("Boids");
	ImGui::DragInt("Boid Count", &m_BoidCount);
	ImGui::DragFloat("Max Speed", &m_MaxSpeed);
	ImGui::DragFloat("Radius Separation", &m_RadiusSeparation);
	ImGui::DragFloat("Radius Alignment", &m_RadiusAlignment);
	ImGui::DragFloat("Radius Cohesion", &m_RadiusCohesion);
	ImGui::DragFloat("Weight Separation", &m_WeightSeparation);
	ImGui::DragFloat("Weight Alignment", &m_WeightAlignment);
	ImGui::DragFloat("Weight Cohesion", &m_WeightCohesion);
	ImGui::DragFloat("Weight Total", &m_WeightTotal);

	if (ImGui::Button("Quit Application", ImVec2(ImGui::GetContentRegionAvail().x, 0)))
		Application::Get().Stop();
	ImGui::End();
}
#endif