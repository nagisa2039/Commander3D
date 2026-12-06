#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "CommanderBattleInput.generated.h"

class UCommanderBattleController;

UENUM(BlueprintType)
enum class ECommanderInputState : uint8
{
	Idle,         // nothing selected
	UnitSelected, // a player unit is selected; its movable cells are shown
	UnitMoved,    // the selected unit has moved; it may attack, open a chest or wait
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

	// -1 when nothing is selected.
	UFUNCTION(BlueprintPure, Category = "Commander|Input")
	int32 GetSelectedUnit() const { return SelectedUnit; }

	// UnitSelected: the movable cells. UnitMoved: the cells of the enemies it can attack. Idle: none.
	UFUNCTION(BlueprintPure, Category = "Commander|Input")
	TArray<FIntPoint> GetHighlightCells() const { return Highlight; }

	UPROPERTY(BlueprintAssignable, Category = "Commander|Input")
	FCommanderInputChangedSignature OnSelectionChanged;

private:
	void Select(int32 UnitId, ECommanderInputState NewState);
	void ClearSelection();

	UPROPERTY()
	TObjectPtr<UCommanderBattleController> Controller;

	ECommanderInputState State = ECommanderInputState::Idle;
	int32 SelectedUnit = -1;
	TArray<FIntPoint> Highlight;
};
