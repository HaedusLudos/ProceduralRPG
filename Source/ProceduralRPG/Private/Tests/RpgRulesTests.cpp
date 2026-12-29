#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "RpgRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRpgRulesTest, "ProceduralRPG.Rules.CharacterAndInventory",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRpgRulesTest::RunTest(const FString& Parameters)
{
    TestEqual(TEXT("Low attributes round down"), RpgRules::Modifier(9), -1);
    TestEqual(TEXT("Attribute modifier"), RpgRules::Modifier(14), 2);
    FRpgCharacter C;
    RpgRules::SetBuild(C, ERpgAncestry::Orc, ERpgClass::Warden);
    TestEqual(TEXT("Ancestry and class apply"), C.Attributes.Strength, 14);
    TestEqual(TEXT("Trained physical check"), RpgRules::CheckBonus(C, true), 4);
    TestEqual(TEXT("Starting items"), C.Inventory.Num(), 2);
    TestFalse(TEXT("Overlap rejected"), RpgRules::MoveItem(C.Inventory, 1, 0, 0, false));
    TestTrue(TEXT("Move to empty cells"), RpgRules::MoveItem(C.Inventory, 1, 3, 0, false));
    TestTrue(TEXT("Rotate in bounds"), RpgRules::MoveItem(C.Inventory, 1, 3, 0, true));
    TestFalse(TEXT("Out of bounds rejected"), RpgRules::MoveItem(C.Inventory, 1, 6, 0, false));
    TestTrue(TEXT("Level gained"), RpgRules::GrantXP(C, 100));
    TestEqual(TEXT("Level two"), C.Level, 2);
    TestEqual(TEXT("Remaining XP"), C.XP, 0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRpgWorldTest, "ProceduralRPG.World.SeededRegions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRpgWorldTest::RunTest(const FString& Parameters)
{
    const TArray<FRpgRegion> A = RpgRules::GenerateRegions(1234);
    const TArray<FRpgRegion> B = RpgRules::GenerateRegions(1234);
    TestEqual(TEXT("Region count"), A.Num(), 4);
    TestEqual(TEXT("Safe starting region"), A[0].Danger, 1);
    for (int32 I = 0; I < A.Num(); ++I)
    {
        TestEqual(TEXT("Deterministic settlement"), A[I].Settlement, B[I].Settlement);
        TestEqual(TEXT("Deterministic danger"), A[I].Danger, B[I].Danger);
        TestEqual(TEXT("Deterministic biome"), static_cast<int32>(A[I].Biome), static_cast<int32>(B[I].Biome));
        for (int32 Neighbor : A[I].Neighbors)
        {
            TestTrue(TEXT("Valid neighbor"), A.IsValidIndex(Neighbor));
            TestTrue(TEXT("Connection is reciprocal"), A[Neighbor].Neighbors.Contains(I));
        }
    }
    return true;
}

#endif
