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
		void Unload(const std::filesystem::path& filePath);

		void Register(const std::string& name, FactoryFn factory);

		void OnCreate();

		static ScriptManager& Get();

	private:
		ScriptManager() = default;

	private:
		std::unordered_map<std::string, FactoryFn> m_Factories;

		static ScriptManager* s_Instance;
	};
}