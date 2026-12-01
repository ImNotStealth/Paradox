#include "pxpch.h"
#include "ScriptManager.h"

#include "Paradox/Scene/Scripts/EntityScript.h"

namespace Paradox
{
	ScriptManager* ScriptManager::s_Instance = nullptr;

	void ScriptManager::Init()
	{
		if (s_Instance != nullptr)
			return;

		PX_CORE_INFO("Init ScriptManager");
		s_Instance = new ScriptManager();
	}

	void ScriptManager::Shutdown()
	{
		if (s_Instance == nullptr)
			return;

		PX_CORE_INFO("Shutdown ScriptManager");
		delete s_Instance;
		s_Instance = nullptr;
	}

	void ScriptManager::Load(const std::filesystem::path& filePath)
	{
		LoadLibraryA(filePath.string().c_str());
		PX_CORE_INFO("Script loaded");
	}

	void ScriptManager::Unload(const std::filesystem::path& filePath)
	{
		//FreeLibrary();
	}

	void ScriptManager::Register(const std::string& name, FactoryFn factory)
	{
		PX_CORE_INFO("Registered Script: {0}", name);
		if (m_Factories.find(name) != m_Factories.end())
			PX_CORE_WARN("Script {0} already exists, using newest entry.", name);
		m_Factories[name] = factory;
	}

	void ScriptManager::OnCreate()
	{
		for (auto& [name, fac] : m_Factories)
		{
			EntityScript* s = fac();
			s->OnCreate();
		}
	}

	ScriptManager& ScriptManager::Get()
	{
		PX_CORE_ASSERT(s_Instance);
		return *s_Instance;
	}
}