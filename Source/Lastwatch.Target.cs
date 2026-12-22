using UnrealBuildTool;

public class LastwatchTarget : TargetRules
{
    public LastwatchTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Lastwatch");
    }
}
