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