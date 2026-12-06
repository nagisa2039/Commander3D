#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"

#include "ClaudeBridgeSettings.generated.h"

/**
 * Project settings for the ClaudeBridge toolsets (Project Settings > Plugins > Claude Bridge).
 * Stored in Config/DefaultEditorPerProjectUserSettings.ini.
 */
UCLASS(config = EditorPerProjectUserSettings, defaultconfig, meta = (DisplayName = "Claude Bridge"))
class CLAUDEBRIDGE_API UClaudeBridgeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	/**
	 * Register the ClaudePythonToolset (arbitrary Python execution in the editor) with the official MCP server.
	 * The official MCP server has no authentication, so any local process could use it: keep this off unless needed.
	 * Can also be enabled for one session with the -ClaudeBridgeAllowPython command-line switch. Requires an editor restart.
	 */
	UPROPERTY(config, EditAnywhere, Category = "Security")
	bool bAllowPythonExecution = false;

	/** An undo scope left open longer than this (seconds) is closed automatically, keeping its changes. */
	UPROPERTY(config, EditAnywhere, Category = "Undo", meta = (ClampMin = "10"))
	int32 UndoScopeTimeoutSeconds = 600;

	/** True if Python execution is allowed by the setting or the command line. */
	static bool IsPythonExecutionAllowed();
};
