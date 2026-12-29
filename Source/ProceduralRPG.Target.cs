using UnrealBuildTool;
using System.Collections.Generic;

public class ProceduralRPGTarget : TargetRules
{
    public ProceduralRPGTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("ProceduralRPG");
    }
}
