#pragma once

#include "Paradox/Core/Base.h"
#include "Paradox/Scene/UUID.h"
#include "Paradox/Renderer/Camera.h"
#include "Paradox/Scene/Scripts/ScriptFields.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/glm.hpp>
#include <glm/gtx/quaternion.hpp>
#include <any>

namespace Paradox
{
	struct IDComponent
	{
		UUID id;
	};

	struct NameComponent
	{
		std::string name;
	};

	struct TransformComponent
	{
		glm::vec3 position = { 0.0f, 0.0f, 0.0f };
		glm::vec3 rotation = { 0.0f, 0.0f, 0.0f };
		glm::vec3 scale = { 1.0f, 1.0f, 1.0f };

		[[nodiscard]] glm::mat4 GetTransform() const
		{
			glm::mat4 rotationMat = glm::toMat4(glm::quat(rotation));
			return glm::translate(glm::mat4(1.0f), position) * rotationMat * glm::scale(glm::mat4(1.0f), scale);
		}
	};

	struct SpriteComponent
	{
		UUID texture = UUID::EMPTY;
		glm::vec4 color = glm::vec4(1.f);
		float tilingFactor = 1.f;
		glm::vec2 uv0 = { 0.f, 0.f }, uv1 = { 1.f, 1.f };
	};

	struct CameraComponent
	{
		Camera camera;
		bool useViewportSize = true;
	};

	struct ScriptComponentEntry
	{
		std::string scriptName;
		class EntityScript* instance = nullptr;
		std::unordered_map<std::string, FieldValue> fieldValues;
	};

	struct ScriptComponent
	{
		std::map<std::string, ScriptComponentEntry> scripts;

		bool AddScript(const std::string& scriptName)
		{
			if (scripts.find(scriptName) != scripts.end())
			{
				PX_CORE_ERROR("Failed to add {0} as it already exists on this Entity.", scriptName);
				return false;
			}
			scripts[scriptName] = { scriptName };
			return true;
		}

		void RemoveScript(const std::string& scriptName)
		{
			scripts.erase(scriptName);
		}

		template<typename T>
		T* GetScript(const std::string& scriptName)
		{
			auto it = scripts.find(scriptName);
			if (it == scripts.end())
				return nullptr;
			return Cast<T>(it->second.instance);
		}

		std::map<std::string, ScriptComponentEntry>::iterator begin() { return scripts.begin(); }
		std::map<std::string, ScriptComponentEntry>::iterator end() { return scripts.end(); }

		std::map<std::string, ScriptComponentEntry>::const_iterator begin() const { return scripts.begin(); }
		std::map<std::string, ScriptComponentEntry>::const_iterator end() const { return scripts.end(); }
	};
}