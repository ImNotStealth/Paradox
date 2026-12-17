#pragma once

#include "Paradox/Core/Base.h"
#include <variant>

namespace Paradox
{
	class EntityScript;
	class UUID;

	enum FieldType
	{
		Bool,
		Int,
		Float,
		String,
		Vec2,
		Vec3,
		Vec4,
		Uuid
	};

	template<typename T> struct FieldTypeOf;
	template<> struct FieldTypeOf<bool> { static constexpr FieldType value = Bool; };
	template<> struct FieldTypeOf<int> { static constexpr FieldType value = Int; };
	template<> struct FieldTypeOf<float> { static constexpr FieldType value = Float; };
	template<> struct FieldTypeOf<std::string> { static constexpr FieldType value = String; };
	template<> struct FieldTypeOf<glm::vec2> { static constexpr FieldType value = Vec2; };
	template<> struct FieldTypeOf<glm::vec3> { static constexpr FieldType value = Vec3; };
	template<> struct FieldTypeOf<glm::vec4> { static constexpr FieldType value = Vec4; };
	template<> struct FieldTypeOf<UUID> { static constexpr FieldType value = Uuid; };

	using FieldValue = std::variant<bool, int, float, std::string, glm::vec2, glm::vec3, glm::vec4, UUID>;

	struct FieldProperties
	{
		std::string name;
		FieldType type;
		FieldValue defaultValue;
		std::function<void(EntityScript*, const FieldValue&)> setFunc;
		std::function<void(EntityScript*, FieldValue&)> getFunc;
	};

	template<typename Self>
	struct FieldList
	{
		static std::vector<FieldProperties>& Get()
		{
			static std::vector<FieldProperties> l;
			return l;
		}
	};

	template<typename Self, typename F>
	bool AddField(const char* name, F Self::* member, F def)
	{
		FieldList<Self>::Get().push_back(
			{
				name, FieldTypeOf<F>::value, FieldValue(def),
				[member](EntityScript* e, const FieldValue& v)
				{
					static_cast<Self*>(e)->*member = std::get<F>(v);
				},
				[member](EntityScript* e, FieldValue& v)
				{
					v = static_cast<Self*>(e)->*member;
				}
			});
		return true;
	}
}