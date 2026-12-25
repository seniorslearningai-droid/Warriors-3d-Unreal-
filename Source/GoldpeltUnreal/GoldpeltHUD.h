#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GoldpeltHUD.generated.h"

// Hearts, coins, fireflies, feathers and the messages on screen
UCLASS()
class AGoldpeltHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void Middle(const FString& Words, float Y, float Size, const FLinearColor& Colour);
};
