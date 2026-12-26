#include "StatisticsPanel.h"

#include "EditorApp.h"

#include <Paradox.h>
#include <Paradox/ImGui/ImGuiUtils.h>
#include <imgui.h>

namespace Paradox
{
	StatisticsPanel::StatisticsPanel()
		: Panel("Statistics"), m_AppRef((EditorApp&)Application::Get()) {}

	void StatisticsPanel::OnImGuiRender(bool* opened, float deltaTime)
	{
		PX_PROFILE_FUNCTION();

		if (!ImGui::Begin("Statistics", opened))
		{
			ImGui::End();
			return;
		}
		ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1]);
		ImGui::Text("General");
		ImGui::PopFont();
		ImGui::Text("Viewport Size: %.0f x %.0f", m_AppRef.GetViewportPanel()->GetViewportSize().x, m_AppRef.GetViewportPanel()->GetViewportSize().y);
		ImGui::Text("Graphics API: %s", GraphicsContext::GraphicsAPIToString(GraphicsContext::GetGraphicsAPI()).c_str());
		ImGui::Text("Average: %.3f ms/frame (%.1f FPS)", deltaTime * 1000.f, 1.f / deltaTime);

		if (ImGui::CollapsingHeader("Renderer2D", ImGuiTreeNodeFlags_DefaultOpen))
		{
			ImGui::Text("\tDraw Calls: %d", Renderer2D::GetStatistics().drawCalls);
			ImGui::Text("\tQuad Count: %d", Renderer2D::GetStatistics().quadCount);
		}

		if (ImGui::CollapsingHeader("Scene", ImGuiTreeNodeFlags_DefaultOpen))
		{
			Reference<Scene> scene = SceneManager::Get().GetActiveScene();
			if (!scene)
				ImGui::Text("No Scene");
			else
			{
				ImGui::Text("\tName: %s", scene->GetName().c_str());
				const UUID& uuid = scene->GetAssetHandle();
				ImGui::Text("\tAsset Handle: %s", uuid.ToString().c_str());
				if (uuid == UUID::EMPTY)
					ImGuiUtils::HelpMarker("This scene is a copy and is not tracked by the AssetManager.");
			}
		}

		ImGui::End();
	}
}