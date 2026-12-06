#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

CLAUDEBRIDGE_API DECLARE_LOG_CATEGORY_EXTERN(LogClaudeBridge, Log, All);

class FBridgeLogCapture;

class FClaudeBridgeModule : public IModuleInterface
{
public:
	FClaudeBridgeModule();
	virtual ~FClaudeBridgeModule() override;

	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static FClaudeBridgeModule& Get();
	static bool IsAvailable();

	/** Ring buffer of recent output log lines (null when running as a commandlet). */
	FBridgeLogCapture* GetLogCapture() const { return LogCapture.Get(); }

private:
	TUniquePtr<FBridgeLogCapture> LogCapture;
};
