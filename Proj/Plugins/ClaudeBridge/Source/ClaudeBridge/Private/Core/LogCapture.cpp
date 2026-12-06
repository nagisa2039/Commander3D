#include "Core/LogCapture.h"

#include "Algo/Reverse.h"
#include "Misc/ScopeLock.h"

FBridgeLogCapture::FBridgeLogCapture(int32 InCapacity)
	: Capacity(FMath::Max(InCapacity, 16))
{
	Ring.SetNum(Capacity);
}

void FBridgeLogCapture::Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category)
{
	const ELogVerbosity::Type Level = (ELogVerbosity::Type)(Verbosity & ELogVerbosity::VerbosityMask);
	if (Level == ELogVerbosity::SetColor || Level == ELogVerbosity::NoLogging || V == nullptr)
	{
		return;
	}

	FScopeLock ScopeLock(&Lock);
	FCapturedLogLine& Slot = Ring[(int32)(NextSeq % (uint64)Capacity)];
	Slot.Seq = NextSeq;
	Slot.TimeUtc = FDateTime::UtcNow();
	Slot.Category = Category;
	Slot.Verbosity = Level;
	Slot.Message = V;
	++NextSeq;
}

uint64 FBridgeLogCapture::GetNextSeq() const
{
	FScopeLock ScopeLock(&Lock);
	return NextSeq;
}

bool FBridgeLogCapture::Matches(const FCapturedLogLine& Line, const FLogQuery& InQuery) const
{
	if (Line.Verbosity > InQuery.MaxVerbosity)
	{
		return false;
	}
	if (InQuery.Categories.Num() > 0 && !InQuery.Categories.Contains(Line.Category))
	{
		return false;
	}
	if (!InQuery.Grep.IsEmpty() && !Line.Message.Contains(InQuery.Grep, ESearchCase::IgnoreCase))
	{
		return false;
	}
	return true;
}

FLogQueryResult FBridgeLogCapture::Query(const FLogQuery& InQuery) const
{
	FScopeLock ScopeLock(&Lock);

	FLogQueryResult Result;
	const uint64 Cap = (uint64)Capacity;
	const uint64 Oldest = NextSeq > Cap ? NextSeq - Cap : 1;
	const int32 Limit = FMath::Clamp(InQuery.Limit, 1, 5000);
	Result.OldestAvailable = Oldest;

	if (InQuery.SinceSeq == 0)
	{
		// Tail mode: walk backwards and keep the newest matching lines.
		for (uint64 Seq = NextSeq; Seq > Oldest; )
		{
			--Seq;
			const FCapturedLogLine& Line = Ring[(int32)(Seq % Cap)];
			if (Matches(Line, InQuery))
			{
				if (Result.Lines.Num() >= Limit)
				{
					Result.bHasMore = true;
					break;
				}
				Result.Lines.Add(Line);
			}
		}
		Algo::Reverse(Result.Lines);
		Result.NextCursor = NextSeq;
		return Result;
	}

	uint64 Seq = InQuery.SinceSeq;
	if (Seq < Oldest)
	{
		Result.bMissedLines = true;
		Seq = Oldest;
	}
	for (; Seq < NextSeq; ++Seq)
	{
		const FCapturedLogLine& Line = Ring[(int32)(Seq % Cap)];
		if (Matches(Line, InQuery))
		{
			if (Result.Lines.Num() >= Limit)
			{
				Result.bHasMore = true;
				break;
			}
			Result.Lines.Add(Line);
		}
	}
	Result.NextCursor = Seq;
	return Result;
}
