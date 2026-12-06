#pragma once

#include "CoreMinimal.h"
#include "ToolsetRegistry/ToolsetDefinition.h"
#include "Toolsets/ClaudeToolsetTypes.h"

#include "ClaudeEditorToolset.generated.h"

/**
 * Editor status, log cursors, console commands and per-operation undo, added to the official MCP by the ClaudeBridge plugin.
 *
 * Undo: wrap a multi-step change in BeginUndoScope / EndUndoScope. Everything changed in between (including by other
 * toolsets) becomes ONE entry the user can undo with Ctrl+Z. Without a scope, some official tools record no undo entry
 * at all, or get merged with earlier changes.
 *
 * Logs: GetStatus returns LogCursor. Do something, then ReadLog(SinceCursor = that cursor, MinVerbosity = "Warning")
 * to see exactly the warnings and errors it caused.
 */
UCLASS(BlueprintType)
class UClaudeEditorToolset : public UToolsetDefinition
{
	GENERATED_BODY()

public:
	virtual FString GetToolsetVersion() const override { return TEXT("0.2"); }

	/**
	 * Returns the editor's state: project, open level, Play-In-Editor state, unsaved levels/assets, UI language,
	 * whether Python execution is enabled, the current log cursor, the open undo scope and anything blocking the editor.
	 * Call this first, and check ProjectFile to make sure you are talking to the intended project's editor.
	 */
	UFUNCTION(meta = (AICallable), Category = "ClaudeEditorToolset")
	static FClaudeEditorStatus GetStatus();

	/**
	 * Reads the editor output log.
	 * @param SinceCursor 0 = the newest matching lines. Otherwise only lines at or after this cursor (from GetStatus.LogCursor or a previous NextCursor).
	 * @param MinVerbosity Only lines at this severity or worse: Fatal, Error, Warning, Display, Log, Verbose, or All.
	 * @param Categories Comma-separated log categories to include, e.g. "LogBlueprint,LogPython", or All.
	 * @param Grep Case-insensitive substring filter on the message; "*" = no filter.
	 * @param Limit Maximum number of lines (1-2000).
	 */
	UFUNCTION(meta = (AICallable), Category = "ClaudeEditorToolset")
	static FClaudeLogPage ReadLog(int64 SinceCursor = 0, const FString& MinVerbosity = TEXT("All"), const FString& Categories = TEXT("All"),
		const FString& Grep = TEXT("*"), int32 Limit = 200);

	/**
	 * Runs an Unreal console command, like typing it in the editor's Cmd box (e.g. "stat unit", "r.ScreenPercentage 50").
	 * @param Command The console command line.
	 * @param Target "auto" (PIE world if Play-In-Editor is running, else the editor world), "editor" or "pie".
	 */
	UFUNCTION(meta = (AICallable), Category = "ClaudeEditorToolset")
	static FClaudeConsoleResult RunConsoleCommand(const FString& Command, const FString& Target = TEXT("auto"));

	/**
	 * Opens an undo scope: everything changed until EndUndoScope becomes one entry in Edit > Undo History, named Label.
	 * Use one scope per logical change the user might want to revert (e.g. "Claude: build the arena walls").
	 * Fails during Play-In-Editor or if a scope is already open. A scope left open is closed automatically after a timeout.
	 * @param Label Name shown in the editor's undo history.
	 */
	UFUNCTION(meta = (AICallable), Category = "ClaudeEditorToolset")
	static void BeginUndoScope(const FString& Label);

	/**
	 * Closes the open undo scope. If nothing undoable was recorded the scope is discarded (RecordCount = 0).
	 */
	UFUNCTION(meta = (AICallable), Category = "ClaudeEditorToolset")
	static FClaudeUndoScopeResult EndUndoScope();

	/**
	 * Undoes the most recent undo entries, like pressing Ctrl+Z.
	 * @param Steps How many entries to undo.
	 * @return Titles of the undone entries, most recent first.
	 */
	UFUNCTION(meta = (AICallable), Category = "ClaudeEditorToolset")
	static TArray<FString> Undo(int32 Steps = 1);

	/**
	 * Redoes undone entries, like pressing Ctrl+Y.
	 * @param Steps How many entries to redo.
	 * @return Titles of the redone entries.
	 */
	UFUNCTION(meta = (AICallable), Category = "ClaudeEditorToolset")
	static TArray<FString> Redo(int32 Steps = 1);

	/**
	 * Returns the editor's undo history, most recent first.
	 * @param MaxEntries Maximum number of entries.
	 */
	UFUNCTION(meta = (AICallable), Category = "ClaudeEditorToolset")
	static TArray<FClaudeUndoEntry> GetUndoHistory(int32 MaxEntries = 20);

	/**
	 * Closes the editor. Refuses if there are unsaved levels or assets unless bDiscardUnsaved is true.
	 * Only call this when the user asked for it; never discard unsaved work without the user's agreement.
	 * @param bDiscardUnsaved Close even though unsaved changes will be lost.
	 */
	UFUNCTION(meta = (AICallable), Category = "ClaudeEditorToolset")
	static FString QuitEditor(bool bDiscardUnsaved = false);
};
