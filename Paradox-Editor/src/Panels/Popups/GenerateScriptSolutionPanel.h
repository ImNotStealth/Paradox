#pragma once

#include "Panels/Panel.h"

#include <future>

namespace Paradox
{
	class GenerateScriptSolutionPanel : public Panel
	{
	public:
		GenerateScriptSolutionPanel();

		void OnImGuiRender(bool* opened, float deltaTime) override;

	private:
		void Generate();

	private:
		std::future<void> m_GenerateFuture;
	};
}