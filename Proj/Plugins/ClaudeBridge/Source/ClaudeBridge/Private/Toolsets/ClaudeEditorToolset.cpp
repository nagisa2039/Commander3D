#include "Toolsets/ClaudeEditorToolset.h"

#include "ClaudeBridgeModule.h"
#include "ClaudeBridgeSettings.h"
#include "Core/LogCapture.h"
#include "Core/UndoScope.h"
#include "Editor.h"
#include "Editor/Transactor.h"
#include "Engine/World.h"
#include "FileHelpers.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformProcess.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Logging/LogVerbosity.h"
#include "Misc/App.h"
#include "Misc/EngineVersion.h"
#include "Misc/Paths.h"
#include "Misc/StringOutputDevice.h"
#include "UObject/Package.h"
#include "Widgets/SWindow.h"

namespace ClaudeBridgeToolsets
{
	FClaudeLogLine ToStruct(const FCapturedLogLine& Line)
	{
		FClaudeLogLine Out;
		Out.Seq = (int64)Line.Seq;
		Out.Time = Line.TimeUtc.ToIso8601();
		Out.Category = Line.Category.ToString();
		Out.Verbosity = ToString(Line.Verbosity);
		Out.Message = Line.Message.TrimEnd();
		return Out;
	}

	TArray<FClaudeLogLine> ToStructs(const TArray<FCapturedLogLine>& Lines)
	{
		TArray<FClaudeLogLine> Out;
		Out.Reserve(Lines.Num());
		for (const FCapturedLogLine& Line : Lines)
		{
			Out.Add(ToStruct(Line));
		}
		return Out;
	}

	FBridgeLogCapture* GetLogCapture()
	{
		return FClaudeBridgeModule::IsAvailable() ? FClaudeBridgeModule::Get().GetLogCapture() : nullptr;
	}

	FString GetBlockingReason()
	{
		if (GIsSlowTask)
		{
			return TEXT("A progress dialog (slow task) is running.");
		}
		if (FSlateApplication::IsInitialized())
		{
			if (const TSharedPtr<SWindow> Modal = FSlateApplication::Get().GetActiveModalWindow())
			{
				return FString::Printf(TEXT("A modal dialog is open: \"%s\". A human needs to close it."), *Modal->GetTitle().ToString());
			}
		}
		return FString();
	}

	void GetDirtyPackageNames(TArray<FString>& OutLevels, TArray<FString>& OutAssets)
	{
		TArray<UPackage*> Worlds;
		TArray<UPackage*> Content;
		FEditorFileUtils::GetDirtyWorldPackages(Worlds);
		FEditorFileUtils::GetDirtyContentPackages(Content);
		for (UPackage* P : Worlds) { if (P) OutLevels.Add(P->GetName()); }
		for (UPackage* P : Content) { if (P) OutAssets.Add(P->GetName()); }
	}
}

using namespace ClaudeBridgeToolsets;

FClaudeEditorStatus UClaudeEditorToolset::GetStatus()
{
	FClaudeEditorStatus S;
	S.ProjectName = FApp::GetProjectName();
	S.ProjectFile = FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath());
	S.EngineVersion = FEngineVersion::Current().ToString();
	S.ProcessId = (int32)FPlatformProcess::GetCurrentProcessId();

	if (GEditor)
	{
		if (UWorld* World = GEditor->GetEditorWorldContext().World())
		{
			S.EditorLevel = World->GetOutermost()->GetName();
		}
		S.bPieActive = GEditor->PlayWorld != nullptr;
		S.bPieSimulating = S.bPieActive && GEditor->bIsSimulatingInEditor;
	}

	GetDirtyPackageNames(S.UnsavedLevels, S.UnsavedAssets);

	FInternationalization& I18N = FInternationalization::Get();
	S.UiCulture = I18N.GetCurrentLanguage()->GetName();
	S.bUiIsEnglish = I18N.GetCurrentLanguage()->GetTwoLetterISOLanguageName() == TEXT("en");
	S.bPythonExecutionAllowed = UClaudeBridgeSettings::IsPythonExecutionAllowed();

	if (const FBridgeLogCapture* Logs = GetLogCapture())
	{
		S.LogCursor = (int64)Logs->GetNextSeq();
	}
	if (FClaudeUndoScope::Get().IsOpen())
	{
		S.OpenUndoScope = FClaudeUndoScope::Get().GetLabel();
	}
	S.BlockedBy = GetBlockingReason();
	return S;
}

FClaudeLogPage UClaudeEditorToolset::ReadLog(int64 SinceCursor, const FString& MinVerbosity, const FString& Categories, const FString& Grep, int32 Limit)
{
	FClaudeLogPage Page;
	const FBridgeLogCapture* Logs = GetLogCapture();
	if (!Logs)
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Log capture is not available."));
		return Page;
	}

	FLogQuery Query;
	Query.SinceSeq = SinceCursor > 0 ? (uint64)SinceCursor : 0;
	// Empty-string defaults are not supported by the toolset schema generator, so "All" / "*" mean "no filter".
	Query.Grep = Grep == TEXT("*") ? FString() : Grep;
	Query.Limit = FMath::Clamp(Limit, 1, 2000);
	if (!MinVerbosity.IsEmpty() && !MinVerbosity.Equals(TEXT("All"), ESearchCase::IgnoreCase))
	{
		const ELogVerbosity::Type Parsed = ParseLogVerbosityFromString(MinVerbosity);
		if (Parsed == ELogVerbosity::NoLogging)
		{
			UKismetSystemLibrary::RaiseScriptError(FString::Printf(
				TEXT("Unknown MinVerbosity '%s'. Use Fatal, Error, Warning, Display, Log, Verbose or VeryVerbose."), *MinVerbosity));
			return Page;
		}
		Query.MaxVerbosity = Parsed;
	}
	TArray<FString> CategoryNames;
	if (!Categories.Equals(TEXT("All"), ESearchCase::IgnoreCase))
	{
		Categories.ParseIntoArray(CategoryNames, TEXT(","), /*CullEmpty*/ true);
	}
	for (FString& Name : CategoryNames)
	{
		Query.Categories.Add(FName(*Name.TrimStartAndEnd()));
	}

	const FLogQueryResult R = Logs->Query(Query);
	Page.Lines = ToStructs(R.Lines);
	Page.NextCursor = (int64)R.NextCursor;
	Page.bHasMore = R.bHasMore;
	Page.bMissedLines = R.bMissedLines;
	return Page;
}

FClaudeConsoleResult UClaudeEditorToolset::RunConsoleCommand(const FString& Command, const FString& Target)
{
	FClaudeConsoleResult Result;
	if (Command.TrimStartAndEnd().IsEmpty())
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Command is empty."));
		return Result;
	}
	if (!GEditor)
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Editor not found."));
		return Result;
	}

	UWorld* PlayWorld = GEditor->PlayWorld;
	bool bUsePie = false;
	if (Target.Equals(TEXT("pie"), ESearchCase::IgnoreCase))
	{
		if (!PlayWorld)
		{
			UKismetSystemLibrary::RaiseScriptError(TEXT("Target is 'pie' but Play-In-Editor is not running."));
			return Result;
		}
		bUsePie = true;
	}
	else if (Target.IsEmpty() || Target.Equals(TEXT("auto"), ESearchCase::IgnoreCase))
	{
		bUsePie = PlayWorld != nullptr;
	}
	else if (!Target.Equals(TEXT("editor"), ESearchCase::IgnoreCase))
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Target must be 'auto', 'editor' or 'pie'."));
		return Result;
	}

	FBridgeLogCapture* Logs = GetLogCapture();
	const uint64 LogStart = Logs ? Logs->GetNextSeq() : 0;
	Result.bHandled = true;

	if (bUsePie)
	{
		if (APlayerController* PC = PlayWorld->GetFirstPlayerController())
		{
			// Same path as typing in the PIE console, so exec functions on the controller / cheat manager work.
			Result.Output = PC->ConsoleCommand(Command, /*bWriteToLog*/ true);
		}
		else
		{
			FStringOutputDevice Device;
			Device.SetAutoEmitLineTerminator(true);
			Result.bHandled = GEditor->Exec(PlayWorld, *Command, Device);
			Result.Output = Device;
		}
	}
	else
	{
		FStringOutputDevice Device;
		Device.SetAutoEmitLineTerminator(true);
		Result.bHandled = GEditor->Exec(GEditor->GetEditorWorldContext().World(), *Command, Device);
		Result.Output = Device;
	}
	Result.Target = bUsePie ? TEXT("pie") : TEXT("editor");

	if (Logs)
	{
		FLogQuery Query;
		Query.SinceSeq = LogStart;
		Query.Limit = 200;
		Result.LogLines = ToStructs(Logs->Query(Query).Lines);
	}
	return Result;
}

void UClaudeEditorToolset::BeginUndoScope(const FString& Label)
{
	const FString Error = FClaudeUndoScope::Get().Begin(Label, GetDefault<UClaudeBridgeSettings>()->UndoScopeTimeoutSeconds);
	if (!Error.IsEmpty())
	{
		UKismetSystemLibrary::RaiseScriptError(Error);
	}
}

FClaudeUndoScopeResult UClaudeEditorToolset::EndUndoScope()
{
	FClaudeUndoScopeResult Result;
	const FClaudeUndoScope::FEndResult End = FClaudeUndoScope::Get().End(TEXT("EndUndoScope"));
	if (!End.bWasOpen)
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("No undo scope is open (it may have timed out, or Play-In-Editor closed it)."));
		return Result;
	}
	Result.Label = End.Label;
	Result.bRecorded = End.bRecorded;
	Result.RecordCount = End.RecordCount;
	Result.SecondsOpen = (float)End.SecondsOpen;
	return Result;
}

TArray<FString> UClaudeEditorToolset::Undo(int32 Steps)
{
	TArray<FString> Titles;
	if (!GEditor || !GEditor->Trans)
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Editor not found."));
		return Titles;
	}
	if (FClaudeUndoScope::Get().IsOpen())
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("An undo scope is open. Call EndUndoScope first."));
		return Titles;
	}
	for (int32 i = 0; i < FMath::Clamp(Steps, 1, 100); ++i)
	{
		FText Title;
		if (!GEditor->Trans->CanUndo(&Title))
		{
			break;
		}
		const FString TitleString = GEditor->Trans->GetUndoContext().Title.ToString();
		if (!GEditor->UndoTransaction())
		{
			break;
		}
		Titles.Add(TitleString);
	}
	if (Titles.IsEmpty())
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Nothing to undo."));
	}
	return Titles;
}

TArray<FString> UClaudeEditorToolset::Redo(int32 Steps)
{
	TArray<FString> Titles;
	if (!GEditor || !GEditor->Trans)
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Editor not found."));
		return Titles;
	}
	if (FClaudeUndoScope::Get().IsOpen())
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("An undo scope is open. Call EndUndoScope first."));
		return Titles;
	}
	for (int32 i = 0; i < FMath::Clamp(Steps, 1, 100); ++i)
	{
		FText Title;
		if (!GEditor->Trans->CanRedo(&Title))
		{
			break;
		}
		const FString TitleString = GEditor->Trans->GetRedoContext().Title.ToString();
		if (!GEditor->RedoTransaction())
		{
			break;
		}
		Titles.Add(TitleString);
	}
	if (Titles.IsEmpty())
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Nothing to redo."));
	}
	return Titles;
}

TArray<FClaudeUndoEntry> UClaudeEditorToolset::GetUndoHistory(int32 MaxEntries)
{
	TArray<FClaudeUndoEntry> Entries;
	if (!GEditor || !GEditor->Trans)
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Editor not found."));
		return Entries;
	}
	const int32 QueueLength = GEditor->Trans->GetQueueLength();
	const int32 UndoneCount = GEditor->Trans->GetUndoCount(); // the newest UndoneCount entries are undone (redo-able)
	const int32 Max = FMath::Clamp(MaxEntries, 1, 500);
	for (int32 i = QueueLength - 1; i >= 0 && Entries.Num() < Max; --i)
	{
		if (const FTransaction* T = GEditor->Trans->GetTransaction(i))
		{
			FClaudeUndoEntry& Entry = Entries.AddDefaulted_GetRef();
			Entry.Title = T->GetTitle().ToString();
			Entry.bUndone = i >= QueueLength - UndoneCount;
		}
	}
	return Entries;
}

FString UClaudeEditorToolset::QuitEditor(bool bDiscardUnsaved)
{
	if (!GEditor)
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Editor not found."));
		return FString();
	}
	TArray<FString> Levels;
	TArray<FString> Assets;
	GetDirtyPackageNames(Levels, Assets);
	const int32 DirtyCount = Levels.Num() + Assets.Num();
	if (DirtyCount > 0 && !bDiscardUnsaved)
	{
		UKismetSystemLibrary::RaiseScriptError(FString::Printf(
			TEXT("Refusing to quit: %d unsaved package(s) (%s). Ask the user to save, or pass bDiscardUnsaved=true if they agreed to lose them."),
			DirtyCount, *FString::Join(Levels.Num() ? Levels : Assets, TEXT(", "))));
		return FString();
	}

	FClaudeUndoScope::Get().End(TEXT("QuitEditor"));
	if (DirtyCount > 0)
	{
		// Clear dirty flags so the editor does not show a "Save changes?" dialog on the way out.
		TArray<UPackage*> Worlds;
		TArray<UPackage*> Content;
		FEditorFileUtils::GetDirtyWorldPackages(Worlds);
		FEditorFileUtils::GetDirtyContentPackages(Content);
		for (UPackage* P : Worlds) { if (P) P->SetDirtyFlag(false); }
		for (UPackage* P : Content) { if (P) P->SetDirtyFlag(false); }
		UE_LOG(LogClaudeBridge, Warning, TEXT("QuitEditor: discarding %d unsaved package(s)."), DirtyCount);
	}
	// Deferred so this tool call can still send its response before shutdown begins.
	GEngine->DeferredCommands.Add(TEXT("QUIT_EDITOR"));
	return DirtyCount > 0
		? FString::Printf(TEXT("Closing the editor; %d unsaved package(s) discarded."), DirtyCount)
		: FString(TEXT("Closing the editor."));
}
