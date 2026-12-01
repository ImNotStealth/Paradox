#pragma once

#include "Paradox/Core/Base.h"

namespace Paradox
{
	class PARADOX_API EntityScript
	{
	public:
		virtual ~EntityScript() = default;

		virtual void OnCreate() {}
		virtual void OnUpdate() {}
		virtual void OnDestroy() {}
	};
}

#define PX_SCRIPT(Type) \
		static const bool s_Script##Type = (::Paradox::ScriptManager::Get().Register(#Type, []() -> ::Paradox::EntityScript* { return new Type(); }), true)