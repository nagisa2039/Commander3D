#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "Presentation/CommanderBattleController.h"

#include "CommanderBattleInput.generated.h"

UENUM(BlueprintType)
enum class ECommanderInputState : uint8
{
	Idle,         // nothing selected
	UnitSelected, // a player unit is selected; its movable cells are shown
	UnitMoved,    // the selected unit has moved; it may attack, open a chest or wait
	BattleOver,   // the battle ended; nothing but "continue" (see CanContinue) is accepted
};

// The selection changed: refresh highlights / menus.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCommanderInputChangedSignature);

// Presentation: turns the player's cell clicks into battle commands, the way the original games do it:
// click a unit -> click a cell to move (its own cell = stay) -> click an enemy to attack or itself to wait.
// It only keeps which unit is selected (UI state, not a rule); every check and change goes through
// UCommanderBattleController and so through the Domain. Moves cannot be undone. Needs no World.
UCLASS(BlueprintType)
class COMMANDER3D_API UCommanderBattleInput : public UObject
{
	GENERATED_BODY()

public:
	// Drops any selection.
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	void SetController(UCommanderBattleController* InController);

	// A click on a cell. True if it did something (selected, moved, attacked, waited or dropped the selection).
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	bool ClickCell(int32 X, int32 Y);

	// Drops the selection (a move already made stays). False if nothing was selected.
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	bool Cancel();

	// The selected unit waits (ends its action). Needs a selection.
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	bool WaitSelected();

	// The selected unit opens the chest it stands on.
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	bool OpenChestSelected();

	// Drops the selection and ends the player's phase (the enemy phase is played).
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	bool EndPhase();

	UFUNCTION(BlueprintPure, Category = "Commander|Input")
	ECommanderInputState GetState() const { return State; }

	// BattleOver and the campaign goes on (retry the lost chapter or play the next one). The screen that owns the
	// World starts that battle; attach the controller again (SetController) once it runs.
	UFUNCTION(BlueprintPure, Category = "Commander|Input")
	bool CanContinue() const;

	// -1 when nothing is selected.
	UFUNCTION(BlueprintPure, Category = "Commander|Input")
	int32 GetSelectedUnit() const { return SelectedUnit; }

	// UnitSelected: the movable cells. UnitMoved: the cells of the enemies it can attack. Idle: none.
	UFUNCTION(BlueprintPure, Category = "Commander|Input")
	TArray<FIntPoint> GetHighlightCells() const { return Highlight; }

	UPROPERTY(BlueprintAssignable, Category = "Commander|Input")
	FCommanderInputChangedSignature OnSelectionChanged;

	// --- In-game cursor (gamepad / keyboard / mouse hover / console all move it; Confirm acts on it) ---

	// The cell the cursor points at.
	UFUNCTION(BlueprintPure, Category = "Commander|Input")
	FIntPoint GetCursor() const { return Cursor; }

	// Moves the cursor by a step, staying inside the map. False if it could not move.
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	bool MoveCursor(int32 DX, int32 DY);

	// Puts the cursor on a cell of the map. False (and no change) outside the map.
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	bool SetCursor(int32 X, int32 Y);

	// A click on the cursor cell (select / move / attack / wait), see ClickCell.
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	bool Confirm();

	// Moves the cursor to the next (Dir > 0) or previous (Dir < 0) player unit that can still act.
	// False if there is none.
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	bool CycleReadyUnit(int32 Dir);

	// Puts the cursor on the first player unit that can still act (if any).
	UFUNCTION(BlueprintCallable, Category = "Commander|Input")
	void ResetCursor();

	UPROPERTY(BlueprintAssignable, Category = "Commander|Input")
	FCommanderInputChangedSignature OnCursorChanged;

private:
	UFUNCTION()
	void HandleFinished(ECommanderBattleResult Result, ECommanderCampaignStep Step);

	void Select(int32 UnitId, ECommanderInputState NewState);
	void ClearSelection();
	void PutCursor(const FIntPoint& Cell);

	UPROPERTY()
	TObjectPtr<UCommanderBattleController> Controller;

	ECommanderInputState State = ECommanderInputState::Idle;
	int32 SelectedUnit = -1;
	TArray<FIntPoint> Highlight;
	FIntPoint Cursor = FIntPoint::ZeroValue;
};
