#pragma once

#include "CoreMinimal.h"
#include "ToolsetRegistry/ToolsetDefinition.h"
#include "Toolsets/ClaudeToolsetTypes.h"

#include "ClaudePythonToolset.generated.h"

/**
 * Runs arbitrary Python in the Unreal Editor (the `unreal` module), for anything no other toolset covers.
 * Only registered when the project enables it (Project Settings > Plugins > Claude Bridge > Allow Python Execution).
 */
UCLASS(BlueprintType)
class UClaudePythonToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	virtual FString GetToolsetVersion() const override { return TEXT("0.2"); }

	/**
	 * Executes Python in the editor and returns its printed output, result and any engine warnings.
	 * Use print() to return information and keep it compact. Prefer editor subsystems, e.g.
	 * unreal.get_editor_subsystem(unreal.EditorActorSubsystem). When unsure of an API, inspect it first with dir() / help().
	 * Changes are recorded as one undo entry (or go into the open undo scope). Nothing is saved unless the script saves.
	 * @param Code Python source.
	 * @param Mode "file" (multi-line script, default), "statement" (one statement, prints its value) or "evaluate" (one expression, returned in Result).
	 * @param UndoLabel Name of the undo entry, e.g. "Claude: place 10 trees". Ignored inside an undo scope.
	 */
	UFUNCTION(meta = (AICallable), Category = "ClaudePythonToolset")
	static FClaudePythonResult ExecutePython(const FString& Code, const FString& Mode = TEXT("file"), const FString& UndoLabel = TEXT("Claude: Python script"));
};
