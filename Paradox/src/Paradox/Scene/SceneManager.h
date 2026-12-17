#pragma once

#include "Paradox/Core/Base.h"
#include "Paradox/Scene/Scene.h"

namespace Paradox
{
	class PARADOX_API SceneManager
	{
	public:
		static void Init();
		static void Shutdown();

		inline Reference<Scene> GetActiveScene() { return m_ActiveScene; }

		void SetScene(Reference<Scene> scene);
		void SetSceneEditor(Reference<Scene> scene);
		 
		static SceneManager& Get();

	private:
		Reference<Scene> m_ActiveScene = nullptr;
		
		static SceneManager* s_Instance;
	};
}