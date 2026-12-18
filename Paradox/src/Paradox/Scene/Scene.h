#pragma once

#include "Paradox/Core/Base.h"
#include "Paradox/Assets/Asset.h"

#include <glm/glm.hpp>
#include <entt/entt.hpp>

namespace Paradox
{
	class Entity;

	template<typename... T>
	class EntityView;

	class PARADOX_API Scene : public Asset
	{
	public:
		Scene(const std::string& name = "Scene", const UUID& uuid = UUID::EMPTY);

		void EndPlay();

		void OnImGuiRender(float deltaTime);
		void Update(float deltaTime);
		void Resize(uint32_t width, uint32_t height);

		Entity CreateEntity(const std::string& name = "Entity", const UUID& uuid = UUID());
		void DestroyEntity(Entity entity);
		Entity DuplicateEntity(Entity entity);

		template<typename T>
		void CopyComponentIfExists(Entity src, Entity dst);

		template<typename... T>
		auto GetEntitiesWith() { return EntityView<T...>(m_Registry, this); }

		Entity GetEntityByHandle(const UUID& handle);

		void Copy(Reference<Scene> dst);

		const std::string& GetName() { return m_Name; }

		AssetType GetAssetType() override { return AssetType::Scene; }

		void Serialize(const std::filesystem::path& filePath);
		void Deserialize(const std::filesystem::path& filePath);

	private:
		std::string m_Name;
		entt::registry m_Registry;
		friend class Entity;
		friend class EditorScene;
	};
}