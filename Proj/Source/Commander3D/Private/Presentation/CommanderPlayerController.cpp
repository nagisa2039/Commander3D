#include "Presentation/CommanderPlayerController.h"

#include "Camera/CameraActor.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Presentation/CommanderBattleBoard.h"
#include "Presentation/CommanderBattleInput.h"

ACommanderPlayerController::ACommanderPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = false;
}

void ACommanderPlayerController::BeginPlay()
{
	Super::BeginPlay();

	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);

	// The game mode attaches us once the battle has begun; if a board already runs one, attach now.
	for (TActorIterator<ACommanderBattleBoard> It(GetWorld()); It; ++It)
	{
		if (It->GetController() != nullptr && It->GetController()->IsBattleRunning())
		{
			AttachToBoard(*It);
		}
		break;
	}
}

void ACommanderPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ACommanderPlayerController::OnSelectPressed);
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ACommanderPlayerController::CommanderCancel);
	InputComponent->BindKey(EKeys::W, IE_Pressed, this, &ACommanderPlayerController::CommanderWait);
	InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ACommanderPlayerController::CommanderChest);
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ACommanderPlayerController::CommanderEndPhase);
}

void ACommanderPlayerController::AttachToBoard(ACommanderBattleBoard* InBoard)
{
	if (InBoard == nullptr || InBoard->GetController() == nullptr || Board == InBoard)
	{
		return;
	}
	Board = InBoard;
	if (BattleInput == nullptr)
	{
		BattleInput = NewObject<UCommanderBattleInput>(this);
		BattleInput->OnSelectionChanged.AddDynamic(this, &ACommanderPlayerController::HandleSelectionChanged);
	}
	UCommanderBattleController* Battle = Board->GetController();
	BattleInput->SetController(Battle);
	Battle->OnChanged.AddUniqueDynamic(this, &ACommanderPlayerController::HandleBattleChanged);
	Battle->OnLog.AddUniqueDynamic(this, &ACommanderPlayerController::HandleLog);
	Battle->OnFinished.AddUniqueDynamic(this, &ACommanderPlayerController::HandleFinished);
	HandleBattleChanged();
	ShowMessage(TEXT("Left click: select / move / attack (click the unit itself to wait). Right click: cancel. C: chest. E: end phase."), FColor::White);
}

void ACommanderPlayerController::OnSelectPressed()
{
	if (Board == nullptr || BattleInput == nullptr)
	{
		return;
	}
	FVector Origin;
	FVector Direction;
	if (!DeprojectMousePositionToWorld(Origin, Direction) || FMath::IsNearlyZero(Direction.Z))
	{
		return;
	}
	// The tiles' top face lies on the board's horizontal plane.
	const float T = (Board->GetActorLocation().Z - Origin.Z) / Direction.Z;
	if (T <= 0.f)
	{
		return;
	}
	const FIntPoint Cell = Board->WorldToCell(Origin + Direction * T);
	if (Cell.X < 0)
	{
		BattleInput->Cancel();
		return;
	}
	CommanderClick(Cell.X, Cell.Y);
}

void ACommanderPlayerController::CommanderClick(int32 X, int32 Y)
{
	if (BattleInput != nullptr)
	{
		BattleInput->ClickCell(X, Y);
	}
}

void ACommanderPlayerController::CommanderCancel()
{
	if (BattleInput != nullptr)
	{
		BattleInput->Cancel();
	}
}

void ACommanderPlayerController::CommanderWait()
{
	if (BattleInput != nullptr)
	{
		BattleInput->WaitSelected();
	}
}

void ACommanderPlayerController::CommanderChest()
{
	if (BattleInput != nullptr && !BattleInput->OpenChestSelected())
	{
		ShowMessage(TEXT("No chest to open."), FColor::Silver);
	}
}

void ACommanderPlayerController::CommanderEndPhase()
{
	if (BattleInput != nullptr && BattleInput->EndPhase() && Board != nullptr && Board->GetController()->IsBattleRunning())
	{
		ShowMessage(FString::Printf(TEXT("Turn %d"), Board->GetController()->GetTurn()), FColor::Cyan);
	}
}

void ACommanderPlayerController::HandleSelectionChanged()
{
	if (Board != nullptr && BattleInput != nullptr)
	{
		Board->HighlightCells(BattleInput->GetHighlightCells());
	}
}

void ACommanderPlayerController::HandleBattleChanged()
{
	FrameBoard();
}

void ACommanderPlayerController::HandleLog(const FString& Text)
{
	ShowMessage(Text, FColor::Yellow);
}

void ACommanderPlayerController::HandleFinished(ECommanderBattleResult Result, ECommanderCampaignStep Step)
{
	ShowMessage(Result == ECommanderBattleResult::Won ? TEXT("Victory!") : TEXT("Defeat..."), Result == ECommanderBattleResult::Won ? FColor::Green : FColor::Red);
}

void ACommanderPlayerController::FrameBoard()
{
	if (Board == nullptr)
	{
		return;
	}
	const FIntPoint Size = Board->GetController()->GetMapSize();
	if (Size == FramedMapSize || Size.X <= 0 || Size.Y <= 0)
	{
		return;
	}
	FramedMapSize = Size;

	// Look from the "bottom" of the map (rows grow toward the viewer) so that cell X runs left to right on screen.
	const FVector Centre = Board->GetActorTransform().TransformPosition(FVector(Size.X * Board->CellSize * 0.5f, Size.Y * Board->CellSize * 0.5f, 0.f));
	const FRotator Rotation(-CameraPitch, -90.f, 0.f);
	const float Distance = FMath::Max(Size.X, Size.Y) * Board->CellSize * 1.4f + 200.f;
	const FVector Location = Centre - Rotation.Vector() * Distance;
	if (BoardCamera == nullptr)
	{
		FActorSpawnParameters Params;
		Params.Owner = this;
		BoardCamera = GetWorld()->SpawnActor<ACameraActor>(Location, Rotation, Params);
	}
	else
	{
		BoardCamera->SetActorLocationAndRotation(Location, Rotation);
	}
	SetViewTarget(BoardCamera);
}

void ACommanderPlayerController::ShowMessage(const FString& Text, const FColor& Color) const
{
	UE_LOG(LogTemp, Display, TEXT("[Battle] %s"), *Text);
	if (GEngine != nullptr)
	{
		GEngine->AddOnScreenDebugMessage(-1, 8.f, Color, Text);
	}
}
