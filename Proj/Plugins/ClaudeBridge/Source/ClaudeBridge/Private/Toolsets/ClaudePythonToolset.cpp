#include "Toolsets/ClaudePythonToolset.h"

#include "ClaudeBridgeModule.h"
#include "ClaudeBridgeSettings.h"
#include "Core/LogCapture.h"
#include "Core/UndoScope.h"
#include "IPythonScriptPlugin.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PythonScriptTypes.h"

namespace ClaudeBridgeToolsets
{
	FClaudeLogLine ToStruct(const FCapturedLogLine& Line);
	FBridgeLogCapture* GetLogCapture();
}

FClaudePythonResult UClaudePythonToolset::ExecutePython(const FString& Code, const FString& Mode, const FString& UndoLabel)
{
	using namespace ClaudeBridgeToolsets;
	FClaudePythonResult Result;

	if (!UClaudeBridgeSettings::IsPythonExecutionAllowed())
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Python execution is disabled for this project (Claude Bridge settings)."));
		return Result;
	}
	IPythonScriptPlugin* Python = IPythonScriptPlugin::Get();
	if (!Python || !Python->IsPythonAvailable())
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Python is not available. Enable the Python Editor Script Plugin and restart the editor."));
		return Result;
	}
	if (Code.TrimStartAndEnd().IsEmpty())
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Code is empty."));
		return Result;
	}

	FPythonCommandEx Command;
	Command.Command = Code;
	Command.Flags = EPythonCommandFlags::Unattended;
	Command.FileExecutionScope = EPythonFileExecutionScope::Private;
	if (Mode.IsEmpty() || Mode.Equals(TEXT("file"), ESearchCase::IgnoreCase))
	{
		Command.ExecutionMode = EPythonCommandExecutionMode::ExecuteFile;
	}
	else if (Mode.Equals(TEXT("statement"), ESearchCase::IgnoreCase))
	{
		Command.ExecutionMode = EPythonCommandExecutionMode::ExecuteStatement;
	}
	else if (Mode.Equals(TEXT("evaluate"), ESearchCase::IgnoreCase))
	{
		Command.ExecutionMode = EPythonCommandExecutionMode::EvaluateStatement;
	}
	else
	{
		UKismetSystemLibrary::RaiseScriptError(TEXT("Mode must be 'file', 'statement' or 'evaluate'."));
		return Result;
	}

	UE_LOG(LogClaudeBridge, Log, TEXT("ExecutePython (%s): %s"), *Mode, *Code.Left(200).Replace(TEXT("\n"), TEXT(" | ")));

	FBridgeLogCapture* Logs = GetLogCapture();
	const uint64 LogStart = Logs ? Logs->GetNextSeq() : 0;
	{
		FClaudeOperationTransaction Transaction(true, UndoLabel.IsEmpty() ? FString(TEXT("Claude: Python script")) : UndoLabel);
		const int32 RecordsBefore = FClaudeUndoScope::GetActiveRecordCount();
		Result.bSuccess = Python->ExecPythonCommandEx(Command);
		if (Transaction.IsNested())
		{
			Result.Undo = FClaudeUndoScope::GetActiveRecordCount() > RecordsBefore ? TEXT("scope") : TEXT("none");
		}
		else
		{
			Result.Undo = Transaction.Finish() ? TEXT("own") : TEXT("none");
		}
	}

	Result.Result = Command.CommandResult;
	for (const FPythonLogOutputEntry& Entry : Command.LogOutput)
	{
		const FString Text = Entry.Output.TrimEnd();
		Result.Output.Add(Entry.Type == EPythonLogOutputType::Info ? Text : FString::Printf(TEXT("[%s] %s"), LexToString(Entry.Type), *Text));
	}

	if (Logs)
	{
		static const FName LogPython(TEXT("LogPython"));
		FLogQuery Query;
		Query.SinceSeq = LogStart;
		Query.MaxVerbosity = ELogVerbosity::Warning;
		Query.Limit = 100;
		for (const FCapturedLogLine& Line : Logs->Query(Query).Lines)
		{
			if (Line.Category != LogPython)
			{
				Result.EngineWarnings.Add(ToStruct(Line));
			}
		}
	}
	// A Python exception is reported through bSuccess/Result rather than as a tool error,
	// so the traceback and partial output reach the caller intact.
	return Result;
}
