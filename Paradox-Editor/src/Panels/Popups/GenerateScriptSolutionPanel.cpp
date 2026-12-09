#include "GenerateScriptSolutionPanel.h"

#include "Project/Project.h"
#include "Utils/EditorConfig.h"
#include "Utils/CommandUtils.h"

namespace Paradox
{
	GenerateScriptSolutionPanel::GenerateScriptSolutionPanel()
		: Panel("Generate Script Solution")
	{
		if (Project::GetActive())
			Generate();
	}

	void GenerateScriptSolutionPanel::OnImGuiRender(bool* opened, float deltaTime)
	{
        PX_PROFILE_FUNCTION();
		ImGui::SetNextWindowSize(ImVec2(200.f, 60.f));
        if (ImGui::BeginPopupModal(m_Name.c_str(), Project::GetActive() ? nullptr : opened, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoResize))
        {
            if (!Project::GetActive())
			{
                ImGui::TextUnformatted("Open a Project to start.");
                ImGui::EndPopup();
                return;
            }

			ImGui::Text("Generating...");

			if (m_GenerateFuture.valid() && m_GenerateFuture.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready)
				*opened = false;

            ImGui::EndPopup();
        }
	}

	void GenerateScriptSolutionPanel::Generate()
	{
		m_GenerateFuture = std::async(std::launch::async, [this]
		{
			const ProjectProperties& projectProps = Project::GetActive()->GetProperties();
			const PlatformPackageConfigProperties& platformPackageProps = Project::GetActive()->GetPlatformPackageProperties();
			const std::filesystem::path sourcePath = std::filesystem::current_path() / "Templates";
			std::stringstream cmd;
			cmd << "cmake -S " << sourcePath.string() << " -B " << projectProps.path.string() << " -G \"" << EditorConfig::GetProperties().cmakeGenerator << "\"";

			cmd << " -DPX_EXPORT_FILE=\"" << EditorConfig::GetProperties().engineSourcePath / "ParadoxTargets.cmake" << "\"";
			cmd << " -DPX_PROJECT_NAME=\"" << projectProps.name << "\"";
			cmd << " -DPX_PROJECT_DIR=\"" << projectProps.path.string() << "\"";
			PX_WARN("Generating with Command: {0}", cmd.str());

			CommandUtils::RunBuildCommand(cmd.str(), nullptr);

			PX_WARN("Finished generating");
		});
	}
}
