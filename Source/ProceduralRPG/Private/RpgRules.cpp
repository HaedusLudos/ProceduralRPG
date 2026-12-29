#include "RpgRules.h"

int32 RpgRules::Modifier(int32 Attribute)
{
    return FMath::FloorToInt((Attribute - 10) / 2.0);
}

FString RpgRules::AncestryName(ERpgAncestry Ancestry)
{
    static const TCHAR* Names[] = { TEXT("Human"), TEXT("Orc"), TEXT("Goblin"), TEXT("Elf"),
        TEXT("Dwarf"), TEXT("Undead"), TEXT("Fey"), TEXT("Beastfolk") };
    return Names[FMath::Clamp(static_cast<int32>(Ancestry), 0, 7)];
}

FString RpgRules::ClassName(ERpgClass Class)
{
    static const TCHAR* Names[] = { TEXT("Warden"), TEXT("Scout"), TEXT("Scholar") };
    return Names[FMath::Clamp(static_cast<int32>(Class), 0, 2)];
}

void RpgRules::SetBuild(FRpgCharacter& C, ERpgAncestry Ancestry, ERpgClass Class)
{
    C = FRpgCharacter();
    C.Ancestry = Ancestry;
    C.Class = Class;
    switch (Ancestry)
    {
    case ERpgAncestry::Human: C.Attributes.Charisma += 2; break;
    case ERpgAncestry::Orc: C.Attributes.Strength += 2; break;
    case ERpgAncestry::Goblin: C.Attributes.Dexterity += 2; break;
    case ERpgAncestry::Elf: C.Attributes.Wisdom += 2; break;
    case ERpgAncestry::Dwarf: C.Attributes.Constitution += 2; break;
    case ERpgAncestry::Undead: C.Attributes.Constitution += 2; break;
    case ERpgAncestry::Fey: C.Attributes.Charisma += 2; break;
    case ERpgAncestry::Beastfolk: C.Attributes.Dexterity += 2; break;
    default: break;
    }
    switch (Class)
    {
    case ERpgClass::Warden: C.Attributes.Strength += 2; break;
    case ERpgClass::Scout: C.Attributes.Dexterity += 2; break;
    case ERpgClass::Scholar: C.Attributes.Intelligence += 2; break;
    default: break;
    }
    C.Health = 12 + Modifier(C.Attributes.Constitution);
    PlaceItem(C.Inventory, { TEXT("Trail ration"), 1, 1 });
    PlaceItem(C.Inventory, { TEXT("Practice blade"), 1, 3 });
    C.Inventory.Last().bEquipped = true;
    if (Class == ERpgClass::Scout) PlaceItem(C.Inventory, { TEXT("Trail kit"), 2, 2 });
    if (Class == ERpgClass::Scholar) PlaceItem(C.Inventory, { TEXT("Field journal"), 2, 2 });
}

int32 RpgRules::CheckBonus(const FRpgCharacter& C, bool bPhysical)
{
    const int32 Attribute = bPhysical ? (C.Class == ERpgClass::Scout ? C.Attributes.Dexterity : C.Attributes.Strength) :
        (C.Class == ERpgClass::Scholar ? C.Attributes.Intelligence : C.Attributes.Wisdom);
    const bool bTrained = bPhysical ? C.Class == ERpgClass::Warden : C.Class == ERpgClass::Scout || C.Class == ERpgClass::Scholar;
    return Modifier(Attribute) + (bTrained ? 2 + (C.Level - 1) / 4 : 0);
}

bool RpgRules::MoveItem(TArray<FRpgItem>& Inventory, int32 Index, int32 X, int32 Y, bool bRotate)
{
    if (!Inventory.IsValidIndex(Index)) return false;
    FRpgItem Candidate = Inventory[Index];
    if (bRotate) Swap(Candidate.Width, Candidate.Height);
    Candidate.X = X;
    Candidate.Y = Y;
    if (X < 0 || Y < 0 || X + Candidate.Width > 6 || Y + Candidate.Height > 4) return false;
    for (int32 I = 0; I < Inventory.Num(); ++I)
    {
        if (I == Index) continue;
        const FRpgItem& Other = Inventory[I];
        if (X < Other.X + Other.Width && X + Candidate.Width > Other.X &&
            Y < Other.Y + Other.Height && Y + Candidate.Height > Other.Y) return false;
    }
    Inventory[Index] = Candidate;
    return true;
}

bool RpgRules::PlaceItem(TArray<FRpgItem>& Inventory, FRpgItem Item, int32 Width, int32 Height)
{
    if (Item.Width < 1 || Item.Height < 1 || Item.Width > Width || Item.Height > Height) return false;
    for (int32 Y = 0; Y <= Height - Item.Height; ++Y)
    {
        for (int32 X = 0; X <= Width - Item.Width; ++X)
        {
            bool bFree = true;
            for (const FRpgItem& Existing : Inventory)
            {
                if (X < Existing.X + Existing.Width && X + Item.Width > Existing.X &&
                    Y < Existing.Y + Existing.Height && Y + Item.Height > Existing.Y)
                { bFree = false; break; }
            }
            if (bFree)
            {
                Item.X = X;
                Item.Y = Y;
                Inventory.Add(Item);
                return true;
            }
        }
    }
    return false;
}

bool RpgRules::GrantXP(FRpgCharacter& C, int32 Amount)
{
    C.XP += FMath::Max(0, Amount);
    bool bLeveled = false;
    while (C.XP >= C.Level * 100)
    {
        C.XP -= C.Level * 100;
        ++C.Level;
        C.Health += 4;
        bLeveled = true;
    }
    return bLeveled;
}

TArray<FRpgRegion> RpgRules::GenerateRegions(int32 Seed)
{
    FRandomStream Random(Seed);
    TArray<FRpgRegion> Regions;
    const TCHAR* Towns[] = { TEXT("Reedhaven"), TEXT("Ashford"), TEXT("Mosswatch"), TEXT("Stonebridge") };
    const TCHAR* Factions[] = { TEXT("River Compact"), TEXT("Cinder Council"), TEXT("Greenward Circle"), TEXT("Stone Assembly") };
    for (int32 I = 0; I < 4; ++I)
    {
        FRpgRegion R;
        R.Center = FVector2D((I % 2) * 2200 - 1100, (I / 2) * 2200 - 1100);
        R.Biome = I == 0 ? ERpgBiome::Grassland : static_cast<ERpgBiome>(Random.RandRange(0, 2));
        R.Danger = I == 0 ? 1 : Random.RandRange(2, 5);
        R.Settlement = Towns[(I + static_cast<uint32>(Seed) % 4) % 4];
        R.Faction = Factions[(I + static_cast<uint32>(Seed) % 4) % 4];
        R.Neighbors = { I ^ 1, I ^ 2 };
        Regions.Add(R);
    }
    return Regions;
}
