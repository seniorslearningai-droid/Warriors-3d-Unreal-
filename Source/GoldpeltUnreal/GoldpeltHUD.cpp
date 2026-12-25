#include "GoldpeltHUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GoldpeltPawn.h"

void AGoldpeltHUD::Middle(const FString& Words, float Y, float Size, const FLinearColor& Colour)
{
	float W = 0.0f;
	float H = 0.0f;
	GetTextSize(Words, W, H, GEngine->GetLargeFont(), Size);
	DrawText(Words, FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), (Canvas->ClipX - W) * 0.5f + 2.0f, Y + 2.0f, GEngine->GetLargeFont(), Size);
	DrawText(Words, Colour, (Canvas->ClipX - W) * 0.5f, Y, GEngine->GetLargeFont(), Size);
}

void AGoldpeltHUD::DrawHUD()
{
	Super::DrawHUD();
	const AGoldpeltPawn* Cat = Cast<AGoldpeltPawn>(GetOwningPawn());
	if (!Cat || !Canvas)
	{
		return;
	}
	const Goldpelt::Rules& G = Cat->Game;
	const FLinearColor Cream(1.0f, 0.93f, 0.75f);
	const FLinearColor Orange(1.0f, 0.5f, 0.1f);

	for (int32 i = 0; i < G.MaxHearts; ++i)
	{
		DrawRect(i < G.Hearts ? FLinearColor(0.9f, 0.1f, 0.12f) : FLinearColor(0.1f, 0.05f, 0.1f, 0.6f), 30.0f + i * 40.0f, 30.0f, 30.0f, 30.0f);
	}
	const FString Score = FString::Printf(TEXT("Paw coins %d    Fireflies %d    Feathers %d / 3"), G.CoinCount, G.FlyCount, Cat->FeathersFound);
	DrawText(Score, Cream, 30.0f, 72.0f, GEngine->GetLargeFont(), 1.2f);

	const float Lower = Canvas->ClipY - 80.0f;
	if (G.Won)
	{
		Middle(TEXT("The Lantern Tree is shining!"), Canvas->ClipY * 0.3f, 3.0f, Orange);
		Middle(TEXT("Press Enter to play again"), Canvas->ClipY * 0.3f + 70.0f, 1.5f, Cream);
	}
	else if (G.Fight)
	{
		Middle(FString::Printf(TEXT("Old Gnash    %d / 3"), G.BossHearts), 30.0f, 2.0f, Orange);
		Middle(G.BossState == 4 ? TEXT("He is dizzy. Pounce now!") : TEXT("Let him charge into the wall, then pounce"), Lower, 1.5f, Cream);
	}
	else if (-G.Z < 8.0f)
	{
		Middle(TEXT("WASD or arrows to move, Space to jump, Shift to pounce"), Lower, 1.5f, Cream);
	}
	else if (-G.Z > 66.0f && -G.Z < 76.0f && G.Y < 7.0f)
	{
		Middle(TEXT("Run into the ivy to climb"), Lower, 1.5f, Cream);
	}
}
