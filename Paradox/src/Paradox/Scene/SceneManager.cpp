#include "pxpch.h"
#include "SceneManager.h"

namespace Paradox
{
	SceneManager* SceneManager::s_Instance = nullptr;

	void SceneManager::Init()
	{
		if (s_Instance != nullptr)
			return;

		PX_CORE_INFO("Init SceneManager");
		s_Instance = new SceneManager();
	}

	void SceneManager::Shutdown()
	{
		if (s_Instance == nullptr)
			return;

		PX_CORE_INFO("Shutdown SceneManager");
		delete s_Instance;
		s_Instance = nullptr;
	}

	void SceneManager::SetScene(Reference<Scene> scene)
	{
		if (m_ActiveScene)
			m_ActiveScene->EndPlay();
	
		if (!scene)
			return;

		Reference<Scene> newScene = CreateRef<Scene>();
		scene->Copy(newScene);

		m_ActiveScene = scene;
	}

	void SceneManager::SetSceneEditor(Reference<Scene> scene)
	{
		if (!scene)
			return;

		m_ActiveScene = scene;
	}

	SceneManager& SceneManager::Get()
	{
		PX_CORE_ASSERT(s_Instance);
		return *s_Instance;
	}
}