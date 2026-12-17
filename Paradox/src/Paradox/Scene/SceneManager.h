#pragma once

#include "Paradox/Core/Base.h"
#include "Paradox/Scene/Scene.h"

namespace Paradox
{
	enum class SceneState
	{
		Stopped,
		Playing
	};

	class PARADOX_API SceneManager
	{
	public:
		static void Init();
		static void Shutdown();

		void Update();

		inline Reference<Scene> GetActiveScene() { return m_ActiveScene; }
		inline SceneState GetSceneState() { return m_SceneState; }

		inline void SetScene(Reference<Scene> scene) { m_QueuedScene = scene; }
		void SetSceneByHandle(const UUID& sceneHandle);
		inline void SetSceneState(SceneState state) { m_SceneState = state; }

		static SceneManager& Get();

	private:
		Reference<Scene> m_ActiveScene = nullptr, m_QueuedScene = nullptr;
		SceneState m_SceneState = SceneState::Stopped;
		
		static SceneManager* s_Instance;
	};
}