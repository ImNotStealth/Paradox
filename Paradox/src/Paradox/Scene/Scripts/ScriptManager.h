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

		void Load(const std::filesystem::path& filePath);
		void Unload();

		void Register(const std::string& name, FactoryFn factory);

		[[nodiscard]] EntityScript* Create(const std::string& name);
		void Destroy(EntityScript*& script);

		static ScriptManager& Get();

	private:
		ScriptManager() = default;

	private:
		std::unordered_map<std::string, FactoryFn> m_Factories;
		void* m_LibraryHandle = nullptr;

		static ScriptManager* s_Instance;
	};
}