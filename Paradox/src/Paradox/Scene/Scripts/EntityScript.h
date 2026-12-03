#pragma once

#include "Paradox/Scene/Entity.h"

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

	public:
		Entity m_Self;
	};
}

#define PX_SCRIPT(Type) \
		static const bool s_Script##Type = (::Paradox::ScriptManager::Get().Register(#Type, []() -> ::Paradox::EntityScript* { return new Type(); }), true)