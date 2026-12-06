#include "ClaudeBridgeModule.h"

#include "ClaudeBridgeSettings.h"
#include "Core/LogCapture.h"
#include "Misc/CommandLine.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogClaudeBridge);

IMPLEMENT_MODULE(FClaudeBridgeModule, ClaudeBridge)

FClaudeBridgeModule::FClaudeBridgeModule() = default;
FClaudeBridgeModule::~FClaudeBridgeModule() = default;

FClaudeBridgeModule& FClaudeBridgeModule::Get()
{
	return FModuleManager::LoadModuleChecked<FClaudeBridgeModule>(TEXT("ClaudeBridge"));
}

bool FClaudeBridgeModule::IsAvailable()
{
	return FModuleManager::Get().IsModuleLoaded(TEXT("ClaudeBridge"));
}

void FClaudeBridgeModule::StartupModule()
{
	if (IsRunningCommandlet() || !GIsEditor)
	{
		return;
	}
	LogCapture = MakeUnique<FBridgeLogCapture>();
	GLog->AddOutputDevice(LogCapture.Get());
	// Toolsets are registered by UClaudeBridgeToolsetSubsystem once the toolset registry is up.
}

void FClaudeBridgeModule::ShutdownModule()
{
	if (LogCapture)
	{
		if (GLog)
		{
			GLog->RemoveOutputDevice(LogCapture.Get());
		}
		LogCapture.Reset();
	}
}

bool UClaudeBridgeSettings::IsPythonExecutionAllowed()
{
	return GetDefault<UClaudeBridgeSettings>()->bAllowPythonExecution
		|| FParse::Param(FCommandLine::Get(), TEXT("ClaudeBridgeAllowPython"));
}
