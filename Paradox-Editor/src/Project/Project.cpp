#include "Project.h"

#include "Events/EditorEvents.h"

#include <Paradox/Core/Application.h>
#include <Paradox/Scene/Scripts/ScriptManager.h>

#define RAPIDJSON_HAS_STDSTRING 1
#include <rapidjson/prettywriter.h>
#include <rapidjson/document.h>
#include <rapidjson/istreamwrapper.h>

#define PROJECT_FILE_VERSION 1

namespace Paradox
{
	Shared<Project> Project::s_ActiveProject;

	Project::Project(ProjectProperties& properties)
		: m_Properties(properties)
	{
		PX_INFO("Creating new Project: {0}", m_Properties.name);
		Serialize();
		m_AssetManager = CreateShared<EditorAssetManager>(m_Properties.assetPath);
	}

	Project::Project(const std::filesystem::path& filePath)
	{
		PX_INFO("Loading Project from: {0}", filePath.string());
		if (!Deserialize(filePath))
			return;

		m_AssetManager = CreateShared<EditorAssetManager>(m_Properties.assetPath);
	}

	void Project::Serialize()
	{
		if (!std::filesystem::exists(m_Properties.path))
			std::filesystem::create_directories(m_Properties.path.parent_path());

		if (!std::filesystem::exists(m_Properties.assetPath))
			std::filesystem::create_directories(m_Properties.assetPath);

		std::string fileName = m_Properties.name + ".px";
		std::filesystem::path filePath = m_Properties.path / fileName;

		std::ofstream file(filePath.string());
		if (!file.is_open())
		{
			PX_ERROR("Failed to open Project file: {0}", fileName);
			return;
		}

		rapidjson::StringBuffer buffer;
		rapidjson::PrettyWriter writer(buffer);

		writer.StartObject();
		writer.Key("FileVersion");
		writer.Int(PROJECT_FILE_VERSION);
		writer.Key("AssetPath");
		writer.String(m_Properties.assetPath.stem().string());
		writer.Key("ProjectVersion");
		writer.String(m_Properties.version);
		writer.Key("Author");
		writer.String(m_Properties.author);
		writer.Key("Copyright");
		writer.String(m_Properties.copyright);
		writer.Key("StartScene");
		writer.String(m_Properties.startScene.ToString());
		writer.EndObject();
		
		file << buffer.GetString();
		file.close();

		m_PlatformPackageConfig.Serialize(m_Properties.path / "Config" / "PlatformPackageConfig.json");

		PX_INFO("Saved Project file: {0}", filePath.string());
	}

	bool Project::Deserialize(const std::filesystem::path& filePath)
	{
		if (!std::filesystem::exists(filePath))
		{
			PX_ERROR("Project file does not exist: {0}", filePath.string());
			return false;
		}

		std::ifstream file(filePath.string());
		if (!file.is_open())
		{
			PX_ERROR("Failed to open Project file: {0}", filePath.string());
			return false;
		}

		rapidjson::IStreamWrapper streamWrapper(file);
		rapidjson::Document document;
		document.ParseStream(streamWrapper);

		if (document.HasParseError())
		{
			PX_ERROR("Failed to parse Project file: {0}", filePath.string());
			return false;
		}

		if (!document.HasMember("FileVersion") || !document["FileVersion"].IsInt())
		{
			PX_ERROR("Project file is missing FileVersion: {0}", filePath.string());
			return false;
		}

		uint8_t version = document["FileVersion"].GetInt();
		if (version != PROJECT_FILE_VERSION)
		{
			PX_ERROR("Project file version mismatch: {0} (expected {1})", version, PROJECT_FILE_VERSION);
			return false;
		}

		if (!document.HasMember("AssetPath") || !document["AssetPath"].IsString())
		{
			PX_ERROR("Project file is missing AssetPath: {0}", filePath.string());
			return false;
		}

		if (!document.HasMember("ProjectVersion") || !document["ProjectVersion"].IsString())
		{
			PX_ERROR("Project file is missing ProjectVersion: {0}", filePath.string());
			return false;
		}

		if (!document.HasMember("Author") || !document["Author"].IsString())
		{
			PX_ERROR("Project file is missing Author: {0}", filePath.string());
			return false;
		}

		if (!document.HasMember("Copyright") || !document["Copyright"].IsString())
		{
			PX_ERROR("Project file is missing Copyright: {0}", filePath.string());
			return false;
		}

		if (!document.HasMember("StartScene") || !document["StartScene"].IsString())
		{
			PX_ERROR("Project file is missing StartScene: {0}", filePath.string());
			return false;
		}

		m_Properties.name = filePath.stem().string();
		m_Properties.path = filePath.parent_path();
		m_Properties.assetPath = m_Properties.path / document["AssetPath"].GetString();
		m_Properties.version = document["ProjectVersion"].GetString();
		m_Properties.author = document["Author"].GetString();
		m_Properties.copyright = document["Copyright"].GetString();
		m_Properties.startScene = UUID::IsValid(document["StartScene"].GetString()) ? UUID(document["StartScene"].GetString()) : UUID::EMPTY;

		if (!m_PlatformPackageConfig.Deserialize(m_Properties.path / "Config" / "PlatformPackageConfig.json"))
			return false;

		PX_INFO("Loaded Project: {0}", m_Properties.name);
		return true;
	}

	void Project::LoadScriptLibrary()
	{
		std::string fileName = s_ActiveProject->m_Properties.name;
#ifdef PX_PLATFORM_WINDOWS
		fileName += ".dll";
#elif defined(PX_PLATFORM_LINUX)
		fileName += ".so";
#else
		PX_CORE_ASSERT(false, "Not implemented.");
#endif
		const std::filesystem::path binPath = s_ActiveProject->m_Properties.path / "bin";
		const std::filesystem::path hotReloadPath = binPath / "HotReload" / PX_BUILD_CONFIG_NAME;

		std::filesystem::path dllPath;
		int latestIndex = -1;

		if (std::filesystem::exists(hotReloadPath))
		{
			for (const auto& entry : std::filesystem::directory_iterator(hotReloadPath))
			{
				if (!entry.is_directory())
					continue;

				int folderIndex = std::stoi(entry.path().filename().string());
				std::filesystem::path libraryPath = entry.path() / fileName;
				if (folderIndex > latestIndex && std::filesystem::exists(libraryPath))
				{
					latestIndex = folderIndex;
					dllPath = libraryPath;
				}
			}
		}

		if (std::filesystem::exists(dllPath))
			ScriptManager::Get().Load(dllPath);
	}

	void Project::UnloadScriptLibrary()
	{
		ScriptManager::Get().Unload();
	}

	void Project::SetActive(Shared<Project> project)
	{
		// Unload from previous
		if (s_ActiveProject)
			s_ActiveProject->UnloadScriptLibrary();

		s_ActiveProject = project;

		// Setup for new
		if (s_ActiveProject)
		{
			AssetManager::SetInstance(s_ActiveProject->m_AssetManager.get());

			s_ActiveProject->LoadScriptLibrary();

			ProjectChangedEvent event;
			Application::Get().BroadcastEvent(event);
		}
	}
}