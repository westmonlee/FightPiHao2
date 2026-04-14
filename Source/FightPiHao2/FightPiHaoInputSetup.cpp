#include "FightPiHaoInputSetup.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "EnhancedInputComponent.h"

UFightPiHaoInputSetup* UFightPiHaoInputSetup::Instance = nullptr;

UFightPiHaoInputSetup* UFightPiHaoInputSetup::Get()
{
	if (!Instance)
	{
		Instance = NewObject<UFightPiHaoInputSetup>(GetTransientPackage(), NAME_None, RF_MarkAsRootSet);
		Instance->CreateInputAssets();
	}
	return Instance;
}

void UFightPiHaoInputSetup::CreateInputAssets()
{
	// Create Move Action (Vector2D - WASD)
	IA_Move = NewObject<UInputAction>(this, TEXT("IA_Move"));
	IA_Move->ValueType = EInputActionValueType::Axis2D;

	// Create Look Action (Vector2D - Mouse)
	IA_Look = NewObject<UInputAction>(this, TEXT("IA_Look"));
	IA_Look->ValueType = EInputActionValueType::Axis2D;

	// Create Jump Action (Bool)
	IA_Jump = NewObject<UInputAction>(this, TEXT("IA_Jump"));
	IA_Jump->ValueType = EInputActionValueType::Boolean;

	// Create Fire Action (Bool)
	IA_Fire = NewObject<UInputAction>(this, TEXT("IA_Fire"));
	IA_Fire->ValueType = EInputActionValueType::Boolean;

	// Create Mapping Context
	DefaultMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));

	// --- W key (Forward: +Y) ---
	{
		FEnhancedActionKeyMapping& Mapping = DefaultMappingContext->MapKey(IA_Move, EKeys::W);
		UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(DefaultMappingContext);
		Swizzle->Order = EInputAxisSwizzle::YXZ;
		Mapping.Modifiers.Add(Swizzle);
	}

	// --- S key (Backward: -Y) ---
	{
		FEnhancedActionKeyMapping& Mapping = DefaultMappingContext->MapKey(IA_Move, EKeys::S);
		UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(DefaultMappingContext);
		Swizzle->Order = EInputAxisSwizzle::YXZ;
		Mapping.Modifiers.Add(Swizzle);
		UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(DefaultMappingContext);
		Mapping.Modifiers.Add(Negate);
	}

	// --- D key (Right: +X) ---
	{
		DefaultMappingContext->MapKey(IA_Move, EKeys::D);
	}

	// --- A key (Left: -X) ---
	{
		FEnhancedActionKeyMapping& Mapping = DefaultMappingContext->MapKey(IA_Move, EKeys::A);
		UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(DefaultMappingContext);
		Mapping.Modifiers.Add(Negate);
	}

	// --- Mouse XY for Look ---
	{
		FEnhancedActionKeyMapping& Mapping = DefaultMappingContext->MapKey(IA_Look, EKeys::Mouse2D);
		UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(DefaultMappingContext);
		Negate->bX = false;
		Negate->bY = true;  // Invert Y for standard FPS controls
		Negate->bZ = false;
		Mapping.Modifiers.Add(Negate);
	}

	// --- Space for Jump ---
	{
		DefaultMappingContext->MapKey(IA_Jump, EKeys::SpaceBar);
	}

	// --- Left Mouse Button for Fire ---
	{
		DefaultMappingContext->MapKey(IA_Fire, EKeys::LeftMouseButton);
	}
}
