#pragma once

#include "CoreMinimal.h"
#include "Misc/OutputDevice.h"
#include "HAL/CriticalSection.h"

struct FCapturedLogLine
{
	/** Monotonic sequence number, starting at 1. Used as the read cursor. */
	uint64 Seq = 0;
	FDateTime TimeUtc;
	FName Category;
	ELogVerbosity::Type Verbosity = ELogVerbosity::Log;
	FString Message;
};

struct FLogQuery
{
	/** Return lines with Seq >= SinceSeq. 0 means "tail": the newest Limit matching lines. */
	uint64 SinceSeq = 0;
	/** Empty = all categories. */
	TSet<FName> Categories;
	/** Include lines whose verbosity is this or more severe (Fatal < Error < Warning < Display < Log < Verbose). */
	ELogVerbosity::Type MaxVerbosity = ELogVerbosity::All;
	/** Case-insensitive substring filter on the message. */
	FString Grep;
	int32 Limit = 200;
};

struct FLogQueryResult
{
	TArray<FCapturedLogLine> Lines;
	/** Pass back as SinceSeq to continue reading after the returned lines. */
	uint64 NextCursor = 1;
	/** Oldest sequence number still held in the ring buffer. */
	uint64 OldestAvailable = 1;
	/** True if lines between SinceSeq and OldestAvailable were already overwritten. */
	bool bMissedLines = false;
	/** True if more matching lines exist after NextCursor (forward mode) or before the first line (tail mode). */
	bool bHasMore = false;
};

/** Thread-safe ring buffer of recent log lines, registered with GLog. */
class FBridgeLogCapture : public FOutputDevice
{
public:
	explicit FBridgeLogCapture(int32 InCapacity = 20000);

	virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override;
	virtual bool CanBeUsedOnAnyThread() const override { return true; }
	virtual bool CanBeUsedOnMultipleThreads() const override { return true; }
	virtual bool IsMemoryOnly() const override { return true; }

	/** Sequence number the next captured line will get. Snapshot before an operation to collect its log output. */
	uint64 GetNextSeq() const;

	FLogQueryResult Query(const FLogQuery& InQuery) const;

private:
	bool Matches(const FCapturedLogLine& Line, const FLogQuery& InQuery) const;

	mutable FCriticalSection Lock;
	TArray<FCapturedLogLine> Ring;
	const int32 Capacity;
	uint64 NextSeq = 1;
};
