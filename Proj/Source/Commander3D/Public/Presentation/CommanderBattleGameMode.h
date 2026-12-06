#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "CommanderBattleGameMode.generated.h"

// Presentation (development start-up): makes a battle level playable on its own. When play starts it makes sure a
// campaign is running (starting DevCampaignName if none is), deploys roster units if nobody is deployed yet, starts
// the battle on the level's ACommanderBattleBoard and hands it to the player controllers. The title and
// preparation screens will take over the first two steps; then this only starts the board.
UCLASS()
class COMMANDER3D_API ACommanderBattleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACommanderBattleGameMode();

	virtual void StartPlay() override;

	// Campaign started when play begins without one (a file name under Data/Campaigns).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Commander|Development")
	FString DevCampaignName = TEXT("test_campaign");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Commander|Development")
	bool bDevClassic = false;
};
