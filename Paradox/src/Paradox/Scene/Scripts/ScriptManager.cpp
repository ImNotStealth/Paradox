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
			PX_CORE_CRITICAL("Failed to load Library, {0}", dlerror());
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
		PX_CORE_INFO("Registered Script: {0}", name);
		if (m_Factories.find(name) != m_Factories.end())
			PX_CORE_WARN("Script {0} already exists, using newest entry.", name);
		m_Factories[name] = factory;
	}

	EntityScript* ScriptManager::Create(const std::string& name)
	{
		PX_CORE_ASSERT(m_Factories.find(name) != m_Factories.end(), "Failed to create instance for an unknown EntityScript");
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

	ScriptManager& ScriptManager::Get()
	{
		PX_CORE_ASSERT(s_Instance);
		return *s_Instance;
	}
}