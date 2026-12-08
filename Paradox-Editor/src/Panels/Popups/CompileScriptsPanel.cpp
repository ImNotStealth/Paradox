#include "CompileScriptsPanel.h"

#include "Project/Project.h"
#include "Utils/EditorConfig.h"
#include "Utils/CommandUtils.h"

namespace Paradox
{
	CompileScriptsPanel::CompileScriptsPanel()
		: Panel("Compile Scripts")
	{
		if (Project::GetActive())
			Compile();
	}

	void CompileScriptsPanel::OnImGuiRender(bool* opened, float deltaTime)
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

			ImGui::Text("Compiling...");

			if (m_CompileFuture.valid() && m_CompileFuture.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready)
				*opened = false;

			ImGui::EndPopup();
		}
	}

	void CompileScriptsPanel::Compile()
	{
		Project::GetActive()->UnloadScriptLibrary();
		m_CompileFuture = std::async(std::launch::async, [this]
		{
			const ProjectProperties& projectProps = Project::GetActive()->GetProperties();
			const std::filesystem::path compilePath = projectProps.path;
			std::stringstream cmd;
			cmd << "cmake --build " << compilePath.string() << " --config " << PX_BUILD_CONFIG_NAME << " --target " << projectProps.name;

			PX_WARN("Compiling with Command: {0}", cmd.str());

			if (!CommandUtils::RunBuildCommand(cmd.str(), nullptr))
				return;

			const std::filesystem::path libraryBinPath = projectProps.path / "bin";
			const std::filesystem::path hotReloadPath = libraryBinPath / "HotReload" / PX_BUILD_CONFIG_NAME;

			if (!std::filesystem::exists(hotReloadPath))
				std::filesystem::create_directories(hotReloadPath);

			int latestIndex = 0;
			for (const auto& dirEntry : std::filesystem::directory_iterator(hotReloadPath))
			{
				if (dirEntry.is_directory())
					latestIndex = std::max(latestIndex, std::stoi(dirEntry.path().filename().string()));
			}

			// Clear old folders
			for (const auto& dirEntry : std::filesystem::directory_iterator(hotReloadPath))
			{
				if (dirEntry.is_directory())
					std::filesystem::remove_all(dirEntry.path());
			}

			const std::filesystem::path currentReloadDir = hotReloadPath / std::to_string(latestIndex + 1);
			std::filesystem::create_directories(currentReloadDir);

			try
			{
				for (const auto& entry : std::filesystem::directory_iterator(libraryBinPath))
				{
					if (!entry.is_regular_file())
						continue;

					const std::filesystem::path destPath = currentReloadDir / entry.path().filename();
					std::filesystem::copy_file(entry.path(), destPath, std::filesystem::copy_options::overwrite_existing);
				}

				Project::GetActive()->LoadScriptLibrary();
			}
			catch (std::filesystem::filesystem_error const& ex)
			{
				PX_ERROR("{0}", ex.what());
			}
		});
	}
}
