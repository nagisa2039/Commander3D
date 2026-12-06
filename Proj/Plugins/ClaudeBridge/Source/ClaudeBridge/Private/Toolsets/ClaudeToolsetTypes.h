#pragma once

#include "CoreMinimal.h"

#include "ClaudeToolsetTypes.generated.h"

/** One line of the editor output log. */
USTRUCT(BlueprintType)
struct FClaudeLogLine
{
	GENERATED_BODY()

	/** Cursor of this line; pass Seq + 1 as SinceCursor to continue after it. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	int64 Seq = 0;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString Time;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString Category;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString Verbosity;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString Message;
};

USTRUCT(BlueprintType)
struct FClaudeLogPage
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	TArray<FClaudeLogLine> Lines;

	/** Pass as SinceCursor to read only lines written after this page. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	int64 NextCursor = 0;

	/** More matching lines exist (raise Limit or narrow the filters). */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	bool bHasMore = false;

	/** Some lines after SinceCursor were already dropped from the in-memory buffer. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	bool bMissedLines = false;
};

USTRUCT(BlueprintType)
struct FClaudeEditorStatus
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString ProjectName;

	/** Absolute path of the .uproject this editor has open. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString ProjectFile;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString EngineVersion;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	int32 ProcessId = 0;

	/** Package of the level open in the editor, e.g. /Game/Maps/Main (or /Temp/Untitled_1 if never saved). */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString EditorLevel;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	bool bPieActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	bool bPieSimulating = false;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	TArray<FString> UnsavedLevels;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	TArray<FString> UnsavedAssets;

	/** Editor UI culture, e.g. "en" or "ja". */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString UiCulture;

	/** The official Blueprint graph DSL only works when this is true. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	bool bUiIsEnglish = false;

	/** Whether ClaudeBridge.ClaudePythonToolset (ExecutePython) is registered. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	bool bPythonExecutionAllowed = false;

	/** Current log cursor: pass to ReadLog as SinceCursor to see only what is logged from now on. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	int64 LogCursor = 0;

	/** Label of the open undo scope, empty if none. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString OpenUndoScope;

	/** A modal dialog or progress bar is blocking the editor; a human may need to act. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString BlockedBy;
};

USTRUCT(BlueprintType)
struct FClaudeConsoleResult
{
	GENERATED_BODY()

	/** "editor" or "pie". */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString Target;

	/** False if no handler recognised the command. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	bool bHandled = false;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString Output;

	/** Log lines written while the command ran. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	TArray<FClaudeLogLine> LogLines;
};

USTRUCT(BlueprintType)
struct FClaudeUndoScopeResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString Label;

	/** True if the scope recorded changes and is now one entry in Edit > Undo History. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	bool bRecorded = false;

	/** Number of object records captured (0 = nothing undoable happened; the scope was discarded). */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	int32 RecordCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	float SecondsOpen = 0.f;
};

USTRUCT(BlueprintType)
struct FClaudeUndoEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString Title;

	/** True for entries that were undone and can be redone. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	bool bUndone = false;
};

USTRUCT(BlueprintType)
struct FClaudePythonResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	bool bSuccess = false;

	/** For Mode "evaluate": the value. On failure: the Python traceback. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString Result;

	/** print() output and Python warnings/errors, in order. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	TArray<FString> Output;

	/** Engine warnings and errors logged while the script ran. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	TArray<FClaudeLogLine> EngineWarnings;

	/** "own" = recorded as its own undo entry, "scope" = recorded into the open undo scope, "none" = nothing undoable recorded. */
	UPROPERTY(BlueprintReadOnly, Category = "ClaudeBridge")
	FString Undo;
};
