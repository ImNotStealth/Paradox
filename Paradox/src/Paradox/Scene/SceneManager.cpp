#include "pxpch.h"
#include "SceneManager.h"

#include "Paradox/Assets/AssetManager.h"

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

	void SceneManager::Update()
	{
		if (!m_QueuedScene)
			return;

		const bool isPlaying = m_SceneState == SceneState::Playing;
		if (isPlaying && m_ActiveScene)
			m_ActiveScene->EndPlay();

		if (isPlaying)
		{
			Reference<Scene> newScene = CreateRef<Scene>();
			m_QueuedScene->Copy(newScene);
			m_ActiveScene = newScene;
		}
		else
			m_ActiveScene = m_QueuedScene;

		m_QueuedScene = nullptr;
	}

	void SceneManager::SetSceneByHandle(const UUID& sceneHandle)
	{
		PX_CORE_ASSERT(AssetManager::IsValid());
		SetScene(AssetManager::Get()->GetAsset<Scene>(sceneHandle));
	}

	SceneManager& SceneManager::Get()
	{
		PX_CORE_ASSERT(s_Instance);
		return *s_Instance;
	}
}