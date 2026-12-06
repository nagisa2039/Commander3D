#include "Toolsets/ClaudeBridgeToolsetSubsystem.h"

#include "ClaudeBridgeModule.h"
#include "ClaudeBridgeSettings.h"
#include "Core/UndoScope.h"
#include "Toolsets/ClaudeEditorToolset.h"
#include "Toolsets/ClaudePythonToolset.h"
#include "ToolsetRegistry/ToolsetRegistrySubsystem.h"
#include "ToolsetRegistry/UToolsetRegistry.h"

void UClaudeBridgeToolsetSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// RegisterToolsetClass silently does nothing until the registry subsystem exists.
	Collection.InitializeDependency<UToolsetRegistrySubsystem>();

	UToolsetRegistry::RegisterToolsetClass(UClaudeEditorToolset::StaticClass());
	bEditorToolsetRegistered = UToolsetRegistry::IsToolsetClassRegistered(UClaudeEditorToolset::StaticClass());

	if (UClaudeBridgeSettings::IsPythonExecutionAllowed())
	{
		UToolsetRegistry::RegisterToolsetClass(UClaudePythonToolset::StaticClass());
		bPythonToolsetRegistered = UToolsetRegistry::IsToolsetClassRegistered(UClaudePythonToolset::StaticClass());
	}

	UE_LOG(LogClaudeBridge, Display, TEXT("ClaudeBridge toolsets: editor=%s python=%s"),
		bEditorToolsetRegistered ? TEXT("registered") : TEXT("FAILED"),
		bPythonToolsetRegistered ? TEXT("registered") : (UClaudeBridgeSettings::IsPythonExecutionAllowed() ? TEXT("FAILED") : TEXT("disabled by settings")));
}

void UClaudeBridgeToolsetSubsystem::Deinitialize()
{
	FClaudeUndoScope::Get().Shutdown();
	if (bPythonToolsetRegistered)
	{
		UToolsetRegistry::UnregisterToolsetClass(UClaudePythonToolset::StaticClass());
		bPythonToolsetRegistered = false;
	}
	if (bEditorToolsetRegistered)
	{
		UToolsetRegistry::UnregisterToolsetClass(UClaudeEditorToolset::StaticClass());
		bEditorToolsetRegistered = false;
	}
	Super::Deinitialize();
}
