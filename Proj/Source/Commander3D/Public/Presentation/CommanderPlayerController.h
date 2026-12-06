#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"

#include "Presentation/CommanderBattleController.h"

#include "CommanderPlayerController.generated.h"

class ACameraActor;
class ACommanderBattleBoard;
class UCommanderBattleInput;

// Presentation: the player's hands and eyes on the battle board. Every device moves the same in-game cursor
// (UCommanderBattleInput::GetCursor, drawn by the board) and "confirm" clicks the cursor cell; the input object
// forwards commands to the battle controller, so this class holds no rule. It also keeps a fixed top-down camera
// framing the board, a status line (cursor cell, unit there, input state) and the battle log as on-screen text
// until a real HUD exists.
//
//                 gamepad              keyboard            mouse
// move cursor     left stick / d-pad   arrow keys          hover (only while the mouse moves)
// confirm         A                    Enter / Space       left click
// cancel          B                    Backspace           right click   (not Esc: it ends PIE)
// wait / chest    X / Y                W / C
// next/prev unit  RB / LB              Tab / Shift+Tab
// end phase       Menu                 E
// After the battle, confirm retries the lost chapter or starts the next one (ACommanderBattleGameMode::StartCampaignBattle).
// Held directions repeat (CursorRepeatDelay, then CursorRepeatInterval).
//
// Console (Claude / tests drive the same cursor; each prints a "[Cursor] ..." status line to LogTemp):
// CommanderCursor DX DY, CommanderCursorTo X Y, CommanderConfirm, CommanderNextUnit, CommanderPrevUnit,
// CommanderStatus, plus CommanderClick X Y, CommanderCancel, CommanderWait, CommanderChest, CommanderEndPhase.
UCLASS()
class COMMANDER3D_API ACommanderPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACommanderPlayerController();

	// Starts listening to the board's battle (call after the board's battle has begun; calling again is harmless).
	UFUNCTION(BlueprintCallable, Category = "Commander|Battle")
	void AttachToBoard(ACommanderBattleBoard* InBoard);

	UFUNCTION(BlueprintPure, Category = "Commander|Battle")
	UCommanderBattleInput* GetBattleInput() const { return BattleInput; }

	// Camera looks down at this angle (degrees below the horizon).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Commander|Camera")
	float CameraPitch = 60.f;

	UFUNCTION(Exec)
	void CommanderClick(int32 X, int32 Y);

	UFUNCTION(Exec)
	void CommanderCancel();

	UFUNCTION(Exec)
	void CommanderWait();

	UFUNCTION(Exec)
	void CommanderChest();

	UFUNCTION(Exec)
	void CommanderEndPhase();

	UFUNCTION(Exec)
	void CommanderCursor(int32 DX, int32 DY);

	UFUNCTION(Exec)
	void CommanderCursorTo(int32 X, int32 Y);

	UFUNCTION(Exec)
	void CommanderConfirm();

	UFUNCTION(Exec)
	void CommanderNextUnit();

	UFUNCTION(Exec)
	void CommanderPrevUnit();

	UFUNCTION(Exec)
	void CommanderStatus();

	// Held direction: first repeat after this many seconds, then every CursorRepeatInterval.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Commander|Input")
	float CursorRepeatDelay = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Commander|Input")
	float CursorRepeatInterval = 0.08f;

	// Left stick deflection that counts as a direction.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Commander|Input")
	float StickThreshold = 0.5f;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	void OnSelectPressed();
	void OnConfirmPressed();
	void OnCancelPressed();
	void OnWaitPressed();
	void OnChestPressed();
	void OnEndPhasePressed();
	void OnNextUnitPressed();
	void OnPrevUnitPressed();
	void OnTabPressed();

	// Gamepad / keyboard was used: hide the OS mouse cursor until the mouse moves again.
	void UsePadOrKeys();
	FIntPoint ReadDirection() const;
	bool CellUnderMouse(FIntPoint& OutCell) const;
	FString DescribeStatus() const;
	void LogStatus() const;
	static FString DescribeNextStep(ECommanderCampaignStep Step);

	// Confirm after the battle ended: the game mode starts the retry / next chapter when the campaign goes on.
	void ContinueAfterBattle();

	UFUNCTION()
	void HandleCursorChanged();

	UFUNCTION()
	void HandleSelectionChanged();

	UFUNCTION()
	void HandleBattleChanged();

	UFUNCTION()
	void HandleLog(const FString& Text);

	UFUNCTION()
	void HandleFinished(ECommanderBattleResult Result, ECommanderCampaignStep Step);

	void FrameBoard();
	void ShowMessage(const FString& Text, const FColor& Color) const;

	UPROPERTY()
	TObjectPtr<ACommanderBattleBoard> Board;

	UPROPERTY()
	TObjectPtr<UCommanderBattleInput> BattleInput;

	UPROPERTY()
	TObjectPtr<ACameraActor> BoardCamera;

	FIntPoint FramedMapSize = FIntPoint::ZeroValue;

	FIntPoint HeldDirection = FIntPoint::ZeroValue;
	float RepeatTimer = 0.f;
	FVector2D LastMousePosition = FVector2D(-1.f, -1.f);
};
