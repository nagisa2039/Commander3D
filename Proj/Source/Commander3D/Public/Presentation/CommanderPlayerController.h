#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"

#include "Presentation/CommanderBattleController.h"

#include "CommanderPlayerController.generated.h"

class ACameraActor;
class ACommanderBattleBoard;
class UCommanderBattleInput;

// Presentation: the player's hands and eyes on the battle board. A mouse click is turned into a cell under the
// cursor and passed to UCommanderBattleInput (which forwards commands to the battle controller); it holds no rule.
// It also keeps a fixed top-down camera framing the board and shows the battle log as on-screen text until a real
// HUD exists.
//
// Keys: left click = select / move / attack / wait (click the unit itself), right click = cancel,
// W = wait, C = open chest, E = end the player's phase.
// Console (for testing without a mouse): CommanderClick X Y, CommanderCancel, CommanderWait, CommanderChest, CommanderEndPhase.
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

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void OnSelectPressed();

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
};
