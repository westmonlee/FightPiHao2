#pragma once

#include "CoreMinimal.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "FightPiHaoInputSetup.generated.h"

/**
 * Singleton-like helper to create Enhanced Input assets at runtime.
 * This avoids the need to create Blueprint assets in the editor.
 */
UCLASS()
class FIGHTPIHAO2_API UFightPiHaoInputSetup : public UObject
{
	GENERATED_BODY()

public:
	static UFightPiHaoInputSetup* Get();

	UPROPERTY()
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY()
	UInputAction* IA_Move;

	UPROPERTY()
	UInputAction* IA_Look;

	UPROPERTY()
	UInputAction* IA_Jump;

	UPROPERTY()
	UInputAction* IA_Fire;

private:
	void CreateInputAssets();

	static UFightPiHaoInputSetup* Instance;
};
