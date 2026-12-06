#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"

#include "ClaudeBridgeToolsetSubsystem.generated.h"

/** Registers the ClaudeBridge toolsets with the toolset registry used by the official MCP server. */
UCLASS()
class UClaudeBridgeToolsetSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	bool bEditorToolsetRegistered = false;
	bool bPythonToolsetRegistered = false;
};
