#include "Presentation/CommanderPlayerController.h"

#include "Camera/CameraActor.h"
#include "Components/InputComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"
#include "Presentation/CommanderBattleBoard.h"
#include "Presentation/CommanderBattleGameMode.h"
#include "Presentation/CommanderBattleInput.h"

namespace
{
	// On-screen message key of the status line (replaced in place instead of scrolling).
	constexpr uint64 StatusMessageKey = 0xC0111A4D;
}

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
	// Mouse.
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ACommanderPlayerController::OnSelectPressed);
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ACommanderPlayerController::CommanderCancel);
	// Gamepad and keyboard (cursor movement is polled in PlayerTick so that held directions repeat).
	// Escape is left alone: in PIE it ends the play session.
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Pressed, this, &ACommanderPlayerController::OnConfirmPressed);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ACommanderPlayerController::OnConfirmPressed);
	InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &ACommanderPlayerController::OnConfirmPressed);
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Right, IE_Pressed, this, &ACommanderPlayerController::OnCancelPressed);
	InputComponent->BindKey(EKeys::BackSpace, IE_Pressed, this, &ACommanderPlayerController::OnCancelPressed);
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Left, IE_Pressed, this, &ACommanderPlayerController::OnWaitPressed);
	InputComponent->BindKey(EKeys::W, IE_Pressed, this, &ACommanderPlayerController::OnWaitPressed);
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Top, IE_Pressed, this, &ACommanderPlayerController::OnChestPressed);
	InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ACommanderPlayerController::OnChestPressed);
	InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &ACommanderPlayerController::OnEndPhasePressed);
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ACommanderPlayerController::OnEndPhasePressed);
	InputComponent->BindKey(EKeys::Gamepad_RightShoulder, IE_Pressed, this, &ACommanderPlayerController::OnNextUnitPressed);
	InputComponent->BindKey(EKeys::Gamepad_LeftShoulder, IE_Pressed, this, &ACommanderPlayerController::OnPrevUnitPressed);
	InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &ACommanderPlayerController::OnTabPressed);
}

void ACommanderPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (BattleInput == nullptr)
	{
		return;
	}

	// Held direction (stick / d-pad / arrows): step at once, then repeat after a delay.
	const FIntPoint Direction = ReadDirection();
	if (Direction != FIntPoint::ZeroValue)
	{
		bool bStep = false;
		if (Direction != HeldDirection)
		{
			bStep = true;
			RepeatTimer = CursorRepeatDelay;
		}
		else
		{
			RepeatTimer -= DeltaTime;
			if (RepeatTimer <= 0.f)
			{
				bStep = true;
				RepeatTimer = FMath::Max(RepeatTimer + CursorRepeatInterval, 0.f);
			}
		}
		if (bStep)
		{
			UsePadOrKeys();
			BattleInput->MoveCursor(Direction.X, Direction.Y);
		}
	}
	HeldDirection = Direction;

	// The mouse takes the cursor only while it moves, so a resting mouse never fights the pad.
	float MouseX = 0.f;
	float MouseY = 0.f;
	if (GetMousePosition(MouseX, MouseY))
	{
		const FVector2D Position(MouseX, MouseY);
		if (LastMousePosition.X >= 0.f && FVector2D::DistSquared(Position, LastMousePosition) > 4.f)
		{
			bShowMouseCursor = true;
			FIntPoint Cell;
			if (CellUnderMouse(Cell))
			{
				BattleInput->SetCursor(Cell.X, Cell.Y);
			}
		}
		LastMousePosition = Position;
	}
}

FIntPoint ACommanderPlayerController::ReadDirection() const
{
	const float StickX = GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	const float StickY = GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	// The camera looks along -Y with X to the right, so screen "up" is row - 1.
	const bool bLeft = IsInputKeyDown(EKeys::Left) || IsInputKeyDown(EKeys::Gamepad_DPad_Left) || StickX < -StickThreshold;
	const bool bRight = IsInputKeyDown(EKeys::Right) || IsInputKeyDown(EKeys::Gamepad_DPad_Right) || StickX > StickThreshold;
	const bool bUp = IsInputKeyDown(EKeys::Up) || IsInputKeyDown(EKeys::Gamepad_DPad_Up) || StickY > StickThreshold;
	const bool bDown = IsInputKeyDown(EKeys::Down) || IsInputKeyDown(EKeys::Gamepad_DPad_Down) || StickY < -StickThreshold;
	return FIntPoint((bRight ? 1 : 0) - (bLeft ? 1 : 0), (bDown ? 1 : 0) - (bUp ? 1 : 0));
}

bool ACommanderPlayerController::CellUnderMouse(FIntPoint& OutCell) const
{
	if (Board == nullptr)
	{
		return false;
	}
	FVector Origin;
	FVector Direction;
	if (!DeprojectMousePositionToWorld(Origin, Direction) || FMath::IsNearlyZero(Direction.Z))
	{
		return false;
	}
	// The tiles' top face lies on the board's horizontal plane.
	const float T = (Board->GetActorLocation().Z - Origin.Z) / Direction.Z;
	if (T <= 0.f)
	{
		return false;
	}
	OutCell = Board->WorldToCell(Origin + Direction * T);
	return OutCell.X >= 0;
}

void ACommanderPlayerController::UsePadOrKeys()
{
	bShowMouseCursor = false;
}

void ACommanderPlayerController::AttachToBoard(ACommanderBattleBoard* InBoard)
{
	if (InBoard == nullptr || InBoard->GetController() == nullptr)
	{
		return;
	}
	const bool bFirstAttach = Board != InBoard; // attached again when the board starts the next battle
	Board = InBoard;
	if (BattleInput == nullptr)
	{
		BattleInput = NewObject<UCommanderBattleInput>(this);
		BattleInput->OnSelectionChanged.AddDynamic(this, &ACommanderPlayerController::HandleSelectionChanged);
		BattleInput->OnCursorChanged.AddDynamic(this, &ACommanderPlayerController::HandleCursorChanged);
	}
	UCommanderBattleController* Battle = Board->GetController();
	BattleInput->SetController(Battle);
	Battle->OnChanged.AddUniqueDynamic(this, &ACommanderPlayerController::HandleBattleChanged);
	Battle->OnLog.AddUniqueDynamic(this, &ACommanderPlayerController::HandleLog);
	Battle->OnFinished.AddUniqueDynamic(this, &ACommanderPlayerController::HandleFinished);
	HandleSelectionChanged(); // also refreshes the cursor frame and the status line
	HandleBattleChanged();
	if (!bFirstAttach)
	{
		const UCommanderCampaignSubsystem* Campaign = GetGameInstance() != nullptr ? GetGameInstance()->GetSubsystem<UCommanderCampaignSubsystem>() : nullptr;
		ShowMessage(FString::Printf(TEXT("%s - Turn %d"), Campaign != nullptr ? *Campaign->GetChapterName() : TEXT("Battle"), Battle->GetTurn()), FColor::Cyan);
		return;
	}
	ShowMessage(TEXT("Move the cursor: stick / d-pad / arrows / mouse. Confirm: A / Enter / left click. Cancel: B / Backspace / right click. Wait: X / W. Chest: Y / C. Next unit: RB / Tab. End phase: Menu / E."), FColor::White);
}

void ACommanderPlayerController::OnSelectPressed()
{
	if (Board == nullptr || BattleInput == nullptr)
	{
		return;
	}
	bShowMouseCursor = true;
	FIntPoint Cell;
	if (!CellUnderMouse(Cell))
	{
		BattleInput->Cancel();
		return;
	}
	BattleInput->SetCursor(Cell.X, Cell.Y);
	CommanderConfirm();
}

void ACommanderPlayerController::OnConfirmPressed()
{
	UsePadOrKeys();
	CommanderConfirm();
}

void ACommanderPlayerController::OnCancelPressed()
{
	UsePadOrKeys();
	CommanderCancel();
}

void ACommanderPlayerController::OnWaitPressed()
{
	UsePadOrKeys();
	CommanderWait();
}

void ACommanderPlayerController::OnChestPressed()
{
	UsePadOrKeys();
	CommanderChest();
}

void ACommanderPlayerController::OnEndPhasePressed()
{
	UsePadOrKeys();
	CommanderEndPhase();
}

void ACommanderPlayerController::OnNextUnitPressed()
{
	UsePadOrKeys();
	CommanderNextUnit();
}

void ACommanderPlayerController::OnPrevUnitPressed()
{
	UsePadOrKeys();
	CommanderPrevUnit();
}

void ACommanderPlayerController::OnTabPressed()
{
	if (IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift))
	{
		OnPrevUnitPressed();
	}
	else
	{
		OnNextUnitPressed();
	}
}

void ACommanderPlayerController::CommanderClick(int32 X, int32 Y)
{
	if (BattleInput != nullptr)
	{
		BattleInput->SetCursor(X, Y);
		const bool bDone = BattleInput->ClickCell(X, Y);
		UE_LOG(LogTemp, Display, TEXT("[Cursor] click (%d,%d) -> %s | %s"), X, Y, bDone ? TEXT("ok") : TEXT("ignored"), *DescribeStatus());
	}
}

void ACommanderPlayerController::CommanderCancel()
{
	if (BattleInput != nullptr)
	{
		const bool bDone = BattleInput->Cancel();
		UE_LOG(LogTemp, Display, TEXT("[Cursor] cancel -> %s | %s"), bDone ? TEXT("ok") : TEXT("ignored"), *DescribeStatus());
	}
}

void ACommanderPlayerController::CommanderWait()
{
	if (BattleInput != nullptr)
	{
		const bool bDone = BattleInput->WaitSelected();
		UE_LOG(LogTemp, Display, TEXT("[Cursor] wait -> %s | %s"), bDone ? TEXT("ok") : TEXT("ignored"), *DescribeStatus());
	}
}

void ACommanderPlayerController::CommanderChest()
{
	if (BattleInput == nullptr)
	{
		return;
	}
	const bool bDone = BattleInput->OpenChestSelected();
	if (!bDone)
	{
		ShowMessage(TEXT("No chest to open."), FColor::Silver);
	}
	UE_LOG(LogTemp, Display, TEXT("[Cursor] chest -> %s | %s"), bDone ? TEXT("ok") : TEXT("ignored"), *DescribeStatus());
}

void ACommanderPlayerController::CommanderEndPhase()
{
	if (BattleInput == nullptr)
	{
		return;
	}
	const bool bDone = BattleInput->EndPhase();
	if (bDone && Board != nullptr && Board->GetController()->IsBattleRunning())
	{
		ShowMessage(FString::Printf(TEXT("Turn %d"), Board->GetController()->GetTurn()), FColor::Cyan);
	}
	UE_LOG(LogTemp, Display, TEXT("[Cursor] end phase -> %s | %s"), bDone ? TEXT("ok") : TEXT("ignored"), *DescribeStatus());
}

void ACommanderPlayerController::CommanderCursor(int32 DX, int32 DY)
{
	if (BattleInput != nullptr)
	{
		const bool bDone = BattleInput->MoveCursor(DX, DY);
		UE_LOG(LogTemp, Display, TEXT("[Cursor] move %d %d -> %s | %s"), DX, DY, bDone ? TEXT("ok") : TEXT("blocked"), *DescribeStatus());
	}
}

void ACommanderPlayerController::CommanderCursorTo(int32 X, int32 Y)
{
	if (BattleInput != nullptr)
	{
		const bool bDone = BattleInput->SetCursor(X, Y);
		UE_LOG(LogTemp, Display, TEXT("[Cursor] to (%d,%d) -> %s | %s"), X, Y, bDone ? TEXT("ok") : TEXT("outside"), *DescribeStatus());
	}
}

void ACommanderPlayerController::CommanderConfirm()
{
	if (BattleInput != nullptr && BattleInput->GetState() == ECommanderInputState::BattleOver)
	{
		ContinueAfterBattle();
		return;
	}
	if (BattleInput != nullptr)
	{
		const bool bDone = BattleInput->Confirm();
		UE_LOG(LogTemp, Display, TEXT("[Cursor] confirm -> %s | %s"), bDone ? TEXT("ok") : TEXT("ignored"), *DescribeStatus());
	}
}

void ACommanderPlayerController::CommanderNextUnit()
{
	if (BattleInput != nullptr)
	{
		const bool bDone = BattleInput->CycleReadyUnit(1);
		UE_LOG(LogTemp, Display, TEXT("[Cursor] next unit -> %s | %s"), bDone ? TEXT("ok") : TEXT("none"), *DescribeStatus());
	}
}

void ACommanderPlayerController::CommanderPrevUnit()
{
	if (BattleInput != nullptr)
	{
		const bool bDone = BattleInput->CycleReadyUnit(-1);
		UE_LOG(LogTemp, Display, TEXT("[Cursor] prev unit -> %s | %s"), bDone ? TEXT("ok") : TEXT("none"), *DescribeStatus());
	}
}

void ACommanderPlayerController::CommanderStatus()
{
	LogStatus();
}

FString ACommanderPlayerController::DescribeStatus() const
{
	if (Board == nullptr || BattleInput == nullptr || Board->GetController() == nullptr)
	{
		return TEXT("no battle");
	}
	const UCommanderBattleController* Battle = Board->GetController();
	const FIntPoint Cursor = BattleInput->GetCursor();

	FString UnitText = TEXT("empty");
	const TArray<FCommanderBattleUnitView> Units = Battle->GetUnits();
	if (const FCommanderBattleUnitView* Unit = Units.FindByPredicate([&Cursor](const FCommanderBattleUnitView& View) { return View.X == Cursor.X && View.Y == Cursor.Y; }))
	{
		UnitText = FString::Printf(TEXT("%s #%d HP %d/%d%s"), Unit->bPlayer ? TEXT("player") : (Unit->bBoss ? TEXT("boss") : TEXT("enemy")),
			Unit->Id, Unit->Hp, Unit->MaxHp, Unit->bHasActed ? TEXT(" acted") : (Unit->bHasMoved ? TEXT(" moved") : TEXT("")));
	}

	FString StateText = TEXT("idle");
	switch (BattleInput->GetState())
	{
	case ECommanderInputState::Idle: break;
	case ECommanderInputState::UnitSelected: StateText = FString::Printf(TEXT("selected #%d"), BattleInput->GetSelectedUnit()); break;
	case ECommanderInputState::UnitMoved: StateText = FString::Printf(TEXT("moved #%d"), BattleInput->GetSelectedUnit()); break;
	case ECommanderInputState::BattleOver:
		StateText = FString::Printf(TEXT("over %s, %s"), Battle->GetResult() == ECommanderBattleResult::Won ? TEXT("won") : TEXT("lost"),
			BattleInput->CanContinue() ? *DescribeNextStep(Battle->GetCampaignStep()) : TEXT("nothing to continue"));
		break;
	}

	// The highlighted cells (movable cells when selected, attackable enemies after moving), so that a console user
	// knows which cells a confirm will accept.
	if (BattleInput->GetState() == ECommanderInputState::UnitSelected || BattleInput->GetState() == ECommanderInputState::UnitMoved)
	{
		StateText += BattleInput->GetState() == ECommanderInputState::UnitSelected ? TEXT(" move-to") : TEXT(" targets");
		const TArray<FIntPoint> Marks = BattleInput->GetHighlightCells();
		if (Marks.IsEmpty())
		{
			StateText += TEXT(" none");
		}
		for (const FIntPoint& Mark : Marks)
		{
			StateText += FString::Printf(TEXT(" (%d,%d)"), Mark.X, Mark.Y);
		}
	}

	const TCHAR* Phase = !Battle->IsBattleRunning() ? TEXT("over") : (Battle->IsPlayerPhase() ? TEXT("player") : TEXT("enemy"));
	return FString::Printf(TEXT("cursor (%d,%d) %s | state %s | turn %d %s phase"), Cursor.X, Cursor.Y, *UnitText, *StateText, Battle->GetTurn(), Phase);
}

void ACommanderPlayerController::LogStatus() const
{
	UE_LOG(LogTemp, Display, TEXT("[Cursor] %s"), *DescribeStatus());
}

void ACommanderPlayerController::HandleCursorChanged()
{
	if (Board != nullptr && BattleInput != nullptr)
	{
		Board->SetCursorCell(BattleInput->GetCursor());
	}
	if (GEngine != nullptr)
	{
		GEngine->AddOnScreenDebugMessage(StatusMessageKey, 1.0e6f, FColor::White, DescribeStatus());
	}
}

void ACommanderPlayerController::HandleSelectionChanged()
{
	if (Board != nullptr && BattleInput != nullptr)
	{
		Board->HighlightCells(BattleInput->GetHighlightCells());
	}
	HandleCursorChanged();
}

void ACommanderPlayerController::HandleBattleChanged()
{
	FrameBoard();
	if (BattleInput != nullptr)
	{
		HandleCursorChanged(); // the unit under the cursor may have changed
	}
}

void ACommanderPlayerController::HandleLog(const FString& Text)
{
	ShowMessage(Text, FColor::Yellow);
}

void ACommanderPlayerController::HandleFinished(ECommanderBattleResult Result, ECommanderCampaignStep Step)
{
	const bool bWon = Result == ECommanderBattleResult::Won;
	ShowMessage(FString::Printf(TEXT("%s %s"), bWon ? TEXT("Victory!") : TEXT("Defeat..."), *DescribeNextStep(Step)), bWon ? FColor::Green : FColor::Red);
}

FString ACommanderPlayerController::DescribeNextStep(ECommanderCampaignStep Step)
{
	switch (Step)
	{
	case ECommanderCampaignStep::Retry: return TEXT("Confirm to retry the chapter.");
	case ECommanderCampaignStep::NextChapter: return TEXT("Confirm to go to the next chapter.");
	case ECommanderCampaignStep::CampaignCleared: return TEXT("The campaign is cleared.");
	case ECommanderCampaignStep::BattleOngoing: break;
	}
	return FString();
}

void ACommanderPlayerController::ContinueAfterBattle()
{
	if (BattleInput == nullptr || !BattleInput->CanContinue())
	{
		UE_LOG(LogTemp, Display, TEXT("[Cursor] continue -> ignored | %s"), *DescribeStatus());
		return;
	}
	ACommanderBattleGameMode* GameMode = GetWorld() != nullptr ? GetWorld()->GetAuthGameMode<ACommanderBattleGameMode>() : nullptr;
	const bool bStarted = GameMode != nullptr && GameMode->StartCampaignBattle();
	if (!bStarted)
	{
		ShowMessage(TEXT("The next battle could not start."), FColor::Red);
	}
	UE_LOG(LogTemp, Display, TEXT("[Cursor] continue -> %s | %s"), bStarted ? TEXT("ok") : TEXT("failed"), *DescribeStatus());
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
