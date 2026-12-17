#pragma once

#include "Paradox/Scene/Entity.h"
#include "Paradox/Scene/Scripts/ScriptFields.h"
#include "Paradox/Scene/Scripts/ScriptManager.h"

namespace Paradox
{
	class PARADOX_API EntityScript
	{
	public:
		virtual ~EntityScript() = default;

		virtual void OnCreate() {}
		virtual void OnImGuiRender(float deltaTime) {}
		virtual void OnUpdate(float deltaTime) {}
		virtual void OnDestroy() {}

	protected:
		Entity m_Self;
		Scene* m_Scene = nullptr;

		friend Scene;
	};

	template<typename T>
	EntityScript* CreateScript() { return new T(); }
}

#define PX_BODY(Type) \
	using Self = Type; \
	static inline const bool s_InternalDoNotUse_Script##Type = (::Paradox::ScriptManager::Register( \
		#Type, &::Paradox::CreateScript<Type>, &::Paradox::FieldList<Type>::Get), true)

#define PX_PROPERTY(Type, Name, DefaultValue) \
	Type Name = DefaultValue; \
	static inline const bool s_InternalDoNotUse_##Name = ::Paradox::AddField<Self, Type>(#Name, &Self::Name, DefaultValue)
