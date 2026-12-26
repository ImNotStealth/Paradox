#include "ImGuiDemoPanel.h"

#include <imgui.h>

namespace Paradox
{
	ImGuiDemoPanel::ImGuiDemoPanel()
		: Panel("ImGui Demo") {}

	void ImGuiDemoPanel::OnImGuiRender(bool* opened, float deltaTime)
	{
		PX_PROFILE_FUNCTION();
		ImGui::ShowDemoWindow(opened);
	}
}