#include "FightPiHaoHUD.h"
#include "FPSCharacter.h"
#include "PiHaoEnemy.h"
#include "FightPiHaoGameMode.h"
#include "Engine/Canvas.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Engine/World.h"

AFightPiHaoHUD::AFightPiHaoHUD()
{
}

void AFightPiHaoHUD::BeginPlay()
{
	Super::BeginPlay();
}

void AFightPiHaoHUD::DrawHUD()
{
	Super::DrawHUD();

	AFPSCharacter* Player = Cast<AFPSCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));

	if (Player && Player->bIsDead)
	{
		DrawDeathScreen();
		return; // Don't draw normal HUD when dead
	}

	DrawCrosshair();
	DrawHealthBar();
	DrawScore();
	DrawWaveInfo();
	DrawEnemyHealthBars();
	DrawGameTitle();
}

void AFightPiHaoHUD::DrawDeathScreen()
{
	if (!Canvas) return;

	float ScreenW = Canvas->ClipX;
	float ScreenH = Canvas->ClipY;

	// Dark overlay covering entire screen
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f), 0.f, 0.f, ScreenW, ScreenH);

	// Main death message
	FString DeathMsg = TEXT("你被屁豪抓住囉<3");
	float MsgScale = 3.5f;

	// Approximate text centering (each char ~15px at scale 1)
	float MsgWidth = DeathMsg.Len() * 15.f * MsgScale * 0.65f;
	float MsgX = (ScreenW - MsgWidth) * 0.5f;
	float MsgY = ScreenH * 0.35f;

	// Pulsing pink/red color for the message
	float Time = GetWorld()->GetRealTimeSeconds();
	float Pulse = (FMath::Sin(Time * 3.f) + 1.f) * 0.5f;
	FLinearColor MsgColor = FLinearColor::LerpUsingHSV(
		FLinearColor(1.f, 0.3f, 0.5f),  // Pink
		FLinearColor(1.f, 0.1f, 0.2f),  // Red
		Pulse
	);

	DrawText(DeathMsg, MsgColor, MsgX, MsgY, nullptr, MsgScale);

	// Score display
	AFPSCharacter* Player = Cast<AFPSCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Player)
	{
		FString ScoreMsg = FString::Printf(TEXT("最終分數: %d    擊殺屁豪: %d"), Player->Score, Player->KillCount);
		float ScoreWidth = ScoreMsg.Len() * 15.f * 1.5f * 0.45f;
		float ScoreX = (ScreenW - ScoreWidth) * 0.5f;
		DrawText(ScoreMsg, FLinearColor::Yellow, ScoreX, MsgY + 80.f, nullptr, 1.5f);
	}

	// Restart prompt - blinking
	if (FMath::Fmod(Time, 1.2f) < 0.8f)
	{
		FString RestartMsg = TEXT("按下任意按鍵重新開始");
		float RestartWidth = RestartMsg.Len() * 15.f * 1.5f * 0.55f;
		float RestartX = (ScreenW - RestartWidth) * 0.5f;
		DrawText(RestartMsg, FLinearColor::White, RestartX, MsgY + 150.f, nullptr, 1.5f);
	}

	// Heart decoration
	DrawText(TEXT("♥ ♥ ♥"), FLinearColor(1.f, 0.3f, 0.5f),
		ScreenW * 0.5f - 30.f, MsgY + 210.f, nullptr, 2.0f);

	// Ensure the dead state is always interactable.
	if (APlayerController* PC = GetOwningPlayerController())
	{
		PC->bShowMouseCursor = true;
		FInputModeGameAndUI InputMode;
		PC->SetInputMode(InputMode);

		if (!bRestartPending && (PC->WasInputKeyJustPressed(EKeys::SpaceBar)
			|| PC->WasInputKeyJustPressed(EKeys::Enter)
			|| PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)
			|| PC->WasInputKeyJustPressed(EKeys::RightMouseButton)
			|| PC->IsInputKeyDown(EKeys::AnyKey)))
		{
			bRestartPending = true;
			UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
			// Defer OpenLevel to next tick — calling it inside DrawHUD destroys the HUD mid-render and crashes.
			FTimerHandle RestartHandle;
			GetWorldTimerManager().SetTimer(RestartHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				UGameplayStatics::OpenLevel(GetWorld(), FName(TEXT("MainMap")));
			}), 0.01f, false);
			return;
		}
	}

	// Keep compatibility with any existing logic that checks this flag.
	bWaitingForRestart = true;
}

void AFightPiHaoHUD::OnAnyKeyPressed(FKey Key)
{
	// Restore time and restart
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
	UGameplayStatics::OpenLevel(this, FName(*GetWorld()->GetName()), false);
}

void AFightPiHaoHUD::DrawCrosshair()
{
	float CenterX = Canvas->ClipX * 0.5f;
	float CenterY = Canvas->ClipY * 0.5f;
	float CrosshairSize = 10.f;
	float Thickness = 2.f;

	DrawLine(CenterX - CrosshairSize, CenterY, CenterX + CrosshairSize, CenterY, FLinearColor::Green, Thickness);
	DrawLine(CenterX, CenterY - CrosshairSize, CenterX, CenterY + CrosshairSize, FLinearColor::Green, Thickness);
	DrawRect(FLinearColor::Green, CenterX - 1.f, CenterY - 1.f, 2.f, 2.f);
}

void AFightPiHaoHUD::DrawHealthBar()
{
	AFPSCharacter* Player = Cast<AFPSCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player) return;

	float BarWidth = 300.f;
	float BarHeight = 25.f;
	float PosX = 20.f;
	float PosY = Canvas->ClipY - 60.f;

	DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.8f), PosX - 2.f, PosY - 2.f, BarWidth + 4.f, BarHeight + 4.f);
	DrawRect(FLinearColor(0.3f, 0.0f, 0.0f, 0.8f), PosX, PosY, BarWidth, BarHeight);

	float HealthPercent = Player->GetHealthPercent();
	FLinearColor HealthColor = FLinearColor::LerpUsingHSV(FLinearColor::Red, FLinearColor::Green, HealthPercent);
	DrawRect(HealthColor, PosX, PosY, BarWidth * HealthPercent, BarHeight);

	FString HealthText = FString::Printf(TEXT("HP: %.0f / %.0f"), Player->CurrentHealth, Player->MaxHealth);
	DrawText(HealthText, FLinearColor::White, PosX + 10.f, PosY + 3.f, nullptr, 1.2f);
}

void AFightPiHaoHUD::DrawScore()
{
	AFPSCharacter* Player = Cast<AFPSCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player) return;

	float PosX = Canvas->ClipX - 250.f;
	float PosY = 20.f;

	FString ScoreText = FString::Printf(TEXT("分數: %d"), Player->Score);
	FString KillText = FString::Printf(TEXT("擊殺屁豪: %d"), Player->KillCount);

	DrawText(ScoreText, FLinearColor::Yellow, PosX, PosY, nullptr, 1.5f);
	DrawText(KillText, FLinearColor::White, PosX, PosY + 30.f, nullptr, 1.2f);
}

void AFightPiHaoHUD::DrawWaveInfo()
{
	AFightPiHaoGameMode* GM = Cast<AFightPiHaoGameMode>(UGameplayStatics::GetGameMode(this));
	if (!GM) return;

	float CenterX = Canvas->ClipX * 0.5f;
	float PosY = 20.f;

	FString WaveText = FString::Printf(TEXT("第 %d 波"), GM->WaveNumber);
	FString AliveText = FString::Printf(TEXT("剩餘屁豪: %d"), GM->EnemiesAlive);

	DrawText(WaveText, FLinearColor(1.f, 0.5f, 0.f), CenterX - 50.f, PosY, nullptr, 1.8f);
	DrawText(AliveText, FLinearColor::White, CenterX - 50.f, PosY + 35.f, nullptr, 1.2f);
}

void AFightPiHaoHUD::DrawEnemyHealthBars()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC || !PC->GetPawn()) return;

	TArray<AActor*> Enemies;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), APiHaoEnemy::StaticClass(), Enemies);

	for (AActor* Actor : Enemies)
	{
		APiHaoEnemy* Enemy = Cast<APiHaoEnemy>(Actor);
		if (!Enemy || Enemy->IsDead()) continue;

		float Distance = FVector::Dist(PC->GetPawn()->GetActorLocation(), Enemy->GetActorLocation());
		if (Distance > 1500.f) continue;

		FVector EnemyLocation = Enemy->GetActorLocation() + FVector(0.f, 0.f, 120.f);
		FVector2D ScreenPos;
		if (PC->ProjectWorldLocationToScreen(EnemyLocation, ScreenPos))
		{
			float BarWidth = 60.f;
			float BarHeight = 8.f;
			float HealthPercent = Enemy->GetHealthPercent();

			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), ScreenPos.X - BarWidth * 0.5f - 1.f, ScreenPos.Y - 1.f, BarWidth + 2.f, BarHeight + 2.f);

			FLinearColor EnemyHealthColor = FLinearColor::LerpUsingHSV(FLinearColor::Red, FLinearColor::Green, HealthPercent);
			DrawRect(EnemyHealthColor, ScreenPos.X - BarWidth * 0.5f, ScreenPos.Y, BarWidth * HealthPercent, BarHeight);

			DrawText(Enemy->EnemyName, FLinearColor::Red, ScreenPos.X - 15.f, ScreenPos.Y - 20.f, nullptr, 1.0f);
		}
	}
}

void AFightPiHaoHUD::DrawGameTitle()
{
	DrawText(TEXT("大戰屁豪"), FLinearColor(1.f, 0.8f, 0.0f), 20.f, 15.f, nullptr, 2.0f);
}
