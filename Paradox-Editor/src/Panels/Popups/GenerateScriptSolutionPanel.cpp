#include "GenerateScriptSolutionPanel.h"

#include "Project/Project.h"
#include "Utils/EditorConfig.h"

#ifdef PX_PLATFORM_WINDOWS
#define POPEN _popen
#define PCLOSE _pclose
#elif defined(PX_PLATFORM_LINUX)
#define POPEN popen
#define PCLOSE pclose
#endif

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
			cmd << "cmake -S " << sourcePath.string() << " -B " << projectProps.path.string();

			cmd << " -DPX_EXPORT_FILE=\"" << EditorConfig::GetProperties().engineSourcePath / "ParadoxTargets.cmake" << "\"";
			cmd << " -DPX_PROJECT_NAME=\"" << projectProps.name << "\"";
			cmd << " -DPX_PROJECT_DIR=\"" << projectProps.path.string() << "\"";
			PX_WARN("Generating with Command: {0}", cmd.str());

#ifdef PX_PLATFORM_WINDOWS
			FILE* pipe = POPEN(("(" + cmd.str() + ") 2>&1").c_str(), "r");
#elif defined(PX_PLATFORM_LINUX)
			FILE* pipe = POPEN(cmd.str().c_str(), "r");
#endif
			if (!pipe)
				return;

			char buffer[512];
			while (fgets(buffer, sizeof(buffer), pipe))
			{
				std::string line(buffer);
				while (!line.empty() && (line.back() == '\n' || line.back() == '\r'))
					line.pop_back();

				std::string lineLower = line;
				std::transform(lineLower.begin(), lineLower.end(), lineLower.begin(),
					[](unsigned char c) { return (unsigned char)std::tolower(c); });

				if (lineLower.find("error") != std::string::npos)
					PX_ERROR("{0}", line);
				else
					PX_INFO("{0}", line);
			}

			const int exitCode = PCLOSE(pipe);
			const std::string exitMsg = "Finished generating with exit code: {0}";
			PX_WARN(exitMsg, exitCode);
		});
	}
}
