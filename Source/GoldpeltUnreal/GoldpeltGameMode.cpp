#include "GoldpeltGameMode.h"
#include "GoldpeltHUD.h"
#include "GoldpeltPawn.h"

AGoldpeltGameMode::AGoldpeltGameMode()
{
	DefaultPawnClass = AGoldpeltPawn::StaticClass();
	HUDClass = AGoldpeltHUD::StaticClass();
}
