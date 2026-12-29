#include "RpgRuntime.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"

ARpgPawn::ARpgPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    Body = CreateDefaultSubobject<USphereComponent>(TEXT("Body"));
    Body->InitSphereRadius(28);
    Body->SetCollisionProfileName(TEXT("Pawn"));
    RootComponent = Body;
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Avatar"));
    Mesh->SetupAttachment(Body);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Sphere.Succeeded()) Mesh->SetStaticMesh(Sphere.Object);
    Mesh->SetRelativeScale3D(FVector(0.55, 0.55, 1.0));
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Body);
    Camera->SetUsingAbsoluteRotation(true);
    Camera->SetRelativeLocation(FVector(0, -650, 850));
    Camera->SetRelativeRotation(FRotator(-52, 90, 0));
    Movement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("Movement"));
    Movement->MaxSpeed = 450;
    Movement->SetUpdatedComponent(Body);
    AutoPossessPlayer = EAutoReceiveInput::Disabled;
    RpgRules::SetBuild(Character, ERpgAncestry::Human, ERpgClass::Warden);
    Message = TEXT("Choose ancestry 1-8, C for class, R for a random build.");
}

UPawnMovementComponent* ARpgPawn::GetMovementComponent() const { return Movement; }

void ARpgPawn::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("MoveX"), this, &ARpgPawn::MoveX);
    Input->BindAxis(TEXT("MoveY"), this, &ARpgPawn::MoveY);
    Input->BindAction(TEXT("Interact"), IE_Pressed, this, &ARpgPawn::Interact);
    Input->BindAction(TEXT("Attack"), IE_Pressed, this, &ARpgPawn::Attack);
    Input->BindKey(EKeys::Q, IE_Pressed, this, &ARpgPawn::UseAbility);
    Input->BindKey(EKeys::C, IE_Pressed, this, &ARpgPawn::CycleClass);
    Input->BindKey(EKeys::R, IE_Pressed, this, &ARpgPawn::RandomizeBuild);
    Input->BindKey(EKeys::N, IE_Pressed, this, &ARpgPawn::NewWorld);
    Input->BindKey(EKeys::B, IE_Pressed, this, &ARpgPawn::BuyItem);
    Input->BindKey(EKeys::T, IE_Pressed, this, &ARpgPawn::RepairItem);
    Input->BindKey(EKeys::I, IE_Pressed, this, &ARpgPawn::SelectItem);
    Input->BindKey(EKeys::V, IE_Pressed, this, &ARpgPawn::RotateItem);
    Input->BindKey(EKeys::G, IE_Pressed, this, &ARpgPawn::EquipItem);
    Input->BindKey(EKeys::X, IE_Pressed, this, &ARpgPawn::DropItem);
    Input->BindKey(EKeys::Z, IE_Pressed, this, &ARpgPawn::Rest);
    Input->BindKey(EKeys::H, IE_Pressed, this, &ARpgPawn::ToggleSurvival);
}

void ARpgPawn::MoveX(float Value)
{
    if (FMath::Abs(Value) > 0.01f) bMovingToDestination = false;
    AddMovementInput(FVector::ForwardVector, Value);
}
void ARpgPawn::MoveY(float Value)
{
    if (FMath::Abs(Value) > 0.01f) bMovingToDestination = false;
    AddMovementInput(FVector::RightVector, Value);
}

void ARpgPawn::SetDestination(FVector Point)
{
    Destination = Point;
    Destination.Z = GetActorLocation().Z;
    bMovingToDestination = true;
}

void ARpgPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bMovingToDestination)
    {
        FVector Direction = Destination - GetActorLocation();
        Direction.Z = 0;
        if (Direction.Size() < 35) bMovingToDestination = false;
        else AddMovementInput(Direction.GetSafeNormal());
    }
    FVector Position = GetActorLocation();
    const FVector Clamped(FMath::Clamp(Position.X, -2150.0, 2150.0), FMath::Clamp(Position.Y, -2150.0, 2150.0), 55);
    if (!Position.Equals(Clamped, 0.1)) SetActorLocation(Clamped);
    if (bSurvival)
    {
        NeedsTime += DeltaSeconds;
        if (NeedsTime >= 30)
        {
            NeedsTime -= 30;
            ++Needs;
            if (Needs >= 6)
            {
                Character.Health = FMath::Max(1, Character.Health - 1);
                Message = TEXT("Survival needs cost 1 health. Rest near the warden.");
            }
        }
    }
}

void ARpgPawn::SelectAncestry(int32 Index)
{
    if (bStarted || Index < 0 || Index >= 8) return;
    RpgRules::SetBuild(Character, static_cast<ERpgAncestry>(Index), Character.Class);
    Message = TEXT("Build updated.");
}
void ARpgPawn::CycleClass()
{
    if (bStarted) return;
    RpgRules::SetBuild(Character, Character.Ancestry, static_cast<ERpgClass>((static_cast<int32>(Character.Class) + 1) % 3));
    Message = TEXT("Class updated.");
}
void ARpgPawn::RandomizeBuild()
{
    if (bStarted) return;
    RpgRules::SetBuild(Character, static_cast<ERpgAncestry>(FMath::RandRange(0, 7)), static_cast<ERpgClass>(FMath::RandRange(0, 2)));
    Message = TEXT("Random build selected.");
}
void ARpgPawn::ChooseDialogue(int32 Choice)
{
    if (!bDialogueOpen || (Choice != 1 && Choice != 2)) return;
    bDialogueOpen = false;
    bDialogueResolved = true;
    if (Choice == 1)
    {
        const int32 Roll = FMath::RandRange(1, 20);
        const int32 Bonus = RpgRules::Modifier(Character.Attributes.Charisma) + Character.NextCheckBonus;
        Character.NextCheckBonus = 0;
        const bool bSuccess = Roll + Bonus >= 12;
        Character.Reputation += bSuccess ? 2 : -1;
        if (const ARpgGameMode* Mode = GetWorld()->GetAuthGameMode<ARpgGameMode>())
            if (Mode->Regions.Num()) Character.FactionReputation.FindOrAdd(Mode->Regions[0].Faction) += bSuccess ? 2 : -1;
        if (bSuccess) RpgRules::GrantXP(Character, 50);
        Message = FString::Printf(TEXT("Persuasion %d + %d vs 12. Reputation %+d."), Roll, Bonus, bSuccess ? 2 : -1);
    }
    else
    {
        Character.Reputation -= 2;
        if (const ARpgGameMode* Mode = GetWorld()->GetAuthGameMode<ARpgGameMode>())
            if (Mode->Regions.Num()) Character.FactionReputation.FindOrAdd(Mode->Regions[0].Faction) -= 2;
        Message = TEXT("You declined the request. Reputation -2.");
    }
}
void ARpgPawn::Interact()
{
    const ARpgGameMode* Mode = GetWorld()->GetAuthGameMode<ARpgGameMode>();
    if (!Mode) return;
    bMerchantOpen = FVector::Dist2D(GetActorLocation(), Mode->MerchantPoint) < 160;
    if (bMerchantOpen)
    {
        bStarted = true;
        Message = TEXT("Merchant: B buys a tonic for 3 gold. T repairs selected item for 2 gold.");
        return;
    }
    if (FVector::Dist2D(GetActorLocation(), Mode->NpcPoint) < 160 && !bDialogueResolved)
    {
        bStarted = true;
        bDialogueOpen = true;
        Message = TEXT("Warden: Will you aid the River Compact? 1 Persuade, 2 Decline.");
    }
    else Message = TEXT("Approach the settlement marker to speak.");
}
void ARpgPawn::Attack()
{
    const ARpgGameMode* Mode = GetWorld()->GetAuthGameMode<ARpgGameMode>();
    int32 EncounterIndex = INDEX_NONE;
    if (Mode)
        for (int32 I = 0; I < Mode->Encounters.Num(); ++I)
            if (!DefeatedEncounters.Contains(I) && FVector::Dist2D(GetActorLocation(), Mode->Encounters[I].Point) <= 160)
            { EncounterIndex = I; break; }
    if (!Mode || EncounterIndex == INDEX_NONE)
    { Message = TEXT("Approach the encounter marker to attack."); return; }
    bStarted = true;
    const int32 Roll = FMath::RandRange(1, 20);
    int32 Bonus = RpgRules::CheckBonus(Character, true) + Character.NextCheckBonus;
    Character.NextCheckBonus = 0;
    for (FRpgItem& Item : Character.Inventory)
        if (Item.bEquipped && Item.Durability > 0)
        {
            ++Bonus;
            --Item.Durability;
            break;
        }
    if (Character.Level >= 2) Bonus += 1;
    const FRpgEncounter& Encounter = Mode->Encounters[EncounterIndex];
    if (Roll + Bonus >= Encounter.Difficulty)
    {
        DefeatedEncounters.Add(EncounterIndex);
        Character.Gold += 5;
        Character.Reputation += 1;
        if (Mode->Regions.IsValidIndex(Encounter.RegionIndex)) Character.FactionReputation.FindOrAdd(Mode->Regions[Encounter.RegionIndex].Faction) += 1;
        const bool bLevel = RpgRules::GrantXP(Character, 100);
        Message = FString::Printf(TEXT("%s defeated. %d + %d vs %d. +100 XP, +5 gold%s."), *Encounter.Name, Roll, Bonus, Encounter.Difficulty, bLevel ? TEXT(", level up") : TEXT(""));
    }
    else
    {
        Character.Health -= 2;
        if (Character.Health <= 0)
        {
            Character.Health = 12 + RpgRules::Modifier(Character.Attributes.Constitution);
            SetActorLocation(Mode->StartPoint());
            Message = TEXT("Defeated. You recover at the starting settlement.");
        }
        else Message = FString::Printf(TEXT("Miss %d + %d vs %d. Lose 2 health."), Roll, Bonus, Encounter.Difficulty);
    }
}
void ARpgPawn::UseAbility()
{
    if (Character.bAbilityUsed) { Message = TEXT("Ancestry ability already used."); return; }
    Character.bAbilityUsed = true;
    const int32 MaxHealth = 12 + RpgRules::Modifier(Character.Attributes.Constitution) + 4 * (Character.Level - 1);
    switch (Character.Ancestry)
    {
    case ERpgAncestry::Human: Character.NextCheckBonus = 3; break;
    case ERpgAncestry::Orc: Character.NextCheckBonus = 4; break;
    case ERpgAncestry::Goblin: Character.NextCheckBonus = 2; break;
    case ERpgAncestry::Elf: Character.NextCheckBonus = 3; break;
    case ERpgAncestry::Dwarf: Character.Health = FMath::Min(MaxHealth, Character.Health + 4); break;
    case ERpgAncestry::Undead: Character.Health = FMath::Min(MaxHealth, Character.Health + 5); break;
    case ERpgAncestry::Fey: Character.NextCheckBonus = 4; break;
    case ERpgAncestry::Beastfolk: Character.NextCheckBonus = 3; break;
    default: break;
    }
    bStarted = true;
    Message = RpgRules::AncestryName(Character.Ancestry) + TEXT(" ability used. Rest to recover it.");
}

void ARpgPawn::BuyItem()
{
    const ARpgGameMode* Mode = GetWorld()->GetAuthGameMode<ARpgGameMode>();
    if (!Mode || FVector::Dist2D(GetActorLocation(), Mode->MerchantPoint) > 160) return;
    if (Character.Gold < 3) { Message = TEXT("Not enough gold."); return; }
    if (!RpgRules::PlaceItem(Character.Inventory, { TEXT("Tonic"), 1, 2 }))
    { Message = TEXT("Inventory is full."); return; }
    Character.Gold -= 3;
    Message = TEXT("Purchased a tonic.");
}
void ARpgPawn::RepairItem()
{
    const ARpgGameMode* Mode = GetWorld()->GetAuthGameMode<ARpgGameMode>();
    if (!Mode || FVector::Dist2D(GetActorLocation(), Mode->MerchantPoint) > 160 ||
        !Character.Inventory.IsValidIndex(SelectedItem)) return;
    if (Character.Gold < 2) { Message = TEXT("Not enough gold."); return; }
    FRpgItem& Item = Character.Inventory[SelectedItem];
    if (Item.Durability >= 10) { Message = TEXT("Selected item is in good condition."); return; }
    Item.Durability = 10;
    Character.Gold -= 2;
    Message = TEXT("Selected item repaired.");
}
void ARpgPawn::SelectItem()
{
    if (!Character.Inventory.Num()) return;
    SelectedItem = (SelectedItem + 1) % Character.Inventory.Num();
    Message = TEXT("Selected: ") + Character.Inventory[SelectedItem].Name;
}
void ARpgPawn::MoveSelected(int32 X, int32 Y)
{
    if (!Character.Inventory.IsValidIndex(SelectedItem)) return;
    const FRpgItem& Item = Character.Inventory[SelectedItem];
    if (!RpgRules::MoveItem(Character.Inventory, SelectedItem, Item.X + X, Item.Y + Y, false))
        Message = TEXT("That placement is blocked.");
}
void ARpgPawn::RotateItem()
{
    if (!Character.Inventory.IsValidIndex(SelectedItem)) return;
    const FRpgItem& Item = Character.Inventory[SelectedItem];
    if (!RpgRules::MoveItem(Character.Inventory, SelectedItem, Item.X, Item.Y, true))
        Message = TEXT("There is no room to rotate.");
}
void ARpgPawn::EquipItem()
{
    if (!Character.Inventory.IsValidIndex(SelectedItem)) return;
    FRpgItem& Item = Character.Inventory[SelectedItem];
    if (Item.Name == TEXT("Tonic"))
    {
        Character.Health = FMath::Min(12 + RpgRules::Modifier(Character.Attributes.Constitution) + 4 * (Character.Level - 1), Character.Health + 4);
        Character.Inventory.RemoveAt(SelectedItem);
        SelectedItem = 0;
        Message = TEXT("Tonic consumed.");
        return;
    }
    if (Item.Name != TEXT("Practice blade")) { Message = TEXT("This item cannot be equipped."); return; }
    Item.bEquipped = !Item.bEquipped;
    Message = Item.bEquipped ? TEXT("Blade equipped.") : TEXT("Blade unequipped.");
}
void ARpgPawn::DropItem()
{
    if (!Character.Inventory.IsValidIndex(SelectedItem)) return;
    Character.Inventory.RemoveAt(SelectedItem);
    SelectedItem = 0;
    Message = TEXT("Item discarded.");
}
void ARpgPawn::Rest()
{
    const ARpgGameMode* Mode = GetWorld()->GetAuthGameMode<ARpgGameMode>();
    if (!Mode || FVector::Dist2D(GetActorLocation(), Mode->NpcPoint) > 160) return;
    Character.Health = 12 + RpgRules::Modifier(Character.Attributes.Constitution) + 4 * (Character.Level - 1);
    Character.bAbilityUsed = false;
    Needs = 0;
    NeedsTime = 0;
    Message = TEXT("Rested. Health, ability and needs restored.");
}
void ARpgPawn::ToggleSurvival()
{
    bSurvival = !bSurvival;
    Needs = 0;
    NeedsTime = 0;
    Message = bSurvival ? TEXT("Survival needs enabled.") : TEXT("Survival needs disabled.");
}

void ARpgPawn::NewWorld()
{
    ARpgGameMode* Mode = GetWorld()->GetAuthGameMode<ARpgGameMode>();
    if (!Mode) return;
    Mode->Regenerate();
    SetActorLocation(Mode->StartPoint());
    bMovingToDestination = false;
    bDialogueOpen = false;
    bDialogueResolved = false;
    bEncounterDefeated = false;
    DefeatedEncounters.Empty();
    Message = TEXT("A new world has been generated. Your character is retained.");
}

ARpgController::ARpgController()
{
    bShowMouseCursor = true;
    DefaultMouseCursor = EMouseCursor::Default;
}

void ARpgController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    ARpgPawn* P = Cast<ARpgPawn>(GetPawn());
    if (!P) return;
    if (WasInputKeyJustPressed(EKeys::LeftMouseButton) && !P->bDialogueOpen)
    {
        FVector Origin, Direction;
        if (DeprojectMousePositionToWorld(Origin, Direction) && FMath::Abs(Direction.Z) > KINDA_SMALL_NUMBER)
        {
            const double Distance = (55.0 - Origin.Z) / Direction.Z;
            if (Distance > 0) P->SetDestination(Origin + Direction * Distance);
        }
    }
    const FKey Keys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four,
        EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight };
    for (int32 I = 0; I < 8; ++I)
    {
        if (!WasInputKeyJustPressed(Keys[I])) continue;
        if (P->bDialogueOpen) P->ChooseDialogue(I + 1);
        else P->SelectAncestry(I);
    }
    if (WasInputKeyJustPressed(EKeys::Left)) P->MoveSelected(-1, 0);
    if (WasInputKeyJustPressed(EKeys::Right)) P->MoveSelected(1, 0);
    if (WasInputKeyJustPressed(EKeys::Up)) P->MoveSelected(0, -1);
    if (WasInputKeyJustPressed(EKeys::Down)) P->MoveSelected(0, 1);
}

ARpgGameMode::ARpgGameMode()
{
    DefaultPawnClass = ARpgPawn::StaticClass();
    PlayerControllerClass = ARpgController::StaticClass();
    HUDClass = ARpgHud::StaticClass();
}

void ARpgGameMode::BeginPlay()
{
    Super::BeginPlay();
    Regenerate();
}

FVector ARpgGameMode::StartPoint() const { return FVector(-1100, -1100, 55); }

void ARpgGameMode::RestartPlayer(AController* NewPlayer)
{
    if (!NewPlayer || NewPlayer->GetPawn()) return;
    FActorSpawnParameters Params;
    Params.Owner = NewPlayer;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    APawn* P = GetWorld()->SpawnActor<APawn>(DefaultPawnClass, StartPoint(), FRotator::ZeroRotator, Params);
    if (P) NewPlayer->Possess(P);
}

void ARpgGameMode::AddShape(const TCHAR* Asset, FVector Position, FVector Scale, FRotator Rotation)
{
    UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, Asset);
    if (!Shape) return;
    AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Position, Rotation);
    if (!Actor) return;
    Actor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
    Actor->GetStaticMeshComponent()->SetStaticMesh(Shape);
    Actor->SetActorEnableCollision(false);
    Actor->SetActorScale3D(Scale);
    Shapes.Add(Actor);
}

void ARpgGameMode::Regenerate()
{
    for (const TWeakObjectPtr<AActor>& Shape : Shapes)
        if (Shape.IsValid()) Shape->Destroy();
    Shapes.Empty();
    Encounters.Empty();
    Seed = FMath::Rand();
    Regions = RpgRules::GenerateRegions(Seed);
    BuildWorld();
}

void ARpgGameMode::BuildWorld()
{
    const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
    const TCHAR* Cone = TEXT("/Engine/BasicShapes/Cone.Cone");
    const TCHAR* Cylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
    const TCHAR* Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
    FRandomStream Random(Seed);
    for (int32 RegionIndex = 0; RegionIndex < Regions.Num(); ++RegionIndex)
    {
        const FRpgRegion& Region = Regions[RegionIndex];
        const FVector Center(Region.Center.X, Region.Center.Y, 0);
        AddShape(Cube, Center - FVector(0, 0, 55), FVector(22, 22, 1));
        AddShape(Cube, Center + FVector(0, 0, -3), FVector(21.8, 1.6, 0.08));
        for (int32 I = 0; I < 24; ++I)
        {
            const double X = Random.FRandRange(-1000, 1000);
            const double Y = Random.FRandRange(180, 1000) * (Random.RandRange(0, 1) ? 1 : -1);
            const FVector At = Center + FVector(X, Y, 0);
            if (Region.Biome == ERpgBiome::Forest || (Region.Biome == ERpgBiome::Grassland && I % 3 == 0))
            {
                AddShape(Cylinder, At + FVector(0, 0, 38), FVector(0.25, 0.25, 0.8));
                AddShape(Cone, At + FVector(0, 0, 115), FVector(0.95, 0.95, 1.5));
            }
            else if (Region.Biome == ERpgBiome::Highlands && I % 2 == 0)
                AddShape(Sphere, At + FVector(0, 0, 20), FVector(1.2, 1.0, 0.8));
        }
        AddShape(Cube, Center + FVector(-650, 320, 70), FVector(1.7, 1.7, 1.4));
        AddShape(Cone, Center + FVector(-650, 320, 175), FVector(2.1, 2.1, 0.9));
        const FVector Point = RegionIndex == 0 ? StartPoint() + FVector(750, 0, 0) :
            Center + FVector(500, Region.Biome == ERpgBiome::Forest ? 400 : 0, 55);
        const FString Name = RegionIndex == 0 ? TEXT("Road bandit") :
            Region.Biome == ERpgBiome::Forest ? TEXT("Wolf pack") :
            Region.Biome == ERpgBiome::Highlands ? TEXT("Highland raider") : TEXT("Wild boar");
        Encounters.Add({ Point, Name, 10 + Region.Danger * 2, RegionIndex });
        AddShape(Cone, FVector(Point.X, Point.Y, 65), FVector(0.8, 0.8, 1.3));
    }
    NpcPoint = StartPoint() + FVector(350, 0, 0);
    MerchantPoint = StartPoint() + FVector(350, 220, 0);
    EncounterPoint = StartPoint() + FVector(750, 0, 0);
    AddShape(Cylinder, FVector(NpcPoint.X, NpcPoint.Y, 55), FVector(0.45, 0.45, 1.1));
    AddShape(Sphere, FVector(NpcPoint.X, NpcPoint.Y, 125), FVector(0.45));
    AddShape(Cube, FVector(MerchantPoint.X, MerchantPoint.Y, 50), FVector(0.9, 0.9, 1));
}

void ARpgHud::DrawHUD()
{
    Super::DrawHUD();
    const ARpgPawn* P = Cast<ARpgPawn>(GetOwningPawn());
    const ARpgGameMode* Mode = GetWorld()->GetAuthGameMode<ARpgGameMode>();
    if (!P || !Mode) return;
    const FLinearColor White = FLinearColor::White;
    DrawRect(FLinearColor(0.025, 0.035, 0.05, 0.85), 12, 12, 780, 260);
    auto Line = [this, White](const FString& Text, float Y)
    {
        DrawText(Text, White, 24, Y, nullptr, 1.05f);
    };
    const FRpgCharacter& C = P->Character;
    Line(FString::Printf(TEXT("Procedural RPG   |   Seed %d"), Mode->Seed), 22);
    Line(FString::Printf(TEXT("%s %s   Lv %d   HP %d   XP %d   Gold %d   Rep %d"),
        *RpgRules::AncestryName(C.Ancestry), *RpgRules::ClassName(C.Class), C.Level, C.Health, C.XP, C.Gold, C.Reputation), 48);
    Line(FString::Printf(TEXT("STR %d  DEX %d  CON %d  INT %d  WIS %d  CHA %d"),
        C.Attributes.Strength, C.Attributes.Dexterity, C.Attributes.Constitution,
        C.Attributes.Intelligence, C.Attributes.Wisdom, C.Attributes.Charisma), 72);
    Line(TEXT("WASD / click move   E speak   Space attack   Q ability   N world"), 96);
    Line(TEXT("Before action: 1-8 ancestry, C class, R random"), 120);
    Line(TEXT("1 Human  2 Orc  3 Goblin  4 Elf  5 Dwarf  6 Undead  7 Fey  8 Beastfolk"), 144);
    Line(P->Message, 170);
    const int32 RegionIndex = (P->GetActorLocation().X >= 0 ? 1 : 0) + (P->GetActorLocation().Y >= 0 ? 2 : 0);
    if (Mode->Regions.IsValidIndex(RegionIndex))
    {
        const FRpgRegion& R = Mode->Regions[RegionIndex];
        Line(FString::Printf(TEXT("%s | %s | Danger %d"), *R.Settlement, *R.Faction, R.Danger), 194);
    }
    if (Mode->Regions.IsValidIndex(RegionIndex))
    {
        const int32* Rep = C.FactionReputation.Find(Mode->Regions[RegionIndex].Faction);
        Line(FString::Printf(TEXT("Local reputation %d   |   Survival %s, needs %d"), Rep ? *Rep : 0, P->bSurvival ? TEXT("on") : TEXT("off"), P->Needs), 216);
    }
    for (int32 I = 0; I < Mode->Encounters.Num(); ++I)
        if (!P->DefeatedEncounters.Contains(I) && FVector::Dist2D(P->GetActorLocation(), Mode->Encounters[I].Point) < 220)
        { Line(Mode->Encounters[I].Name + TEXT(" nearby. Space to attack."), 240); break; }
    DrawRect(FLinearColor(0.025, 0.035, 0.05, 0.85), 12, 280, 500, 180);
    DrawText(TEXT("Inventory 6 x 4"), White, 24, 286);
    for (int32 Y = 0; Y < 4; ++Y)
        for (int32 X = 0; X < 6; ++X)
            DrawRect(FLinearColor(0.18, 0.21, 0.25, 1), 24 + X * 27, 312 + Y * 27, 25, 25);
    for (int32 I = 0; I < C.Inventory.Num(); ++I)
    {
        const FRpgItem& Item = C.Inventory[I];
        DrawRect(I == P->SelectedItem ? FLinearColor(0.65, 0.43, 0.12, 1) : FLinearColor(0.26, 0.48, 0.42, 1),
            24 + Item.X * 27, 312 + Item.Y * 27, Item.Width * 27 - 2, Item.Height * 27 - 2);
        DrawText(FString::Printf(TEXT("%s %s [%d]"), *Item.Name, Item.bEquipped ? TEXT("(equipped)") : TEXT(""), Item.Durability),
            White, 195, 310 + I * 19, nullptr, 0.8f);
    }
    DrawText(TEXT("I select  Arrows move  V rotate  G use/equip  X discard"), White, 24, 428, nullptr, 0.8f);
    DrawText(TEXT("B buy  T repair at merchant  Z rest at warden  H survival"), White, 24, 444, nullptr, 0.8f);
}
