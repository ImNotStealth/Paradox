#include "CommandUtils.h"

#ifdef PX_PLATFORM_WINDOWS
#define POPEN _popen
#define PCLOSE _pclose
#elif defined(PX_PLATFORM_LINUX)
#define POPEN popen
#define PCLOSE pclose
#endif

namespace Paradox
{
	bool CommandUtils::RunBuildCommand(const std::string& cmd, std::filesystem::path* outBinFilePath)
	{
		FILE* pipe = POPEN(("(" + cmd + ") 2>&1").c_str(), "r");

		if (!pipe)
			return false;

		const std::string binPathPrefix = "PX_BIN_PATH=";

		char buffer[512];
		while (fgets(buffer, sizeof(buffer), pipe))
		{
			std::string line(buffer);
			while (!line.empty() && (line.back() == '\n' || line.back() == '\r'))
				line.pop_back();

			const size_t pos = line.find(binPathPrefix);
			if (pos != std::string::npos && outBinFilePath)
				*outBinFilePath = line.substr(pos + binPathPrefix.size());

			std::string lineLower = line;
			std::transform(lineLower.begin(), lineLower.end(), lineLower.begin(),
				[](unsigned char c) { return (unsigned char)std::tolower(c); });

			if (lineLower.find("error") != std::string::npos)
				PX_ERROR("{0}", line);
			else
				PX_INFO("{0}", line);
		}

		const int exitCode = PCLOSE(pipe);
		return exitCode == 0;
	}
}
