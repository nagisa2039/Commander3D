#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"

/**
 * A named editor transaction that stays open across several tool calls, so that everything Claude does
 * between BeginUndoScope and EndUndoScope (including official MCP tools, which open nested transactions
 * or call Modify()) becomes one entry the user can undo with Ctrl+Z.
 */
class FClaudeUndoScope
{
public:
	static FClaudeUndoScope& Get();

	/** @return empty string on success, otherwise the reason it could not be opened. */
	FString Begin(const FString& Label, int32 TimeoutSeconds);

	struct FEndResult
	{
		FString Label;
		bool bWasOpen = false;
		bool bRecorded = false;
		int32 RecordCount = 0;
		double SecondsOpen = 0;
	};
	/** Ends the scope. Scopes that recorded nothing are cancelled so they leave no empty undo entry. */
	FEndResult End(const TCHAR* Reason);

	bool IsOpen() const { return TransactionIndex != INDEX_NONE; }
	const FString& GetLabel() const { return Label; }
	double GetSecondsOpen() const;

	/** Number of records in the currently open top-level transaction, or 0. */
	static int32 GetActiveRecordCount();

	void Shutdown();

private:
	bool Tick(float DeltaTime);

	int32 TransactionIndex = INDEX_NONE;
	FString Label;
	double StartTime = 0;
	int32 TimeoutSeconds = 600;
	FTSTicker::FDelegateHandle TickerHandle;
	FDelegateHandle PieHandle;
};

/**
 * Opens a transaction for a single operation (e.g. one Python script) unless one is already active
 * (an undo scope or another tool's transaction), and cancels it if nothing was recorded.
 */
class FClaudeOperationTransaction
{
public:
	FClaudeOperationTransaction(bool bEnable, const FString& InLabel);
	~FClaudeOperationTransaction();

	/** @return true if a transaction of our own was kept. */
	bool Finish();
	/** True if the operation ran inside an already open transaction (e.g. an undo scope). */
	bool IsNested() const { return bNested; }

private:
	int32 Index = INDEX_NONE;
	bool bNested = false;
};
