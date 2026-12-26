#pragma once

#include "Panels/Panel.h"

namespace Paradox
{
	class ImGuiDemoPanel : public Panel
	{
	public:
		ImGuiDemoPanel();

		void OnImGuiRender(bool* opened, float deltaTime) override;
	};
}