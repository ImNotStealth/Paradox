#pragma once

#include "Paradox/Core/Base.h"

namespace Paradox
{
	class EntityScript;

	class PARADOX_API ScriptManager
	{
	public:
		using FactoryFn = EntityScript* (*)();

		static void Init();
		static void Shutdown();
		static void Register(const std::string& name, FactoryFn factory);

		void Load(const std::filesystem::path& filePath);
		void Unload();

		[[nodiscard]] EntityScript* Create(const std::string& name);
		void Destroy(EntityScript*& script);

		[[nodiscard]] std::vector<std::string> GetAvailableScriptNames();

		static ScriptManager& Get();

	private:
		ScriptManager() = default;
		void AddFactory(const std::string& name, FactoryFn factory);
		static std::vector<std::pair<std::string, FactoryFn>>& PendingFactories();

	private:
		std::unordered_map<std::string, FactoryFn> m_Factories;
		void* m_LibraryHandle = nullptr;

		static ScriptManager* s_Instance;
	};
}