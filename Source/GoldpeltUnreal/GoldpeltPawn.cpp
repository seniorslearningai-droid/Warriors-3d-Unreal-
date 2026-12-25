#include "GoldpeltPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GoldpeltLevelOne.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// The web game uses metres with Y up and the path towards -Z. Unreal uses centimetres with Z up and X forward.
	FVector ToPlace(double X, double Y, double Z) { return FVector(-Z, X, Y) * 100.0; }
	FQuat ToTurn(double X, double Y, double Z, double W) { return FQuat(Z, -X, -Y, W); }
	FQuat YawTurn(double Angle) { return ToTurn(0.0, FMath::Sin(Angle * 0.5), 0.0, FMath::Cos(Angle * 0.5)); }
	FQuat PitchTurn(double Angle) { return ToTurn(FMath::Sin(Angle * 0.5), 0.0, 0.0, FMath::Cos(Angle * 0.5)); }
	FQuat RollTurn(double Angle) { return ToTurn(0.0, 0.0, FMath::Sin(Angle * 0.5), FMath::Cos(Angle * 0.5)); }
	FLinearColor Hex(const TCHAR* Code) { return FLinearColor(FColor::FromHex(Code)); }
}

AGoldpeltPawn::AGoldpeltPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	World = CreateDefaultSubobject<USceneComponent>(TEXT("World"));
	SetRootComponent(World);

	// Only shapes and a material that come with every copy of Unreal
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BallMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> TubeMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SpikeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BlockMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Shapes.Add(BallMesh.Object);
	Shapes.Add(TubeMesh.Object);
	Shapes.Add(SpikeMesh.Object);
	Shapes.Add(BlockMesh.Object);
	BaseMaterial = ShapeMaterial.Object;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(World);
	Camera->SetFieldOfView(79.0f);

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(World);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-58.0, -65.0, 0.0));
	Sun->SetIntensity(6.0f);
	Sun->SetLightColor(Hex(TEXT("FFDFAE")));

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(World);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;

	Sky = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Sky"));
	Sky->SetupAttachment(World);

	Mist = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Mist"));
	Mist->SetupAttachment(World);
	Mist->SetFogDensity(0.02f);
}

void AGoldpeltPawn::BeginPlay()
{
	Super::BeginPlay();
	SetActorTransform(FTransform::Identity);
	LoadLevel();
	BuildSolids();
	BuildScenery();
	BuildCat();
	BuildCreatures();
	BuildPickups();
	Game.Restart();
	Draw();
}

void AGoldpeltPawn::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (APlayerController* Player = Cast<APlayerController>(NewController))
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
}

void AGoldpeltPawn::LoadLevel()
{
	for (const Goldpelt::SolidRow& Row : Goldpelt::SolidRows)
	{
		Goldpelt::Solid S;
		S.Box = Row.Box; S.X = Row.X; S.Z = Row.Z; S.HX = Row.HX; S.HZ = Row.HZ; S.R = Row.R; S.Top = Row.Top; S.H = Row.H;
		S.Climb = Row.Climb; S.ClimbMin = Row.ClimbMin; S.ClimbMax = Row.ClimbMax; S.Bounce = Row.Bounce; S.Drop = Row.Drop;
		S.Move = Row.Move; S.Reach = Row.Reach; S.Speed = Row.Speed; S.HomeX = Row.X; S.HomeTop = Row.Top;
		const int Index = static_cast<int>(Game.Solids.size());
		if (S.Box && FMath::IsNearlyEqual(S.Z, -158.6f, 0.01f)) { Game.GateIn = Index; }
		if (S.Box && FMath::IsNearlyEqual(S.Z, -183.6f, 0.01f) && FMath::IsNearlyZero(S.X)) { Game.GateOut = Index; }
		Game.Solids.push_back(S);
	}
	for (const Goldpelt::FoeRow& Row : Goldpelt::FoeRows)
	{
		Goldpelt::Foe F;
		F.Spiky = Row.Spiky; F.X = Row.X; F.Y = Row.Y; F.Z = Row.Z; F.HomeX = Row.X; F.HomeZ = Row.Z; F.Range = Row.Range;
		Game.Foes.push_back(F);
	}
	auto AddPickup = [](std::vector<Goldpelt::Pickup>& List, const Goldpelt::PointRow& Row)
	{
		Goldpelt::Pickup Item;
		Item.X = Row.X; Item.Y = Row.Y; Item.Z = Row.Z;
		List.push_back(Item);
	};
	for (const Goldpelt::PointRow& Row : Goldpelt::CoinRows) { AddPickup(Game.Coins, Row); }
	for (const Goldpelt::PointRow& Row : Goldpelt::FlyRows) { AddPickup(Game.Flies, Row); }
	for (const Goldpelt::PointRow& Row : Goldpelt::FeatherRows) { AddPickup(Game.Feathers, Row); }
	for (const Goldpelt::ThornRow& Row : Goldpelt::ThornRows)
	{
		Goldpelt::Thorn T;
		T.X = Row.X; T.Y = Row.Y; T.Z = Row.Z; T.R = Row.R;
		Game.Thorns.push_back(T);
	}
	for (const Goldpelt::PointRow& Row : Goldpelt::CheckpointRows)
	{
		Goldpelt::Checkpoint C;
		C.X = Row.X; C.Y = Row.Y; C.Z = Row.Z;
		Game.Checkpoints.push_back(C);
	}
	Game.Logs.resize(10);
}

UMaterialInstanceDynamic* AGoldpeltPawn::Paint(const FLinearColor& Colour)
{
	const uint32 Key = Colour.ToFColor(true).DWColor();
	if (const TObjectPtr<UMaterialInstanceDynamic>* Found = Paints.Find(Key))
	{
		return *Found;
	}
	UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	Made->SetVectorParameterValue(TEXT("Color"), Colour);
	Paints.Add(Key, Made);
	return Made;
}

USceneComponent* AGoldpeltPawn::Group(USceneComponent* Parent)
{
	USceneComponent* Made = NewObject<USceneComponent>(this);
	Made->SetupAttachment(Parent);
	Made->RegisterComponent();
	return Made;
}

UStaticMeshComponent* AGoldpeltPawn::Part(EShape Shape, USceneComponent* Parent, const FVector& Place, const FVector& Size, const FLinearColor& Colour, const FQuat& Turn)
{
	UStaticMeshComponent* Made = NewObject<UStaticMeshComponent>(this);
	Made->SetupAttachment(Parent);
	Made->SetStaticMesh(Shapes[static_cast<int32>(Shape)]);
	Made->SetMaterial(0, Paint(Colour));
	Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Unreal's basic shapes are one metre across
	Made->SetRelativeTransform(FTransform(Turn, ToPlace(Place.X, Place.Y, Place.Z), FVector(Size.Z, Size.X, Size.Y)));
	Made->RegisterComponent();
	return Made;
}

void AGoldpeltPawn::BuildSolids()
{
	const FLinearColor Grass = Hex(TEXT("79B35E"));
	const FLinearColor Earth = Hex(TEXT("8A5A4A"));
	const FLinearColor Rock = Hex(TEXT("7B5058"));
	const FLinearColor Leaf = Hex(TEXT("56A56A"));
	const FLinearColor Bark = Hex(TEXT("6B4A52"));
	const FLinearColor Bramble = Hex(TEXT("6D3B63"));
	const FLinearColor Glow = Hex(TEXT("FFD166"));

	for (int32 i = 0; i < Game.Size(Game.Solids); ++i)
	{
		const Goldpelt::Solid& S = Game.Solids[i];
		// Each group sits at the top of its platform, so moving platforms only move the group
		USceneComponent* G = Group(World);
		G->SetRelativeLocation(ToPlace(S.X, S.Top, S.Z));
		SolidGroups.Add(G);
		if (S.Box && (i == Game.GateIn || i == Game.GateOut))
		{
			const int32 Count = FMath::RoundToInt32(S.HX * 2.0f);
			for (int32 k = 0; k <= Count; ++k)
			{
				Part(Spike, G, FVector(-S.HX + k, -3.4, 0.0), FVector(1.3, 3.4, 1.3), Bramble, RollTurn(k % 2 ? 0.2 : -0.2));
			}
		}
		else if (S.Box && S.HZ < 1.0f && S.HX > 5.0f)
		{
			Part(Tube, G, FVector(0.0, -S.HZ, 0.0), FVector(S.HZ * 2.0, S.HX * 2.0, S.HZ * 2.0), Bark, RollTurn(UE_DOUBLE_HALF_PI));
		}
		else if (S.Box && (S.HX < 1.0f || S.HZ < 1.0f))
		{
			Part(Block, G, FVector(0.0, -S.H * 0.5, 0.0), FVector(S.HX * 2.0, S.H, S.HZ * 2.0), Rock);
		}
		else if (S.Box)
		{
			Part(Block, G, FVector(0.0, -0.25, 0.0), FVector(S.HX * 2.0, 0.5, S.HZ * 2.0), Grass);
			Part(Block, G, FVector(0.0, -0.5 - S.H * 0.5, 0.0), FVector(S.HX * 2.0 - 0.3, S.H, S.HZ * 2.0 - 0.3), Earth);
		}
		else if (S.Bounce > 0.0f)
		{
			Part(Tube, G, FVector(0.0, -0.8, 0.0), FVector(1.0, 1.4, 1.0), Hex(TEXT("FFF0D0")));
			Part(Ball, G, FVector(0.0, -0.45, 0.0), FVector(S.R * 2.2, 0.9, S.R * 2.2), Hex(TEXT("E0566B")));
		}
		else if (S.R < 0.9f)
		{
			// Tree trunks and boulders are already part of the scenery
		}
		else if (S.H > 6.0f)
		{
			// The Lantern Tree
			Part(Tube, G, FVector(0.0, -S.H * 0.5, 0.0), FVector(S.R * 1.7, S.H, S.R * 1.7), Bark);
			for (int32 k = 0; k < 7; ++k)
			{
				const double A = k * 0.9;
				const double Far = k ? 3.4 : 0.0;
				Part(Ball, G, FVector(FMath::Cos(A) * Far, k ? 0.6 : 2.6, FMath::Sin(A) * Far), FVector(5.6, 4.2, 5.6), Leaf);
			}
			TreeLights = Group(G);
			for (int32 k = 0; k < 14; ++k)
			{
				const double A = k * 0.449;
				Part(Ball, TreeLights, FVector(FMath::Cos(A) * 5.2, -1.4 + (k % 3) * 0.7, FMath::Sin(A) * 5.2), FVector(0.6), Glow);
			}
			UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
			Light->SetupAttachment(TreeLights);
			Light->SetIntensity(60000.0f);
			Light->SetLightColor(Glow);
			Light->SetAttenuationRadius(2500.0f);
			Light->SetCastShadows(false);
			Light->SetRelativeLocation(ToPlace(0.0, -3.0, 5.0));
			Light->RegisterComponent();
		}
		else if (S.H > 2.0f && S.Top > 3.0f)
		{
			Part(Tube, G, FVector(0.0, -S.H * 0.5, 0.0), FVector(S.R * 2.0, S.H, S.R * 2.0), Bark);
			Part(Tube, G, FVector(0.0, -0.1, 0.0), FVector(S.R * 1.8, 0.22, S.R * 1.8), Hex(TEXT("E8BD8B")));
		}
		else
		{
			const bool bPad = S.H < 0.9f;
			Part(Tube, G, FVector(0.0, -S.H * 0.5, 0.0), FVector(S.R * 2.0, S.H, S.R * 2.0), S.Drop ? Hex(TEXT("D98A55")) : bPad ? Leaf : Rock);
		}
	}
	// The river far below
	Part(Block, World, FVector(0.0, -1.7, -95.0), FVector(260.0, 0.2, 380.0), Hex(TEXT("3F8FA8")));
}

void AGoldpeltPawn::BuildScenery()
{
	TMap<int32, UInstancedStaticMeshComponent*> Batches;
	for (const Goldpelt::SceneryRow& Row : Goldpelt::SceneryRows)
	{
		// Grouped by shape, colour and 40-metre stretch, so stretches out of view are skipped
		const int32 Shape = Row.Shape == 3 ? static_cast<int32>(Spike) : Row.Shape;
		const int32 Stretch = FMath::Clamp(FMath::FloorToInt32(-Row.Z / 40.0f) + 2, 0, 19);
		const int32 Key = (Row.Colour * 4 + Shape) * 20 + Stretch;
		UInstancedStaticMeshComponent*& Batch = Batches.FindOrAdd(Key);
		if (!Batch)
		{
			const Goldpelt::ColourRow& C = Goldpelt::SceneryColours[Row.Colour];
			Batch = NewObject<UInstancedStaticMeshComponent>(this);
			Batch->SetupAttachment(World);
			Batch->SetStaticMesh(Shapes[Shape]);
			Batch->SetMaterial(0, Paint(FLinearColor(C.R, C.G, C.B)));
			Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Batch->SetCastShadow(Row.Shape != 3);
			Batch->RegisterComponent();
		}
		const FQuat Turn = ToTurn(Row.QX, Row.QY, Row.QZ, Row.QW);
		FVector Place = ToPlace(Row.X, Row.Y, Row.Z);
		FVector Size(Row.SZ * 2.0, Row.SX * 2.0, Row.SY * 2.0);
		if (Shape != static_cast<int32>(Ball))
		{
			Size.Z = Row.SY;
		}
		if (Row.Shape == 3)
		{
			// Grass and ferns are drawn as slim cones that stand on the ground
			Size.X *= 0.35;
			Size.Y *= 0.35;
			Place += Turn.RotateVector(FVector(0.0, 0.0, Row.SY * 50.0));
		}
		Batch->AddInstance(FTransform(Turn, Place, Size));
	}
}

void AGoldpeltPawn::BuildCat()
{
	const FLinearColor Fur = Hex(TEXT("F39A1E"));
	const FLinearColor Dark = Hex(TEXT("D9771A"));
	const FLinearColor Cream = Hex(TEXT("FFE3B0"));
	const FLinearColor Black = Hex(TEXT("1C1420"));
	const FLinearColor Glow = Hex(TEXT("FFD166"));

	CatGroup = Group(World);
	Part(Ball, CatGroup, FVector(0.0, 0.52, -0.1), FVector(0.66, 0.62, 0.95), Fur);
	Part(Ball, CatGroup, FVector(0.0, 0.46, 0.18), FVector(0.46, 0.46, 0.5), Cream);
	Part(Ball, CatGroup, FVector(0.0, 0.98, 0.34), FVector(0.8, 0.7, 0.68), Fur);
	Part(Ball, CatGroup, FVector(0.0, 0.88, 0.63), FVector(0.32, 0.22, 0.2), Cream);
	Part(Ball, CatGroup, FVector(0.0, 0.94, 0.73), FVector(0.09, 0.07, 0.06), Black);
	for (int32 i = 0; i < 2; ++i)
	{
		const double Side = i ? 1.0 : -1.0;
		Part(Ball, CatGroup, FVector(Side * 0.19, 1.05, 0.63), FVector(0.13, 0.17, 0.08), Black);
		Part(Ball, CatGroup, FVector(Side * 0.17, 1.09, 0.67), FVector(0.045), FLinearColor::White);
		Part(Spike, CatGroup, FVector(Side * 0.24, 1.38, 0.3), FVector(0.32, 0.42, 0.2), Fur, RollTurn(Side * -0.22));
		Part(Spike, CatGroup, FVector(Side * 0.235, 1.35, 0.35), FVector(0.18, 0.28, 0.14), Cream, RollTurn(Side * -0.22));
	}
	for (int32 i = 0; i < 4; ++i)
	{
		USceneComponent* Leg = Group(CatGroup);
		Leg->SetRelativeLocation(ToPlace(i % 2 ? 0.2 : -0.2, 0.38, i < 2 ? 0.22 : -0.38));
		Part(Tube, Leg, FVector(0.0, -0.17, 0.0), FVector(0.2, 0.34, 0.2), Fur);
		Part(Ball, Leg, FVector(0.0, -0.31, 0.04), FVector(0.24, 0.16, 0.28), Dark);
		CatLegs.Add(Leg);
	}
	for (int32 i = 0; i < 5; ++i)
	{
		Part(Ball, CatGroup, FVector(0.0, 0.6 + i * 0.15, -0.56 - FMath::Sin(i * 0.6) * 0.22), FVector(0.2), i > 3 ? Glow : i % 2 ? Dark : Fur);
	}
	TailLight = NewObject<UPointLightComponent>(this);
	TailLight->SetupAttachment(CatGroup);
	TailLight->SetIntensity(3000.0f);
	TailLight->SetLightColor(Glow);
	TailLight->SetAttenuationRadius(700.0f);
	TailLight->SetCastShadows(false);
	TailLight->SetRelativeLocation(ToPlace(0.0, 1.3, -0.8));
	TailLight->RegisterComponent();
}

void AGoldpeltPawn::BuildCreatures()
{
	const FLinearColor White = FLinearColor::White;
	const FLinearColor Black = Hex(TEXT("1C1420"));
	for (const Goldpelt::Foe& F : Game.Foes)
	{
		USceneComponent* G = Group(World);
		FoeGroups.Add(G);
		Part(Ball, G, FVector(0.0, 0.42, 0.0), FVector(1.1, 0.84, 1.2), F.Spiky ? Hex(TEXT("8C4870")) : Hex(TEXT("5A5A94")));
		for (int32 i = 0; i < 2; ++i)
		{
			const double Side = i ? 0.2 : -0.2;
			Part(Ball, G, FVector(Side, 0.55, 0.5), FVector(0.24, 0.28, 0.2), White);
			Part(Ball, G, FVector(Side, 0.55, 0.59), FVector(0.1, 0.14, 0.08), Black);
		}
		for (int32 i = 0; F.Spiky && i < 5; ++i)
		{
			Part(Spike, G, FVector((i % 2 ? 0.2 : -0.2) * (i < 4 ? 1.0 : 0.0), 0.95, 0.15 - i * 0.12), FVector(0.24, 0.5, 0.24), Hex(TEXT("FFF0D0")));
		}
	}
	for (int32 i = 0; i < Game.Size(Game.Logs); ++i)
	{
		USceneComponent* G = Group(World);
		LogGroups.Add(G);
		Part(Tube, G, FVector::ZeroVector, FVector(1.24, 4.0, 1.24), Hex(TEXT("A06A55")), RollTurn(UE_DOUBLE_HALF_PI));
		Part(Tube, G, FVector::ZeroVector, FVector(1.0, 4.06, 1.0), Hex(TEXT("E8BD8B")), RollTurn(UE_DOUBLE_HALF_PI));
		Part(Ball, G, FVector(0.6, 0.55, 0.0), FVector(0.5, 0.3, 0.3), Hex(TEXT("6B4A52")));
	}
	// Old Gnash the boar
	BossGroup = Group(World);
	const FLinearColor Hide = Hex(TEXT("7B5058"));
	Part(Ball, BossGroup, FVector(0.0, 1.25, -0.2), FVector(2.3, 2.1, 3.0), Hide);
	Part(Ball, BossGroup, FVector(0.0, 1.3, 1.2), FVector(1.6, 1.5, 1.5), Hide);
	Part(Tube, BossGroup, FVector(0.0, 1.05, 1.9), FVector(0.7, 0.5, 0.7), Hex(TEXT("F2A0B5")), PitchTurn(UE_DOUBLE_HALF_PI));
	for (int32 i = 0; i < 2; ++i)
	{
		const double Side = i ? 1.0 : -1.0;
		Part(Spike, BossGroup, FVector(Side * 0.55, 1.15, 1.95), FVector(0.26, 0.8, 0.26), Hex(TEXT("FFF0D0")), RollTurn(Side * -0.3));
		Part(Spike, BossGroup, FVector(Side * 0.6, 2.1, 1.0), FVector(0.5, 0.6, 0.3), Hide, RollTurn(Side * -0.5));
		Part(Ball, BossGroup, FVector(Side * 0.38, 1.6, 1.82), FVector(0.26, 0.3, 0.2), White);
		Part(Ball, BossGroup, FVector(Side * 0.36, 1.58, 1.92), FVector(0.12, 0.16, 0.1), Black);
		Part(Tube, BossGroup, FVector(Side * 0.7, 0.35, 0.7), FVector(0.5, 0.7, 0.5), Hex(TEXT("4A3C5A")));
		Part(Tube, BossGroup, FVector(Side * 0.7, 0.35, -1.0), FVector(0.5, 0.7, 0.5), Hex(TEXT("4A3C5A")));
	}
	for (int32 i = 0; i < 5; ++i)
	{
		Part(Spike, BossGroup, FVector(0.0, 2.3 - i * 0.08, 0.7 - i * 0.5), FVector(0.4, 0.7, 0.5), Hex(TEXT("4A3C5A")));
	}
	DizzyGroup = Group(BossGroup);
	DizzyGroup->SetRelativeLocation(ToPlace(0.0, 2.8, 1.0));
	for (int32 i = 0; i < 4; ++i)
	{
		Part(Ball, DizzyGroup, FVector(FMath::Cos(i * 1.57) * 0.9, 0.0, FMath::Sin(i * 1.57) * 0.9), FVector(0.3), Hex(TEXT("FFD166")));
	}
}

void AGoldpeltPawn::BuildPickups()
{
	const FLinearColor Copper = Hex(TEXT("F0905F"));
	const FLinearColor Cream = Hex(TEXT("FFF0D0"));
	for (int32 i = 0; i < Game.Size(Game.Coins); ++i)
	{
		USceneComponent* G = Group(World);
		CoinGroups.Add(G);
		Part(Tube, G, FVector::ZeroVector, FVector(0.8, 0.12, 0.8), Copper, PitchTurn(UE_DOUBLE_HALF_PI));
		Part(Ball, G, FVector(0.0, -0.08, 0.0), FVector(0.3, 0.26, 0.2), Cream);
		for (int32 k = 0; k < 3; ++k)
		{
			Part(Ball, G, FVector((k - 1) * 0.16, k == 1 ? 0.19 : 0.13, 0.0), FVector(0.12, 0.14, 0.18), Cream);
		}
	}
	for (int32 i = 0; i < Game.Size(Game.Flies); ++i)
	{
		USceneComponent* G = Group(World);
		FlyGroups.Add(G);
		Part(Ball, G, FVector::ZeroVector, FVector(0.26), Hex(TEXT("FFE98A")));
	}
	for (int32 i = 0; i < Game.Size(Game.Feathers); ++i)
	{
		USceneComponent* G = Group(World);
		FeatherGroups.Add(G);
		Part(Ball, G, FVector::ZeroVector, FVector(0.36, 1.2, 0.1), Hex(TEXT("7FD8FF")), RollTurn(0.3));
	}
	for (const Goldpelt::Checkpoint& C : Game.Checkpoints)
	{
		// The stones are part of the scenery; this is the light that wakes above them
		USceneComponent* G = Group(World);
		CheckpointLights.Add(G);
		G->SetRelativeLocation(ToPlace(C.X, C.Y + 1.3, C.Z));
		Part(Ball, G, FVector::ZeroVector, FVector(0.5), Hex(TEXT("FFD166")));
	}
}

void AGoldpeltPawn::ReadPlayer()
{
	const APlayerController* Player = Cast<APlayerController>(GetController());
	if (!Player)
	{
		return;
	}
	auto Down = [Player](const FKey& Key) { return Player->IsInputKeyDown(Key); };
	auto Pressed = [Player](const FKey& Key) { return Player->WasInputKeyJustPressed(Key); };

	float Across = Player->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	float Along = Player->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	if (FMath::Abs(Across) < 0.2f) { Across = 0.0f; }
	if (FMath::Abs(Along) < 0.2f) { Along = 0.0f; }
	if (Down(EKeys::D) || Down(EKeys::Right)) { Across += 1.0f; }
	if (Down(EKeys::A) || Down(EKeys::Left)) { Across -= 1.0f; }
	if (Down(EKeys::W) || Down(EKeys::Up)) { Along += 1.0f; }
	if (Down(EKeys::S) || Down(EKeys::Down)) { Along -= 1.0f; }
	Game.InX = FMath::Clamp(Across, -1.0f, 1.0f);
	Game.InY = FMath::Clamp(Along, -1.0f, 1.0f);

	Game.JumpHeld = Down(EKeys::SpaceBar) || Down(EKeys::Z) || Down(EKeys::LeftMouseButton) || Down(EKeys::Gamepad_FaceButton_Bottom);
	if (Pressed(EKeys::SpaceBar) || Pressed(EKeys::Z) || Pressed(EKeys::LeftMouseButton) || Pressed(EKeys::Gamepad_FaceButton_Bottom))
	{
		Game.PressJump();
	}
	if (Pressed(EKeys::LeftShift) || Pressed(EKeys::J) || Pressed(EKeys::RightMouseButton) || Pressed(EKeys::Gamepad_FaceButton_Left))
	{
		Game.PressPounce();
	}
	if (Game.Won && Game.WinTime > 1.0f && (Pressed(EKeys::Enter) || Pressed(EKeys::Gamepad_Special_Right)))
	{
		Game.Restart();
		bCameraReady = false;
	}
}

void AGoldpeltPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ReadPlayer();
	Leftover = FMath::Min(Leftover + DeltaSeconds, 0.1f);
	while (Leftover >= Game.DT)
	{
		Game.Tick();
		Leftover -= Game.DT;
	}
	FeathersFound = Game.FeatherCount();
	Draw();
	MoveCamera(DeltaSeconds);
}

void AGoldpeltPawn::Draw()
{
	const double T = Game.Time;
	CatGroup->SetRelativeLocation(ToPlace(Game.X, Game.Y, Game.Z));
	CatGroup->SetRelativeRotation(YawTurn(Game.Yaw) * PitchTurn(Game.Climbing ? -1.2 : Game.Dash > 0.0f ? 0.25 : 0.0));
	const double Wide = 1.0 + Game.Squash * 0.6;
	CatGroup->SetRelativeScale3D(FVector(Wide, Wide, 1.0 - Game.Squash));
	CatGroup->SetVisibility(Game.Safe <= 0.0f || FMath::Fmod(T, 0.2) < 0.13, true);
	const double Pace = FMath::Min(1.0f, Game.Length(Game.VX, Game.VZ) / 8.0f);
	for (int32 i = 0; i < CatLegs.Num(); ++i)
	{
		const double Swing = Game.Ground >= 0 ? FMath::Sin(T * 16.0 + (i == 1 || i == 2 ? UE_DOUBLE_PI : 0.0)) * Pace * 0.8 : (i < 2 ? -0.7 : 0.7);
		CatLegs[i]->SetRelativeRotation(PitchTurn(Swing));
	}

	for (int32 i = 0; i < SolidGroups.Num(); ++i)
	{
		const Goldpelt::Solid& S = Game.Solids[i];
		if (S.Move != 0 || S.Drop) { SolidGroups[i]->SetRelativeLocation(ToPlace(S.X, S.Top, S.Z)); }
		if (S.Bounce > 0.0f) { SolidGroups[i]->SetRelativeScale3D(FVector(1.0 + S.Pop * 0.15, 1.0 + S.Pop * 0.15, 1.0 - S.Pop * 0.3)); }
		if (i == Game.GateIn || i == Game.GateOut) { SolidGroups[i]->SetVisibility(S.On, true); }
	}
	for (int32 i = 0; i < FoeGroups.Num(); ++i)
	{
		const Goldpelt::Foe& F = Game.Foes[i];
		const bool bShow = F.Dead < 0.6f;
		FoeGroups[i]->SetVisibility(bShow, true);
		if (!bShow) { continue; }
		const double Hop = F.Dead > 0.0f && !F.Flat ? F.Dead * 6.0 - F.Dead * F.Dead * 14.0 : FMath::Abs(FMath::Sin(T * 7.0 + i)) * 0.06;
		FoeGroups[i]->SetRelativeLocation(ToPlace(F.X, F.Y + Hop, F.Z));
		FoeGroups[i]->SetRelativeRotation(YawTurn(F.Yaw));
		FoeGroups[i]->SetRelativeScale3D(FVector(1.0, 1.0, F.Dead > 0.0f && F.Flat ? 0.2 : 1.0));
	}
	for (int32 i = 0; i < LogGroups.Num(); ++i)
	{
		const Goldpelt::RollingLog& L = Game.Logs[i];
		LogGroups[i]->SetVisibility(L.On, true);
		LogGroups[i]->SetRelativeLocation(ToPlace(L.X, L.Y, L.Z));
		LogGroups[i]->SetRelativeRotation(PitchTurn(L.Spin));
	}
	auto ShowPickups = [this, T](const TArray<TObjectPtr<USceneComponent>>& Groups, const std::vector<Goldpelt::Pickup>& Items, double Speed)
	{
		for (int32 i = 0; i < Groups.Num(); ++i)
		{
			const Goldpelt::Pickup& Item = Items[i];
			Groups[i]->SetVisibility(!Item.Got, true);
			if (Item.Got) { continue; }
			Groups[i]->SetRelativeLocation(ToPlace(Item.X, Item.Y + FMath::Sin(T * 2.2 + i) * 0.08, Item.Z));
			Groups[i]->SetRelativeRotation(YawTurn(T * Speed + i * 0.4));
		}
	};
	ShowPickups(CoinGroups, Game.Coins, 2.6);
	ShowPickups(FlyGroups, Game.Flies, 0.0);
	ShowPickups(FeatherGroups, Game.Feathers, 1.4);
	for (int32 i = 0; i < CheckpointLights.Num(); ++i) { CheckpointLights[i]->SetVisibility(Game.Checkpoints[i].Lit, true); }
	if (TreeLights) { TreeLights->SetVisibility(Game.Won, true); }

	const bool bAsleep = Game.BossState == 6;
	const double Lift = Game.BossState == 5 ? FMath::Sin(FMath::Min(Game.BossTimer / 0.7f, 1.0f) * UE_DOUBLE_PI) * 0.7 : bAsleep ? 0.75 : 0.0;
	const double Lean = bAsleep ? 1.35 : Game.BossState == 4 ? FMath::Sin(Game.BossTimer * 5.0) * 0.07 : 0.0;
	BossGroup->SetRelativeLocation(ToPlace(Game.BossX, 13.0 + Lift, Game.BossZ));
	BossGroup->SetRelativeRotation(YawTurn(Game.BossYaw) * RollTurn(Lean));
	DizzyGroup->SetVisibility(Game.BossState == 4, true);
	DizzyGroup->SetRelativeRotation(YawTurn(T * 4.0));
}

void AGoldpeltPawn::MoveCamera(float DeltaSeconds)
{
	auto Blend = [DeltaSeconds](double Speed) { return 1.0 - FMath::Exp(-DeltaSeconds * Speed); };
	if (!bCameraReady) { CameraY = Game.Y; }
	else if (Game.Ground >= 0 || Game.Climbing || Game.Y < CameraY) { CameraY = FMath::Lerp(CameraY, Game.Y, static_cast<float>(Blend(Game.Y < CameraY ? 6.0 : 4.0))); }

	const double Zoom = Game.Fight ? 1.28 : 1.0;
	FVector WantEye = ToPlace(Game.X * 0.72, CameraY + 6.3 * Zoom, Game.Z + 10.4 * Zoom);
	FVector WantAim = ToPlace(Game.X * 0.86, CameraY + 0.9, Game.Z - 3.2);
	if (Game.Won)
	{
		const double A = Game.WinTime * 0.12;
		WantEye = ToPlace(FMath::Sin(A) * 13.0, Game.GoalY + 4.5, Game.GoalZ + FMath::Cos(A) * 15.0);
		WantAim = ToPlace(0.0, Game.GoalY + 4.5, Game.GoalZ);
	}
	const double K = bCameraReady ? Blend(Game.Won ? 2.2 : 7.0) : 1.0;
	bCameraReady = true;
	Eye = FMath::Lerp(Eye, WantEye, K);
	Aim = FMath::Lerp(Aim, WantAim, K);
	Camera->SetRelativeLocationAndRotation(Eye, (Aim - Eye).Rotation());
}
