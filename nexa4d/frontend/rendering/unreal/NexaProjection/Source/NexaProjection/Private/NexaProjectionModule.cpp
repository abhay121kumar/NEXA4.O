// NEXA projection adapter module. Projection only: world state lives in the kernel.
//
// The module also opens NEXA's own debug log for the application (owner rule 2026-09-27): one file per day under
// <repo>/logs/app in the company's line format, and a forwarder so every line still appears in Unreal's log.
#include "Modules/ModuleManager.h"
#include "Misc/Paths.h"

#include "NexaLog.h"
#include "nexa/foundation/log_paths.hpp"

// The one logger every module writes through (see NexaLog.h): this DLL's Logger::instance(), which StartupModule opens.
void NexaLogLine(nexa::foundation::LogLevel Level, const char* File, const char* Function, int Line, const std::string& Message)
{
	nexa::foundation::Logger::instance().log(Level, File, Function, Line, Message);
}

class FNexaProjectionModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		auto& Log = nexa::foundation::Logger::instance();
		Log.setConsole(&NexaForwardToUnrealLog);
		const std::string ProjectDir(TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(FPaths::ProjectDir())));
		const auto File = Log.openDaily(nexa::foundation::logDir("app", ProjectDir), "nexa-studio");
		NEXA_UE_LOG(Display, TEXT("Executing NEXA Studio : projection module started, debug log %s"), UTF8_TO_TCHAR(File.string().c_str()));
		NEXA_UE_LOG(Display, TEXT("Command line : %s"), FCommandLine::Get());
	}
	virtual void ShutdownModule() override
	{
		NEXA_UE_LOG(Display, TEXT("NEXA Studio : projection module shutting down"));
		nexa::foundation::Logger::instance().close();
	}
};

IMPLEMENT_MODULE(FNexaProjectionModule, NexaProjection);
