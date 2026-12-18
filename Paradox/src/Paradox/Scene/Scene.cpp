#include "pxpch.h"
#include "Scene.h"

#include "Paradox/Scene/Entity.h"
#include "Paradox/Scene/Components.h"
#include "Paradox/Renderer/Renderer2D.h"
#include "Paradox/Assets/AssetManager.h"
#include "Paradox/Scene/Scripts/ScriptManager.h"
#include "Paradox/Scene/Scripts/EntityScript.h"

#define RAPIDJSON_HAS_STDSTRING 1
#include <rapidjson/prettywriter.h>
#include <rapidjson/document.h>
#include <rapidjson/istreamwrapper.h>

#define SCENE_FILE_VERSION 1

namespace Paradox
{
	Scene::Scene(const std::string& name, const UUID& uuid)
		: m_Name(name), m_Registry(entt::registry())
	{
		m_AssetHandle = uuid;
	}

	void Scene::EndPlay()
	{
		// Script Components
		auto view = m_Registry.view<ScriptComponent>();
		for (auto entity : view)
		{
			ScriptComponent& scriptComp = view.get<ScriptComponent>(entity);
			for (auto& [name, script] : scriptComp)
			{
				if (script.instance)
					ScriptManager::Get().Destroy(script.instance);
			}
		}
	}

	void Scene::OnImGuiRender(float deltaTime)
	{
		PX_PROFILE_FUNCTION();

		// Script Components
		auto view = m_Registry.view<ScriptComponent>();
		for (auto entity : view)
		{
			ScriptComponent& scriptComp = view.get<ScriptComponent>(entity);
			for (auto& [name, script] : scriptComp)
			{
				if (script.scriptName.empty() || !script.instance)
					continue;

				script.instance->OnImGuiRender(deltaTime);
			}
		}
	}

	void Scene::Update(float deltaTime)
	{
		PX_PROFILE_FUNCTION();

		Camera* mainCamera = nullptr;
		glm::mat4 viewProjection;
		{ // Camera Components
			auto view = m_Registry.view<TransformComponent, CameraComponent>();
			for (auto entity : view)
			{
				TransformComponent& transform = view.get<TransformComponent>(entity);
				CameraComponent& camera = view.get<CameraComponent>(entity);
				mainCamera = &camera.camera;
				if (mainCamera)
				{
					mainCamera->UpdateProjection();
					viewProjection = mainCamera->GetProjection() * glm::inverse(transform.GetTransform());
				}
				break;
			}
		}

		if (!mainCamera)
		{
			PX_CORE_ERROR("Missing Main Camera!");
			return;
		}

		{ // Script Components
			PX_PROFILE_SCOPE("Script Update");
			auto view = m_Registry.view<ScriptComponent>();
			for (auto entity : view)
			{
				ScriptComponent& scriptComp = view.get<ScriptComponent>(entity);
				for (auto& [name, script] : scriptComp)
				{
					if (script.scriptName.empty())
						continue;

					if (!script.instance)
					{
						script.instance = ScriptManager::Get().Create(script.scriptName);
						if (!script.instance)
						{
							PX_CORE_ERROR("Failed to create Script instance for: {0}", script.scriptName);
							continue;
						}
						script.instance->m_Self = Entity(entity, this);
						script.instance->m_Scene = this;

						for (const FieldProperties& field : ScriptManager::Get().GetFields(script.scriptName))
						{
							auto it = script.fieldValues.find(field.name);
							if (it != script.fieldValues.end() && it->second.index() == field.defaultValue.index())
								field.setFunc(script.instance, it->second);
						}

						script.instance->OnCreate();
					}
					script.instance->OnUpdate(deltaTime);
				}
			}
		}
		
		Renderer2D::Begin(viewProjection);

		{ // Sprite Components
			auto view = m_Registry.view<TransformComponent, SpriteComponent>();
			for (auto entity : view)
			{
				TransformComponent& transform = view.get<TransformComponent>(entity);
				SpriteComponent& sprite = view.get<SpriteComponent>(entity);

				Reference<Texture2D> texture = sprite.texture != UUID::EMPTY ? AssetManager::Get()->GetAsset<Texture2D>(sprite.texture) : nullptr;
				if (texture)
					Renderer2D::DrawQuad(transform.GetTransform(), texture, sprite.color, sprite.tilingFactor, sprite.uv0, sprite.uv1);
				else
					Renderer2D::DrawQuad(transform.GetTransform(), sprite.color);
			}
		}

		Renderer2D::End();
	}

	void Scene::Resize(uint32_t width, uint32_t height)
	{
		auto view = m_Registry.view<CameraComponent>();
		for (auto entity : view)
		{
			CameraComponent& camera = view.get<CameraComponent>(entity);
			if (camera.useViewportSize)
				camera.camera.SetViewportSize(width, height);
		}
	}

	Entity Scene::CreateEntity(const std::string& name, const UUID& uuid)
	{
		Entity entity = Entity(m_Registry.create(), this);
		entity.AddComponent<IDComponent>(uuid);
		entity.AddComponent<TransformComponent>();
		entity.AddComponent<NameComponent>(name);
		return entity;
	}

	void Scene::DestroyEntity(Entity entity)
	{
		if (entity.HasComponents<ScriptComponent>())
		{
			ScriptComponent& scriptComp = entity.GetComponent<ScriptComponent>();
			for (auto& [name, script] : scriptComp)
				ScriptManager::Get().Destroy(script.instance);
		}
		m_Registry.destroy(entity);
	}

	Entity Scene::DuplicateEntity(Entity entity)
	{
		Entity copy = CreateEntity(entity.GetName());

		// Name and ID Components are already created.
		CopyComponentIfExists<TransformComponent>(entity, copy);
		CopyComponentIfExists<SpriteComponent>(entity, copy);
		CopyComponentIfExists<CameraComponent>(entity, copy);
		CopyComponentIfExists<ScriptComponent>(entity, copy);
		return copy;
	}

	template<typename T>
	void Scene::CopyComponentIfExists(Entity src, Entity dst)
	{
		T* comp = src.TryGetComponent<T>();
		if (!comp)
			return;
		
		T& newComp = dst.GetOrAddComponent<T>();
		newComp = *comp;
		
		if constexpr (std::is_same_v<T, ScriptComponent>)
		{
			for (auto& [name, entry] : newComp)
				entry.instance = nullptr;
		}
	}

	Entity Scene::GetEntityByHandle(const UUID& handle)
	{
		for (Entity entity : GetEntitiesWith<IDComponent>())
		{
			IDComponent& idComp = entity.GetComponent<IDComponent>();
			if (idComp.id == handle)
				return entity;
		}

		return Entity();
	}

	void Scene::Copy(Reference<Scene> dst)
	{
		dst->m_Name = m_Name;

		for (auto handle : m_Registry.view<IDComponent>())
		{
			Entity src = { handle, this };
			Entity copy = { dst->m_Registry.create(handle), dst.Get() };

			// Created Entities manually here, also copy ID and Name
			CopyComponentIfExists<IDComponent>(src, copy);
			CopyComponentIfExists<NameComponent>(src, copy);
			CopyComponentIfExists<TransformComponent>(src, copy);
			CopyComponentIfExists<SpriteComponent>(src, copy);
			CopyComponentIfExists<CameraComponent>(src, copy);
			CopyComponentIfExists<ScriptComponent>(src, copy);
		}
	}

	void Scene::Serialize(const std::filesystem::path& filePath)
	{
		if (!std::filesystem::exists(filePath))
			std::filesystem::create_directories(filePath.parent_path());

		std::ofstream file(filePath.string());
		if (!file.is_open())
		{
			PX_CORE_ERROR("Failed to open Scene file: {0}", filePath.filename().string());
			return;
		}

		rapidjson::StringBuffer buffer;
		rapidjson::PrettyWriter writer(buffer);

		writer.SetFormatOptions(rapidjson::kFormatSingleLineArray);

		writer.StartObject();
		writer.Key("FileVersion");
		writer.Int(SCENE_FILE_VERSION);
		writer.Key("Entities");
		writer.StartObject();

		m_Registry.each([&](auto entityID)
		{
			Entity entity = { entityID, this };
			if (!entity)
				return;

			writer.Key(entity.GetComponent<IDComponent>().id.ToString());
			writer.StartObject();

			writer.Key("Name");
			writer.String(entity.GetComponent<NameComponent>().name);

			if (entity.HasComponents<TransformComponent>())
			{
				const TransformComponent& transform = entity.GetComponent<TransformComponent>();
				writer.Key("Transform");
				writer.StartObject();
				writer.Key("Position");
				writer.StartArray();
				writer.Double(transform.position.x);
				writer.Double(transform.position.y);
				writer.Double(transform.position.z);
				writer.EndArray();

				writer.Key("Rotation");
				writer.StartArray();
				writer.Double(transform.rotation.x);
				writer.Double(transform.rotation.y);
				writer.Double(transform.rotation.z);
				writer.EndArray();

				writer.Key("Scale");
				writer.StartArray();
				writer.Double(transform.scale.x);
				writer.Double(transform.scale.y);
				writer.Double(transform.scale.z);
				writer.EndArray();
				writer.EndObject();
			}

			if (entity.HasComponents<SpriteComponent>())
			{
				const SpriteComponent& sprite = entity.GetComponent<SpriteComponent>();
				writer.Key("Sprite");
				writer.StartObject();
				writer.Key("Texture");
				writer.String(sprite.texture != UUID::EMPTY ? sprite.texture.ToString() : "None");
				writer.Key("Color");
				writer.StartArray();
				writer.Double(sprite.color.r);
				writer.Double(sprite.color.g);
				writer.Double(sprite.color.b);
				writer.Double(sprite.color.a);
				writer.EndArray();
				writer.Key("TilingFactor");
				writer.Double(sprite.tilingFactor);
				writer.Key("UV0");
				writer.StartArray();
				writer.Double(sprite.uv0.x);
				writer.Double(sprite.uv0.y);
				writer.EndArray();
				writer.Key("UV1");
				writer.StartArray();
				writer.Double(sprite.uv1.x);
				writer.Double(sprite.uv1.y);
				writer.EndArray();
				writer.EndObject();
			}

			if (entity.HasComponents<CameraComponent>())
			{
				const CameraComponent& camera = entity.GetComponent<CameraComponent>();
				writer.Key("Camera");
				writer.StartObject();
				writer.Key("Projection");
				writer.String(Camera::ProjectionTypeToString(camera.camera.GetProjectionType()));
				writer.Key("UseViewportSize");
				writer.Bool(camera.useViewportSize);
				writer.Key("FieldOfView");
				writer.Double(camera.camera.GetFieldOfView());
				writer.Key("OrthographicSize");
				writer.Double(camera.camera.GetOrthographicSize());
				writer.Key("NearClip");
				writer.Double(camera.camera.GetNearClip());
				writer.Key("FarClip");
				writer.Double(camera.camera.GetFarClip());
				writer.EndObject();
			}

			if (entity.HasComponents<ScriptComponent>())
			{
				const ScriptComponent& scriptComp = entity.GetComponent<ScriptComponent>();
				writer.Key("Script");
				writer.StartObject();
				for (const auto& [name, script] : scriptComp)
				{
					writer.Key(name);
					writer.StartObject();
					for (const FieldProperties& field : ScriptManager::Get().GetFields(name))
					{
						auto it = script.fieldValues.find(field.name);
						const FieldValue& value = (it != script.fieldValues.end() && it->second.index() == field.defaultValue.index()) ? it->second : field.defaultValue;

						writer.Key(field.name);
						switch (field.type)
						{
						case FieldType::Bool:
							writer.Bool(std::get<bool>(value));
							break;
						case FieldType::Int:
							writer.Int(std::get<int>(value));
							break;
						case FieldType::Float:
							writer.Double(std::get<float>(value));
							break;
						case FieldType::String:
							writer.String(std::get<std::string>(value));
							break;
						case FieldType::Vec2:
						{
							glm::vec2 vec = std::get<glm::vec2>(value);
							writer.StartArray();
							writer.Double(vec.x);
							writer.Double(vec.y);
							writer.EndArray();
							break;
						}
						case FieldType::Vec3:
						{
							glm::vec3 vec = std::get<glm::vec3>(value);
							writer.StartArray();
							writer.Double(vec.x);
							writer.Double(vec.y);
							writer.Double(vec.z);
							writer.EndArray();
							break;
						}
						case FieldType::Vec4:
						{
							glm::vec4 vec = std::get<glm::vec4>(value);
							writer.StartArray();
							writer.Double(vec.x);
							writer.Double(vec.y);
							writer.Double(vec.z);
							writer.Double(vec.w);
							writer.EndArray();
							break;
						}
						case FieldType::Uuid:
							writer.String(std::get<UUID>(value).ToString());
							break;
						}
					}
					writer.EndObject();
				}
				writer.EndObject();
			}

			writer.EndObject();
		});

		writer.EndObject();
		writer.EndObject();

		file << buffer.GetString();
		file.close();

		PX_CORE_INFO("Saved Scene file: {0}", filePath.string());
	}

	void Scene::Deserialize(const std::filesystem::path& filePath)
	{
		if (!std::filesystem::exists(filePath))
		{
			PX_CORE_ERROR("Scene file does not exist: {0}", filePath.string());
			return;
		}

		std::ifstream file(filePath.string());
		if (!file.is_open())
		{
			PX_CORE_ERROR("Failed to open Scene file: {0}", filePath.string());
			return;
		}

		rapidjson::IStreamWrapper streamWrapper(file);
		rapidjson::Document document;
		document.ParseStream(streamWrapper);

		if (document.HasParseError())
		{
			PX_CORE_ERROR("Failed to parse Scene file: {0}", filePath.string());
			return;
		}

		if (!document.HasMember("FileVersion") || !document["FileVersion"].IsInt())
		{
			PX_CORE_ERROR("Scene file is missing FileVersion: {0}", filePath.string());
			return;
		}

		uint8_t version = document["FileVersion"].GetInt();
		if (version != SCENE_FILE_VERSION)
		{
			PX_CORE_ERROR("Scene file version mismatch: {0} (expected {1})", version, SCENE_FILE_VERSION);
			return;
		}

		const rapidjson::Value& entities = document["Entities"];
		for (auto it = entities.MemberBegin(); it != entities.MemberEnd(); it++)
		{
			Entity entity = CreateEntity(it->value["Name"].GetString(), UUID(it->name.GetString()));

			if (it->value.HasMember("Transform"))
			{
				const rapidjson::Value& transformVal = it->value["Transform"];
				TransformComponent& transform = entity.GetComponent<TransformComponent>();
				transform.position = { transformVal["Position"][0].GetFloat(), transformVal["Position"][1].GetFloat() , transformVal["Position"][2].GetFloat() };
				transform.rotation = { transformVal["Rotation"][0].GetFloat(), transformVal["Rotation"][1].GetFloat() , transformVal["Rotation"][2].GetFloat() };
				transform.scale = { transformVal["Scale"][0].GetFloat(), transformVal["Scale"][1].GetFloat() , transformVal["Scale"][2].GetFloat() };
			}

			if (it->value.HasMember("Sprite"))
			{
				const rapidjson::Value& spriteVal = it->value["Sprite"];
				SpriteComponent& sprite = entity.AddComponent<SpriteComponent>();
				if (std::string(spriteVal["Texture"].GetString()).compare("None"))
					sprite.texture = UUID(spriteVal["Texture"].GetString());

				sprite.color = { spriteVal["Color"][0].GetFloat(), spriteVal["Color"][1].GetFloat(), spriteVal["Color"][2].GetFloat(), spriteVal["Color"][3].GetFloat() };
				sprite.tilingFactor = spriteVal["TilingFactor"].GetFloat();
				sprite.uv0 = { spriteVal["UV0"][0].GetFloat(), spriteVal["UV0"][1].GetFloat() };
				sprite.uv1 = { spriteVal["UV1"][0].GetFloat(), spriteVal["UV1"][1].GetFloat() };
			}

			if (it->value.HasMember("Camera"))
			{
				const rapidjson::Value& cameraVal = it->value["Camera"];
				CameraComponent& camera = entity.AddComponent<CameraComponent>();
				camera.camera.SetProjectionType(Camera::StringToProjectionType(cameraVal["Projection"].GetString()));
				camera.useViewportSize = cameraVal["UseViewportSize"].GetBool();
				camera.camera.SetFieldOfView(cameraVal["FieldOfView"].GetDouble());
				camera.camera.SetOrthographicSize(cameraVal["OrthographicSize"].GetDouble());
				camera.camera.SetNearClip(cameraVal["NearClip"].GetDouble());
				camera.camera.SetFarClip(cameraVal["FarClip"].GetDouble());
			}

			if (it->value.HasMember("Script"))
			{
				const rapidjson::Value& scriptVal = it->value["Script"];

				ScriptComponent& script = entity.AddComponent<ScriptComponent>();
				for (auto it = scriptVal.MemberBegin(); it != scriptVal.MemberEnd(); it++)
				{
					const std::string& scriptName = it->name.GetString();
					if (!script.AddScript(scriptName))
						continue;

					ScriptComponentEntry& entry = script.scripts[scriptName];
					const rapidjson::Value& fieldsVal = it->value;

					for (const FieldProperties& field : ScriptManager::Get().GetFields(scriptName))
					{
						auto member = fieldsVal.FindMember(field.name);
						if (member == fieldsVal.MemberEnd())
							continue;

						const rapidjson::Value& v = member->value;
						switch (field.type)
						{
						case FieldType::Bool:
							if (v.IsBool())
								entry.fieldValues[field.name] = v.GetBool();
							break;
						case FieldType::Int:
							if (v.IsInt())
								entry.fieldValues[field.name] = v.GetInt();
							break;
						case FieldType::Float:
							if (v.IsNumber())
								entry.fieldValues[field.name] = v.GetFloat();
							break;
						case FieldType::String:
							if (v.IsString())
								entry.fieldValues[field.name] = v.GetString();
							break;
						case FieldType::Vec2:
						{
							if (v.IsArray())
							{
								glm::vec2 vec;
								if (v[0].IsNumber())
									vec.x = v[0].GetFloat();
								if (v[1].IsNumber())
									vec.y = v[1].GetFloat();
								entry.fieldValues[field.name] = vec;
							}
							break;
						}
						case FieldType::Vec3:
						{
							if (v.IsArray())
							{
								glm::vec3 vec;
								if (v[0].IsNumber())
									vec.x = v[0].GetFloat();
								if (v[1].IsNumber())
									vec.y = v[1].GetFloat();
								if (v[2].IsNumber())
									vec.z = v[2].GetFloat();
								entry.fieldValues[field.name] = vec;
							}
							break;
						}
						case FieldType::Vec4:
						{
							if (v.IsArray())
							{
								glm::vec4 vec;
								if (v[0].IsNumber())
									vec.x = v[0].GetFloat();
								if (v[1].IsNumber())
									vec.y = v[1].GetFloat();
								if (v[2].IsNumber())
									vec.z = v[2].GetFloat();
								if (v[3].IsNumber())
									vec.w = v[3].GetFloat();
								entry.fieldValues[field.name] = vec;
							}
							break;
						}
						case FieldType::Uuid:
							if (UUID::IsValid(v.GetString()))
								entry.fieldValues[field.name] = UUID(v.GetString());
							break;
						}
					}
				}
			}
		}

		m_Name = filePath.stem().string();
		PX_CORE_INFO("Loaded Scene: {0}", m_Name);
	}
}