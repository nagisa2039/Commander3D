// Presentation test: the battle input turns cell clicks into battle commands (select -> move -> act) without a World.

#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"

#include "Presentation/CommanderBattleController.h"
#include "Presentation/CommanderBattleInput.h"
#include "Presentation/CommanderCampaignSubsystem.h"

namespace
{
	const FCommanderBattleUnitView* FindUnitView(const TArray<FCommanderBattleUnitView>& Units, int32 Id)
	{
		return Units.FindByPredicate([Id](const FCommanderBattleUnitView& Unit) { return Unit.Id == Id; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCommanderBattleInputTest,
	"Commander3D.Presentation.BattleInput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCommanderBattleInputTest::RunTest(const FString& Parameters)
{
	UGameInstance* GameInstance = NewObject<UGameInstance>(GetTransientPackage());
	UCommanderCampaignSubsystem* Campaign = NewObject<UCommanderCampaignSubsystem>(GameInstance);
	UCommanderBattleController* Controller = NewObject<UCommanderBattleController>(GameInstance);
	UCommanderBattleInput* Input = NewObject<UCommanderBattleInput>(GameInstance);

	// Without a controller (or a battle) every input is a harmless no-op.
	TestFalse(TEXT("No controller: click ignored"), Input->ClickCell(0, 0));
	TestFalse(TEXT("No controller: end phase ignored"), Input->EndPhase());
	Input->SetController(Controller);
	TestFalse(TEXT("No battle: click ignored"), Input->ClickCell(0, 0));

	if (!TestTrue(TEXT("Sample campaign starts"), Campaign->StartCampaign(TEXT("test_campaign"), true)))
	{
		return false;
	}
	Campaign->Deploy(1); // starts at (0, 0)
	Campaign->Deploy(2); // starts at (0, 2)
	if (!TestTrue(TEXT("Battle begins"), Controller->BeginBattle(Campaign)))
	{
		return false;
	}
	TestTrue(TEXT("Idle at the start"), Input->GetState() == ECommanderInputState::Idle);
	TestTrue(TEXT("Nothing highlighted"), Input->GetHighlightCells().IsEmpty());

	// The in-game cursor (gamepad / keyboard / console): a second input attached after the battle began.
	{
		UCommanderBattleInput* Pad = NewObject<UCommanderBattleInput>(GameInstance);
		Pad->SetController(Controller);
		TestTrue(TEXT("Cursor starts on the first ready player unit"), Pad->GetCursor() == FIntPoint(0, 0));
		TestFalse(TEXT("Cursor stops at the left edge"), Pad->MoveCursor(-1, 0));
		TestFalse(TEXT("Cursor stops at the top edge"), Pad->MoveCursor(0, -1));
		TestTrue(TEXT("Cursor moves right"), Pad->MoveCursor(1, 0));
		TestTrue(TEXT("Cursor at (1, 0)"), Pad->GetCursor() == FIntPoint(1, 0));
		const FIntPoint Size = Controller->GetMapSize();
		TestTrue(TEXT("Cursor jumps to the far corner"), Pad->SetCursor(Size.X - 1, Size.Y - 1));
		TestFalse(TEXT("Cursor stops at the right edge"), Pad->MoveCursor(1, 0));
		TestFalse(TEXT("Cursor stops at the bottom edge"), Pad->MoveCursor(0, 1));
		TestFalse(TEXT("Cursor cannot be set outside the map"), Pad->SetCursor(-1, 0));
		TestTrue(TEXT("Cursor unchanged by a bad set"), Pad->GetCursor() == FIntPoint(Size.X - 1, Size.Y - 1));

		TestTrue(TEXT("Next ready unit"), Pad->CycleReadyUnit(1));
		TestTrue(TEXT("Cursor on unit 1"), Pad->GetCursor() == FIntPoint(0, 0));
		TestTrue(TEXT("Next ready unit again"), Pad->CycleReadyUnit(1));
		TestTrue(TEXT("Cursor on unit 2"), Pad->GetCursor() == FIntPoint(0, 2));
		TestTrue(TEXT("Previous ready unit"), Pad->CycleReadyUnit(-1));
		TestTrue(TEXT("Back on unit 1"), Pad->GetCursor() == FIntPoint(0, 0));

		// Confirm = a click on the cursor cell.
		TestTrue(TEXT("Confirm selects unit 1"), Pad->Confirm());
		TestEqual(TEXT("Unit 1 selected through the cursor"), Pad->GetSelectedUnit(), 1);
		TestTrue(TEXT("Cancel the cursor selection"), Pad->Cancel());
	}

	// Clicks that select nothing.
	TestFalse(TEXT("Empty cell"), Input->ClickCell(3, 3));
	TestFalse(TEXT("Enemy unit cannot be selected"), Input->ClickCell(4, 0));
	TestFalse(TEXT("Outside the map"), Input->ClickCell(-1, 7));
	TestFalse(TEXT("Cancel while idle"), Input->Cancel());
	TestFalse(TEXT("Wait needs a selection"), Input->WaitSelected());
	TestFalse(TEXT("Chest needs a selection"), Input->OpenChestSelected());
	TestTrue(TEXT("Still idle"), Input->GetState() == ECommanderInputState::Idle);

	// Select unit 1: its movable cells are highlighted; a click outside them drops the selection.
	TestTrue(TEXT("Select unit 1"), Input->ClickCell(0, 0));
	TestTrue(TEXT("Unit selected"), Input->GetState() == ECommanderInputState::UnitSelected);
	TestEqual(TEXT("Selected id"), Input->GetSelectedUnit(), 1);
	TestTrue(TEXT("Highlight = movable cells"), Input->GetHighlightCells().Num() == Controller->GetMovableCells(1).Num()
		&& Input->GetHighlightCells().Contains(FIntPoint(0, 0)));
	TestTrue(TEXT("Click a wall: selection dropped"), Input->ClickCell(2, 1));
	TestTrue(TEXT("Back to idle"), Input->GetState() == ECommanderInputState::Idle && Input->GetSelectedUnit() == -1);
	TestTrue(TEXT("Highlight cleared"), Input->GetHighlightCells().IsEmpty());

	// Select unit 1 and switch to unit 2 by clicking it.
	Input->ClickCell(0, 0);
	TestTrue(TEXT("Switch to unit 2"), Input->ClickCell(0, 2));
	TestEqual(TEXT("Unit 2 selected"), Input->GetSelectedUnit(), 2);

	// Unit 2 moves onto the gold chest and opens it.
	TestTrue(TEXT("Move unit 2 to (2, 2)"), Input->ClickCell(2, 2));
	TestTrue(TEXT("Unit moved"), Input->GetState() == ECommanderInputState::UnitMoved);
	{
		const FCommanderBattleUnitView* Unit2 = FindUnitView(Controller->GetUnits(), 2);
		TestTrue(TEXT("Unit 2 stands on (2, 2)"), Unit2 != nullptr && Unit2->X == 2 && Unit2->Y == 2 && Unit2->bHasMoved);
	}
	TestEqual(TEXT("Highlight = attackable targets"), Input->GetHighlightCells().Num(), Controller->GetAttackableTargets(2).Num());
	TestFalse(TEXT("A stray click does nothing after moving"), Input->ClickCell(0, 3));
	TestTrue(TEXT("Still moved after a stray click"), Input->GetState() == ECommanderInputState::UnitMoved);
	TestTrue(TEXT("Open the chest"), Input->OpenChestSelected());
	TestEqual(TEXT("Gold from the chest"), Controller->GetGold(), 1300);
	TestTrue(TEXT("Idle after acting"), Input->GetState() == ECommanderInputState::Idle);
	TestFalse(TEXT("A unit that has acted cannot be selected"), Input->ClickCell(2, 2));
	TestTrue(TEXT("Cycling skips the unit that has acted"), Input->SetCursor(2, 2) && Input->CycleReadyUnit(1));
	TestTrue(TEXT("Cursor on the only ready unit"), Input->GetCursor() == FIntPoint(0, 0));
	TestTrue(TEXT("Cycling again stays on it"), Input->CycleReadyUnit(1));
	TestTrue(TEXT("Still on unit 1"), Input->GetCursor() == FIntPoint(0, 0));

	// Unit 1 stays where it is (click itself), cancels, is picked again (already moved), then waits by clicking itself.
	TestTrue(TEXT("Select unit 1"), Input->ClickCell(0, 0));
	TestTrue(TEXT("Stay in place"), Input->ClickCell(0, 0));
	TestTrue(TEXT("Moved (to its own cell)"), Input->GetState() == ECommanderInputState::UnitMoved);
	TestTrue(TEXT("Cancel"), Input->Cancel());
	TestTrue(TEXT("Idle after cancel"), Input->GetState() == ECommanderInputState::Idle);
	TestTrue(TEXT("Pick the moved unit again"), Input->ClickCell(0, 0));
	TestTrue(TEXT("It goes straight to the action step"), Input->GetState() == ECommanderInputState::UnitMoved);
	TestTrue(TEXT("Click itself again: wait"), Input->ClickCell(0, 0));
	{
		const FCommanderBattleUnitView* Unit1 = FindUnitView(Controller->GetUnits(), 1);
		TestTrue(TEXT("Unit 1 has acted"), Unit1 != nullptr && Unit1->bHasActed);
	}
	TestTrue(TEXT("Idle after waiting"), Input->GetState() == ECommanderInputState::Idle);

	// End the phase from a selection: the selection is dropped and the enemy phase is played.
	TestTrue(TEXT("End the player phase"), Input->EndPhase());
	TestTrue(TEXT("Idle after the phase"), Input->GetState() == ECommanderInputState::Idle && Input->GetHighlightCells().IsEmpty());
	if (Controller->IsBattleRunning())
	{
		const FCommanderBattleUnitView* AtCursor = Controller->GetUnits().FindByPredicate([Input](const FCommanderBattleUnitView& Unit)
			{ return Unit.X == Input->GetCursor().X && Unit.Y == Input->GetCursor().Y; });
		TestTrue(TEXT("New phase: cursor on a ready player unit"), AtCursor != nullptr && AtCursor->bPlayer && !AtCursor->bHasActed);
	}

	// Turn 2 (if the battle goes on): attack by clicking a highlighted enemy, when one is in reach without moving.
	if (Controller->IsBattleRunning())
	{
		for (const FCommanderBattleUnitView& Unit : Controller->GetUnits())
		{
			if (!Unit.bPlayer || Controller->GetAttackableTargets(Unit.Id).IsEmpty())
			{
				continue;
			}
			const int32 TargetId = Controller->GetAttackableTargets(Unit.Id)[0];
			const FCommanderBattleUnitView* Target = FindUnitView(Controller->GetUnits(), TargetId);
			if (Target == nullptr)
			{
				break;
			}
			const FIntPoint TargetCell(Target->X, Target->Y);
			TestTrue(TEXT("Select the attacker"), Input->ClickCell(Unit.X, Unit.Y));
			TestTrue(TEXT("Stay"), Input->ClickCell(Unit.X, Unit.Y));
			TestTrue(TEXT("The target is highlighted"), Input->GetHighlightCells().Contains(TargetCell));
			TestTrue(TEXT("Attack it"), Input->ClickCell(TargetCell.X, TargetCell.Y));
			TestTrue(TEXT("Idle after the attack"), Input->GetState() == ECommanderInputState::Idle);
			const FCommanderBattleUnitView* After = FindUnitView(Controller->GetUnits(), Unit.Id);
			TestTrue(TEXT("The attacker has acted (or fell)"), After == nullptr || After->bHasActed);
			break;
		}
	}

	// After the battle ends nothing is accepted.
	for (int32 Guard = 0; Guard < 30 && Controller->IsBattleRunning(); ++Guard)
	{
		Input->EndPhase();
	}
	TestFalse(TEXT("Battle over"), Controller->IsBattleRunning());
	TestTrue(TEXT("Battle-over state"), Input->GetState() == ECommanderInputState::BattleOver);
	TestTrue(TEXT("Nothing highlighted after the end"), Input->GetHighlightCells().IsEmpty());
	TestFalse(TEXT("No clicks after the end"), Input->ClickCell(0, 0));
	TestFalse(TEXT("No end phase after the end"), Input->EndPhase());
	TestFalse(TEXT("Cancel does not leave the battle-over state"), Input->Cancel());
	TestTrue(TEXT("Still battle-over"), Input->GetState() == ECommanderInputState::BattleOver);

	// What comes next follows the campaign: a lost chapter is retried, the cleared campaign has nothing left.
	if (Controller->GetResult() == ECommanderBattleResult::Won)
	{
		TestFalse(TEXT("Campaign cleared: nothing to continue to"), Input->CanContinue());
	}
	else
	{
		TestTrue(TEXT("Lost: the chapter can be retried"), Input->CanContinue());
		TestTrue(TEXT("The retry begins"), Controller->BeginBattle(Campaign));
		Input->SetController(Controller);
		TestTrue(TEXT("Idle again in the new battle"), Input->GetState() == ECommanderInputState::Idle);
		TestFalse(TEXT("A running battle has nothing to continue to"), Input->CanContinue());
		TestTrue(TEXT("Clicks work again"), Input->ClickCell(Input->GetCursor().X, Input->GetCursor().Y));
	}

	// A controller that never began a battle is not "over".
	UCommanderBattleController* Unused = NewObject<UCommanderBattleController>(GameInstance);
	UCommanderBattleInput* Late = NewObject<UCommanderBattleInput>(GameInstance);
	Late->SetController(Unused);
	TestTrue(TEXT("No battle yet: idle"), Late->GetState() == ECommanderInputState::Idle);
	TestFalse(TEXT("No battle yet: nothing to continue to"), Late->CanContinue());
	return true;
}
