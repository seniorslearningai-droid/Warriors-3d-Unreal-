#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GoldpeltRules.h"
#include "GoldpeltPawn.generated.h"

class UCameraComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

// Runs the rules sixty times a second and draws everything they describe.
UCLASS()
class AGoldpeltPawn : public APawn
{
	GENERATED_BODY()

public:
	AGoldpeltPawn();
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void Tick(float DeltaSeconds) override;

	Goldpelt::Rules Game;
	int32 FeathersFound = 0;

private:
	enum EShape { Ball, Tube, Spike, Block };

	void LoadLevel();
	void BuildScenery();
	void BuildSolids();
	void BuildCat();
	void BuildCreatures();
	void BuildPickups();
	void ReadPlayer();
	void Draw();
	void MoveCamera(float DeltaSeconds);

	UMaterialInstanceDynamic* Paint(const FLinearColor& Colour);
	USceneComponent* Group(USceneComponent* Parent);
	// Positions and sizes use the web game's units and axes
	UStaticMeshComponent* Part(EShape Shape, USceneComponent* Parent, const FVector& Place, const FVector& Size, const FLinearColor& Colour, const FQuat& Turn = FQuat::Identity);

	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Shapes;
	UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;
	UPROPERTY() TMap<uint32, TObjectPtr<UMaterialInstanceDynamic>> Paints;
	UPROPERTY() TObjectPtr<USceneComponent> World;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY() TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Sky;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Mist;
	UPROPERTY() TObjectPtr<USceneComponent> CatGroup;
	UPROPERTY() TObjectPtr<UPointLightComponent> TailLight;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> CatLegs;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> SolidGroups;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> FoeGroups;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> LogGroups;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> CoinGroups;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> FlyGroups;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> FeatherGroups;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> CheckpointLights;
	UPROPERTY() TObjectPtr<USceneComponent> BossGroup;
	UPROPERTY() TObjectPtr<USceneComponent> DizzyGroup;
	UPROPERTY() TObjectPtr<USceneComponent> TreeLights;

	FVector Eye = FVector::ZeroVector;
	FVector Aim = FVector::ZeroVector;
	float CameraY = 0.0f;
	float Leftover = 0.0f;
	bool bCameraReady = false;
};
