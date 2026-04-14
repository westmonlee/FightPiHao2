#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "FightPiHaoHUD.generated.h"

UCLASS()
class FIGHTPIHAO2_API AFightPiHaoHUD : public AHUD
{
	GENERATED_BODY()

public:
	AFightPiHaoHUD();

	virtual void DrawHUD() override;
	virtual void BeginPlay() override;

protected:
	void DrawCrosshair();
	void DrawHealthBar();
	void DrawScore();
	void DrawWaveInfo();
	void DrawEnemyHealthBars();
	void DrawGameTitle();
	void DrawDeathScreen();

	UPROPERTY(EditDefaultsOnly, Category = "HUD")
	UFont* HUDFont;

private:
	// Death screen - listen for any key to restart
	bool bWaitingForRestart = false;
	bool bRestartPending = false;

	UFUNCTION()
	void OnAnyKeyPressed(FKey Key);
};
