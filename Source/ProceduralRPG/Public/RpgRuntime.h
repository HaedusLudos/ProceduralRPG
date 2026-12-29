#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "RpgRules.h"
#include "RpgRuntime.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UCameraComponent;
class UFloatingPawnMovement;

struct FRpgEncounter
{
    FVector Point;
    FString Name;
    int32 Difficulty;
    int32 RegionIndex;
};

UCLASS()
class PROCEDURALRPG_API ARpgPawn : public APawn
{
    GENERATED_BODY()
public:
    ARpgPawn();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual UPawnMovementComponent* GetMovementComponent() const override;
    void SetDestination(FVector Point);
    void SelectAncestry(int32 Index);
    void ChooseDialogue(int32 Choice);
    void RandomizeBuild();
    void Interact();
    void Attack();
    void UseAbility();
    void CycleClass();
    void NewWorld();
    void BuyItem();
    void RepairItem();
    void SelectItem();
    void MoveSelected(int32 X, int32 Y);
    void RotateItem();
    void EquipItem();
    void DropItem();
    void Rest();
    void ToggleSurvival();

    FRpgCharacter Character;
    FString Message;
    bool bDialogueOpen = false;
    bool bStarted = false;
    bool bEncounterDefeated = false;
    TSet<int32> DefeatedEncounters;
    bool bDialogueResolved = false;
    bool bMerchantOpen = false;
    int32 SelectedItem = 0;
    bool bSurvival = false;
    float NeedsTime = 0;
    int32 Needs = 0;
private:
    void MoveX(float Value);
    void MoveY(float Value);
    UPROPERTY() USphereComponent* Body;
    UPROPERTY() UStaticMeshComponent* Mesh;
    UPROPERTY() UCameraComponent* Camera;
    UPROPERTY() UFloatingPawnMovement* Movement;
    FVector Destination = FVector::ZeroVector;
    bool bMovingToDestination = false;
};

UCLASS()
class PROCEDURALRPG_API ARpgController : public APlayerController
{
    GENERATED_BODY()
public:
    ARpgController();
    virtual void PlayerTick(float DeltaTime) override;
};

UCLASS()
class PROCEDURALRPG_API ARpgGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARpgGameMode();
    virtual void BeginPlay() override;
    virtual void RestartPlayer(AController* NewPlayer) override;
    void Regenerate();
    FVector StartPoint() const;
    FVector NpcPoint = FVector::ZeroVector;
    FVector MerchantPoint = FVector::ZeroVector;
    FVector EncounterPoint = FVector::ZeroVector;
    int32 Seed = 0;
    TArray<FRpgRegion> Regions;
    TArray<FRpgEncounter> Encounters;
private:
    void BuildWorld();
    void AddShape(const TCHAR* Asset, FVector Position, FVector Scale, FRotator Rotation = FRotator::ZeroRotator);
    TArray<TWeakObjectPtr<AActor>> Shapes;
};

UCLASS()
class PROCEDURALRPG_API ARpgHud : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
