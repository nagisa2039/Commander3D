#include "Core/UndoScope.h"

#include "ClaudeBridgeModule.h"
#include "Editor.h"
#include "Editor/TransBuffer.h"
#include "Editor/Transactor.h"

namespace
{
	const TCHAR* TransactionContext = TEXT("ClaudeBridge");
}

FClaudeUndoScope& FClaudeUndoScope::Get()
{
	static FClaudeUndoScope Instance;
	return Instance;
}

int32 FClaudeUndoScope::GetActiveRecordCount()
{
	if (!GEditor || !GEditor->Trans || !GEditor->IsTransactionActive())
	{
		return 0;
	}
	const int32 QueueLength = GEditor->Trans->GetQueueLength();
	const FTransaction* Active = QueueLength > 0 ? GEditor->Trans->GetTransaction(QueueLength - 1) : nullptr;
	return Active ? Active->GetRecordCount() : 0;
}

double FClaudeUndoScope::GetSecondsOpen() const
{
	return IsOpen() ? FPlatformTime::Seconds() - StartTime : 0.0;
}

FString FClaudeUndoScope::Begin(const FString& InLabel, int32 InTimeoutSeconds)
{
	if (IsOpen())
	{
		return FString::Printf(TEXT("An undo scope is already open (\"%s\", %.0fs). Call EndUndoScope first."), *Label, GetSecondsOpen());
	}
	if (!GEditor || !GEditor->Trans)
	{
		return TEXT("The editor transaction system is not available.");
	}
	if (GEditor->PlayWorld)
	{
		return TEXT("Undo scopes cannot be used while Play-In-Editor is running.");
	}
	if (!GEditor->CanTransact())
	{
		return TEXT("The editor cannot start a transaction right now.");
	}
	if (GEditor->IsTransactionActive())
	{
		return TEXT("Another transaction is in progress in the editor (e.g. the user is dragging something). Try again shortly.");
	}

	Label = InLabel.IsEmpty() ? FString(TEXT("Claude")) : InLabel;
	TimeoutSeconds = FMath::Max(10, InTimeoutSeconds);
	StartTime = FPlatformTime::Seconds();
	TransactionIndex = GEditor->BeginTransaction(TransactionContext, FText::FromString(Label), nullptr);
	if (TransactionIndex == INDEX_NONE)
	{
		return TEXT("BeginTransaction failed.");
	}

	if (!TickerHandle.IsValid())
	{
		TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this, &FClaudeUndoScope::Tick), 2.0f);
	}
	if (!PieHandle.IsValid())
	{
		// PIE and an open editor transaction do not mix: close the scope when PIE starts.
		PieHandle = FEditorDelegates::PreBeginPIE.AddLambda([this](bool) { End(TEXT("Play-In-Editor started")); });
	}
	UE_LOG(LogClaudeBridge, Log, TEXT("Undo scope opened: %s"), *Label);
	return FString();
}

FClaudeUndoScope::FEndResult FClaudeUndoScope::End(const TCHAR* Reason)
{
	FEndResult Result;
	Result.Label = Label;
	if (!IsOpen())
	{
		return Result;
	}
	Result.bWasOpen = true;
	Result.SecondsOpen = GetSecondsOpen();
	Result.RecordCount = GetActiveRecordCount();
	Result.bRecorded = Result.RecordCount > 0;

	if (GEditor)
	{
		if (Result.bRecorded)
		{
			GEditor->EndTransaction();
		}
		else
		{
			GEditor->CancelTransaction(TransactionIndex);
		}
	}
	TransactionIndex = INDEX_NONE;
	UE_LOG(LogClaudeBridge, Log, TEXT("Undo scope closed (%s): %s, %d record(s)"), Reason, *Result.Label, Result.RecordCount);
	return Result;
}

bool FClaudeUndoScope::Tick(float)
{
	if (IsOpen() && GetSecondsOpen() > TimeoutSeconds)
	{
		UE_LOG(LogClaudeBridge, Warning, TEXT("Undo scope \"%s\" was left open for %ds; closing it automatically."), *Label, TimeoutSeconds);
		End(TEXT("timeout"));
	}
	return true;
}

void FClaudeUndoScope::Shutdown()
{
	End(TEXT("shutdown"));
	if (TickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickerHandle);
		TickerHandle.Reset();
	}
	if (PieHandle.IsValid())
	{
		FEditorDelegates::PreBeginPIE.Remove(PieHandle);
		PieHandle.Reset();
	}
}

FClaudeOperationTransaction::FClaudeOperationTransaction(bool bEnable, const FString& InLabel)
{
	if (!bEnable || !GEditor || !GEditor->Trans)
	{
		return;
	}
	if (GEditor->IsTransactionActive())
	{
		bNested = true; // records go into the enclosing transaction (e.g. an undo scope)
		return;
	}
	if (GEditor->CanTransact() && !GEditor->PlayWorld)
	{
		Index = GEditor->BeginTransaction(TransactionContext, FText::FromString(InLabel), nullptr);
	}
}

FClaudeOperationTransaction::~FClaudeOperationTransaction()
{
	Finish();
}

bool FClaudeOperationTransaction::Finish()
{
	if (Index == INDEX_NONE || !GEditor)
	{
		return false;
	}
	const bool bRecorded = FClaudeUndoScope::GetActiveRecordCount() > 0;
	if (bRecorded)
	{
		GEditor->EndTransaction();
	}
	else
	{
		GEditor->CancelTransaction(Index);
	}
	Index = INDEX_NONE;
	return bRecorded;
}
