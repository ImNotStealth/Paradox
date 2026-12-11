#include "pxpch.h"
#include "ScriptManager.h"

#ifdef PX_PLATFORM_LINUX
	#include <dlfcn.h>
#endif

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

		for (auto& [name, factory] : PendingFactories())
			s_Instance->AddFactory(name, factory);
		PendingFactories().clear();
	}

	void ScriptManager::Shutdown()
	{
		if (s_Instance == nullptr)
			return;

		s_Instance->Unload();

		PX_CORE_INFO("Shutdown ScriptManager");
		delete s_Instance;
		s_Instance = nullptr;
	}

	void ScriptManager::Load(const std::filesystem::path& filePath)
	{
#ifdef PX_PLATFORM_WINDOWS
		m_LibraryHandle = LoadLibraryA(filePath.string().c_str());
		if (!m_LibraryHandle)
		{
			PX_CORE_CRITICAL("Failed to load Library, {0}", GetLastError());
			PX_CORE_ASSERT(false);
		}
#elif defined(PX_PLATFORM_LINUX)
		m_LibraryHandle = dlopen(filePath.string().c_str(), RTLD_LAZY);
		if (!m_LibraryHandle)
		{
			PX_CORE_CRITICAL("Failed to load Library: {0}", dlerror());
			PX_CORE_ASSERT(false);
		}
#else
		PX_CORE_ASSERT(false, "Not implemented.");
#endif
		PX_CORE_INFO("Loaded Library: {0}", filePath.string());
	}

	void ScriptManager::Unload()
	{
		if (!m_LibraryHandle)
			return;

		m_Factories.clear();

		PX_CORE_ASSERT(m_LibraryHandle);
#ifdef PX_PLATFORM_WINDOWS
		FreeLibrary((HMODULE)m_LibraryHandle);
#elif defined(PX_PLATFORM_LINUX)
		dlclose(m_LibraryHandle);
#else
		PX_CORE_ASSERT(false, "Not implemented.");
#endif
		PX_CORE_INFO("Unloaded Library");
	}

	void ScriptManager::Register(const std::string& name, FactoryFn factory)
	{
		if (!s_Instance)
		{
			// Do not log anything here. In this path Log isn't initialized yet.
			PendingFactories().emplace_back(name, factory);
			return;
		}
		s_Instance->AddFactory(name, factory);
	}

	EntityScript* ScriptManager::Create(const std::string& name)
	{
#ifdef PX_ENABLE_ASSERTS
		if (m_Factories.find(name) == m_Factories.end())
		{
			PX_CORE_CRITICAL("Failed to create instance for unknown EntityScript: {0}", name);
			PX_CORE_ASSERT(false);
		}
#endif
		return m_Factories[name]();
	}

	void ScriptManager::Destroy(EntityScript*& script)
	{
		if (!script)
			return;

		script->OnDestroy();
		delete script;
		script = nullptr;
	}

	std::vector<std::string> ScriptManager::GetAvailableScriptNames()
	{
		std::vector<std::string> result;
		result.reserve(m_Factories.size());

		for (const auto& [name, factory] : m_Factories)
			result.push_back(name);

		return result;
	}

	ScriptManager& ScriptManager::Get()
	{
		PX_CORE_ASSERT(s_Instance);
		return *s_Instance;
	}

	void ScriptManager::AddFactory(const std::string& name, FactoryFn factory)
	{
		PX_CORE_INFO("Registered Script: {0}", name);
		if (m_Factories.find(name) != m_Factories.end())
			PX_CORE_WARN("Script {0} already exists, using newest entry.", name);
		m_Factories[name] = factory;
	}

	// When scripts are built statically and registered, ScriptManager hasn't been created yet so we queue them here.
	std::vector<std::pair<std::string, ScriptManager::FactoryFn>>& ScriptManager::PendingFactories()
	{
		static std::vector<std::pair<std::string, FactoryFn>> pending;
		return pending;
	}
}