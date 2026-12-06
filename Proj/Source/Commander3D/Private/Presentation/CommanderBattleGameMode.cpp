#include "Presentation/CommanderBattleGameMode.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Presentation/CommanderBattleBoard.h"
#include "Presentation/CommanderCampaignSubsystem.h"
#include "Presentation/CommanderPlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogCommanderGameMode, Log, All);

ACommanderBattleGameMode::ACommanderBattleGameMode()
{
	PlayerControllerClass = ACommanderPlayerController::StaticClass();
	DefaultPawnClass = nullptr; // the player controller looks through a fixed camera
}

void ACommanderBattleGameMode::StartPlay()
{
	Super::StartPlay();

	UGameInstance* GameInstance = GetGameInstance();
	UCommanderCampaignSubsystem* Campaign = GameInstance != nullptr ? GameInstance->GetSubsystem<UCommanderCampaignSubsystem>() : nullptr;
	if (Campaign == nullptr)
	{
		UE_LOG(LogCommanderGameMode, Error, TEXT("No campaign subsystem."));
		return;
	}
	if (!Campaign->HasCampaign() && !Campaign->StartCampaign(DevCampaignName, bDevClassic))
	{
		UE_LOG(LogCommanderGameMode, Error, TEXT("Could not start campaign '%s'."), *DevCampaignName);
		return;
	}
	StartCampaignBattle();
}

bool ACommanderBattleGameMode::StartCampaignBattle()
{
	UGameInstance* GameInstance = GetGameInstance();
	UCommanderCampaignSubsystem* Campaign = GameInstance != nullptr ? GameInstance->GetSubsystem<UCommanderCampaignSubsystem>() : nullptr;
	if (Campaign == nullptr || !Campaign->HasCampaign() || Campaign->IsCampaignFinished())
	{
		UE_LOG(LogCommanderGameMode, Warning, TEXT("No campaign chapter to play."));
		return false;
	}
	if (Campaign->GetDeployedCount() == 0)
	{
		for (const FCommanderUnitView& Unit : Campaign->GetRoster())
		{
			if (Campaign->GetDeployedCount() >= Campaign->GetMaxDeployed())
			{
				break;
			}
			Campaign->Deploy(Unit.Id);
		}
	}

	TActorIterator<ACommanderBattleBoard> BoardIt(GetWorld());
	if (!BoardIt)
	{
		UE_LOG(LogCommanderGameMode, Warning, TEXT("No ACommanderBattleBoard in the level."));
		return false;
	}
	ACommanderBattleBoard* Board = *BoardIt;
	if (!Board->StartBattle())
	{
		UE_LOG(LogCommanderGameMode, Error, TEXT("The battle could not start (campaign finished or nobody deployed)."));
		return false;
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (ACommanderPlayerController* Player = Cast<ACommanderPlayerController>(It->Get()))
		{
			Player->AttachToBoard(Board);
		}
	}
	return true;
}
