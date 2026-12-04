#pragma once

#include "Panels/Panel.h"

#include <future>

namespace Paradox
{
	class CompileScriptsPanel : public Panel
	{
	public:
		CompileScriptsPanel();

		void OnImGuiRender(bool* opened, float deltaTime) override;

	private:
		void Compile();

	private:
		std::future<void> m_CompileFuture;
	};
}