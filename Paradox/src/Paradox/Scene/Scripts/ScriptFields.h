#pragma once

#include "Paradox/Core/Base.h"
#include <variant>

namespace Paradox
{
	class EntityScript;

	enum FieldType
	{
		Bool,
		Int,
		Float,
		String
	};

	template<typename T> struct FieldTypeOf;
	template<> struct FieldTypeOf<bool> { static constexpr FieldType value = Bool; };
	template<> struct FieldTypeOf<int> { static constexpr FieldType value = Int; };
	template<> struct FieldTypeOf<float> { static constexpr FieldType value = Float; };
	template<> struct FieldTypeOf<std::string> { static constexpr FieldType value = String; };

	using FieldValue = std::variant<bool, int, float, std::string>;

	struct FieldProperties
	{
		std::string name;
		FieldType type;
		FieldValue defaultValue;
		std::function<void(EntityScript*, const FieldValue&)> applyFunc;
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
				}
			});
		return true;
	}
}