#pragma once

#include <Paradox/Core/Base.h>

namespace Paradox
{
	class CommandUtils
	{
	public:
		static bool RunBuildCommand(const std::string& cmd, std::filesystem::path* outBinFilePath);
	};
}