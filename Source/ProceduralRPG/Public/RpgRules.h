#pragma once

#include "CoreMinimal.h"

enum class ERpgAncestry : uint8 { Human, Orc, Goblin, Elf, Dwarf, Undead, Fey, Beastfolk, Count };
enum class ERpgClass : uint8 { Warden, Scout, Scholar, Count };
enum class ERpgBiome : uint8 { Grassland, Forest, Highlands };

struct FRpgAttributes
{
    int32 Strength = 10;
    int32 Dexterity = 10;
    int32 Constitution = 10;
    int32 Intelligence = 10;
    int32 Wisdom = 10;
    int32 Charisma = 10;
};

struct FRpgItem
{
    FString Name;
    int32 Width = 1;
    int32 Height = 1;
    int32 X = 0;
    int32 Y = 0;
    int32 Durability = 10;
    bool bEquipped = false;
};

struct FRpgRegion
{
    FVector2D Center;
    ERpgBiome Biome = ERpgBiome::Grassland;
    int32 Danger = 1;
    FString Settlement;
    FString Faction;
    TArray<int32> Neighbors;
};

struct FRpgCharacter
{
    ERpgAncestry Ancestry = ERpgAncestry::Human;
    ERpgClass Class = ERpgClass::Warden;
    FRpgAttributes Attributes;
    int32 Level = 1;
    int32 XP = 0;
    int32 Health = 12;
    int32 Gold = 10;
    int32 Reputation = 0;
    bool bAbilityUsed = false;
    int32 NextCheckBonus = 0;
    TMap<FString, int32> FactionReputation;
    TArray<FRpgItem> Inventory;
};

namespace RpgRules
{
    PROCEDURALRPG_API int32 Modifier(int32 Attribute);
    PROCEDURALRPG_API FString AncestryName(ERpgAncestry Ancestry);
    PROCEDURALRPG_API FString ClassName(ERpgClass Class);
    PROCEDURALRPG_API void SetBuild(FRpgCharacter& Character, ERpgAncestry Ancestry, ERpgClass Class);
    PROCEDURALRPG_API int32 CheckBonus(const FRpgCharacter& Character, bool bPhysical);
    PROCEDURALRPG_API bool PlaceItem(TArray<FRpgItem>& Inventory, FRpgItem Item, int32 Width = 6, int32 Height = 4);
    PROCEDURALRPG_API bool MoveItem(TArray<FRpgItem>& Inventory, int32 Index, int32 X, int32 Y, bool bRotate);
    PROCEDURALRPG_API bool GrantXP(FRpgCharacter& Character, int32 Amount);
    PROCEDURALRPG_API TArray<FRpgRegion> GenerateRegions(int32 Seed);
}
