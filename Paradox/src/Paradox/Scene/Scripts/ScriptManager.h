#pragma once

#include "Paradox/Core/Base.h"

namespace Paradox
{
	class EntityScript;
	struct FieldProperties;

	class PARADOX_API ScriptManager
	{
	public:
		using FactoryFn = EntityScript* (*)();
		using FieldListFn = std::vector<FieldProperties>& (*)();

		static void Init();
		static void Shutdown();
		static void Register(const std::string& name, FactoryFn factory, FieldListFn fields);

		void Load(const std::filesystem::path& filePath);
		void Unload();

		[[nodiscard]] EntityScript* Create(const std::string& name);
		void Destroy(EntityScript*& script);

		[[nodiscard]] std::vector<std::string> GetAvailableScriptNames();
		[[nodiscard]] const std::vector<FieldProperties>& GetFields(const std::string& name);

		static ScriptManager& Get();

	private:
		struct PendingScript
		{
			std::string name;
			FactoryFn factory;
			FieldListFn fields;
		};

		ScriptManager() = default;
		void AddFactory(const std::string& name, FactoryFn factory, FieldListFn fields);
		static std::vector<PendingScript>& PendingFactories();

	private:
		std::unordered_map<std::string, FactoryFn> m_Factories;
		std::unordered_map<std::string, FieldListFn> m_FieldLists;
		void* m_LibraryHandle = nullptr;

		static ScriptManager* s_Instance;
	};
}