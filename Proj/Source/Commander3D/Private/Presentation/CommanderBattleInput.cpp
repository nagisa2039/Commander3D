#include "Presentation/CommanderBattleInput.h"

#include "Presentation/CommanderBattleController.h"

namespace
{
	const FCommanderBattleUnitView* FindUnitAt(const TArray<FCommanderBattleUnitView>& Units, int32 X, int32 Y)
	{
		return Units.FindByPredicate([X, Y](const FCommanderBattleUnitView& Unit) { return Unit.X == X && Unit.Y == Y; });
	}

	const FCommanderBattleUnitView* FindUnit(const TArray<FCommanderBattleUnitView>& Units, int32 Id)
	{
		return Units.FindByPredicate([Id](const FCommanderBattleUnitView& Unit) { return Unit.Id == Id; });
	}
}

void UCommanderBattleInput::SetController(UCommanderBattleController* InController)
{
	if (Controller != nullptr)
	{
		Controller->OnFinished.RemoveDynamic(this, &UCommanderBattleInput::HandleFinished);
	}
	Controller = InController;
	if (State == ECommanderInputState::BattleOver)
	{
		State = ECommanderInputState::Idle; // a new (or no) battle: start over
		OnSelectionChanged.Broadcast();
	}
	ClearSelection();
	if (Controller != nullptr)
	{
		Controller->OnFinished.AddUniqueDynamic(this, &UCommanderBattleInput::HandleFinished);
		if (!Controller->IsBattleRunning() && Controller->GetResult() != ECommanderBattleResult::Ongoing)
		{
			HandleFinished(Controller->GetResult(), Controller->GetCampaignStep());
		}
	}
	ResetCursor();
}

bool UCommanderBattleInput::CanContinue() const
{
	if (Controller == nullptr || State != ECommanderInputState::BattleOver)
	{
		return false;
	}
	const ECommanderCampaignStep Step = Controller->GetCampaignStep();
	return Step == ECommanderCampaignStep::Retry || Step == ECommanderCampaignStep::NextChapter;
}

void UCommanderBattleInput::HandleFinished(ECommanderBattleResult Result, ECommanderCampaignStep Step)
{
	if (State == ECommanderInputState::BattleOver)
	{
		return;
	}
	State = ECommanderInputState::BattleOver;
	SelectedUnit = -1;
	Highlight.Reset();
	OnSelectionChanged.Broadcast();
}

bool UCommanderBattleInput::ClickCell(int32 X, int32 Y)
{
	if (Controller == nullptr || !Controller->IsBattleRunning() || !Controller->IsPlayerPhase())
	{
		return false;
	}
	const TArray<FCommanderBattleUnitView> Units = Controller->GetUnits();
	const FCommanderBattleUnitView* Clicked = FindUnitAt(Units, X, Y);
	const FCommanderBattleUnitView* Selected = FindUnit(Units, SelectedUnit);
	if (State != ECommanderInputState::Idle && Selected == nullptr)
	{
		ClearSelection(); // the selected unit is gone (e.g. fell); start over
	}

	switch (State)
	{
	case ECommanderInputState::Idle:
		break; // handled below: pick a unit

	case ECommanderInputState::UnitSelected:
		if (Clicked != nullptr && Clicked->Id != SelectedUnit && Clicked->bPlayer && !Clicked->bHasActed)
		{
			break; // switch to another player unit (below)
		}
		if (Controller->MoveUnit(SelectedUnit, X, Y))
		{
			Select(SelectedUnit, ECommanderInputState::UnitMoved);
			return true;
		}
		ClearSelection();
		return true;

	case ECommanderInputState::UnitMoved:
		if (Clicked == nullptr)
		{
			return false;
		}
		if (Clicked->Id == SelectedUnit)
		{
			return WaitSelected();
		}
		if (!Clicked->bPlayer && Controller->GetAttackableTargets(SelectedUnit).Contains(Clicked->Id))
		{
			const bool bAttacked = Controller->AttackUnit(SelectedUnit, Clicked->Id);
			if (bAttacked)
			{
				ClearSelection();
			}
			return bAttacked;
		}
		return false;
	}

	// Pick a player unit that can still act.
	if (Clicked == nullptr || !Clicked->bPlayer || Clicked->bHasActed)
	{
		return false;
	}
	Select(Clicked->Id, Clicked->bHasMoved ? ECommanderInputState::UnitMoved : ECommanderInputState::UnitSelected);
	return true;
}

bool UCommanderBattleInput::Cancel()
{
	if (State == ECommanderInputState::Idle || State == ECommanderInputState::BattleOver)
	{
		return false;
	}
	ClearSelection();
	return true;
}

bool UCommanderBattleInput::WaitSelected()
{
	if (Controller == nullptr || State == ECommanderInputState::Idle || !Controller->WaitUnit(SelectedUnit))
	{
		return false;
	}
	ClearSelection();
	return true;
}

bool UCommanderBattleInput::OpenChestSelected()
{
	if (Controller == nullptr || State == ECommanderInputState::Idle || !Controller->OpenChest(SelectedUnit))
	{
		return false;
	}
	ClearSelection();
	return true;
}

bool UCommanderBattleInput::EndPhase()
{
	if (Controller == nullptr)
	{
		return false;
	}
	ClearSelection();
	if (!Controller->EndPlayerPhase())
	{
		return false;
	}
	ResetCursor(); // the new player phase starts on a ready unit
	return true;
}

bool UCommanderBattleInput::MoveCursor(int32 DX, int32 DY)
{
	return SetCursor(Cursor.X + DX, Cursor.Y + DY);
}

bool UCommanderBattleInput::SetCursor(int32 X, int32 Y)
{
	if (Controller == nullptr)
	{
		return false;
	}
	const FIntPoint Size = Controller->GetMapSize();
	if (X < 0 || Y < 0 || X >= Size.X || Y >= Size.Y)
	{
		return false;
	}
	if (Cursor != FIntPoint(X, Y))
	{
		PutCursor(FIntPoint(X, Y));
	}
	return true;
}

bool UCommanderBattleInput::Confirm()
{
	return ClickCell(Cursor.X, Cursor.Y);
}

bool UCommanderBattleInput::CycleReadyUnit(int32 Dir)
{
	if (Controller == nullptr || !Controller->IsBattleRunning())
	{
		return false;
	}
	TArray<FIntPoint> Ready;
	for (const FCommanderBattleUnitView& Unit : Controller->GetUnits())
	{
		if (Unit.bPlayer && !Unit.bHasActed)
		{
			Ready.Add(FIntPoint(Unit.X, Unit.Y));
		}
	}
	if (Ready.IsEmpty())
	{
		return false;
	}
	const int32 Current = Ready.IndexOfByKey(Cursor);
	int32 Next;
	if (Current == INDEX_NONE)
	{
		Next = Dir >= 0 ? 0 : Ready.Num() - 1;
	}
	else
	{
		Next = (Current + (Dir >= 0 ? 1 : -1) + Ready.Num()) % Ready.Num();
	}
	PutCursor(Ready[Next]);
	return true;
}

void UCommanderBattleInput::ResetCursor()
{
	if (Controller == nullptr)
	{
		return;
	}
	for (const FCommanderBattleUnitView& Unit : Controller->GetUnits())
	{
		if (Unit.bPlayer && !Unit.bHasActed)
		{
			PutCursor(FIntPoint(Unit.X, Unit.Y));
			return;
		}
	}
}

void UCommanderBattleInput::PutCursor(const FIntPoint& Cell)
{
	Cursor = Cell;
	OnCursorChanged.Broadcast();
}

void UCommanderBattleInput::Select(int32 UnitId, ECommanderInputState NewState)
{
	State = NewState;
	SelectedUnit = UnitId;
	Highlight.Reset();
	if (NewState == ECommanderInputState::UnitSelected)
	{
		Highlight = Controller->GetMovableCells(UnitId);
	}
	else if (NewState == ECommanderInputState::UnitMoved)
	{
		const TArray<int32> Targets = Controller->GetAttackableTargets(UnitId);
		for (const FCommanderBattleUnitView& Unit : Controller->GetUnits())
		{
			if (Targets.Contains(Unit.Id))
			{
				Highlight.Add(FIntPoint(Unit.X, Unit.Y));
			}
		}
	}
	OnSelectionChanged.Broadcast();
}

void UCommanderBattleInput::ClearSelection()
{
	if (State == ECommanderInputState::BattleOver)
	{
		return; // nothing is selected after the end; only SetController leaves this state
	}
	const bool bChanged = State != ECommanderInputState::Idle || !Highlight.IsEmpty();
	State = ECommanderInputState::Idle;
	SelectedUnit = -1;
	Highlight.Reset();
	if (bChanged)
	{
		OnSelectionChanged.Broadcast();
	}
}
