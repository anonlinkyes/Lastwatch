using UnrealBuildTool;

public class LastwatchEditorTarget : TargetRules
{
    public LastwatchEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Lastwatch");
    }
}
