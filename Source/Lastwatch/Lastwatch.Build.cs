using UnrealBuildTool;

public class Lastwatch : ModuleRules
{
    public Lastwatch(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Use the same floating point contract in the game and editor. The
        // simulation rejects non-finite input and round-trips bounded timers.
        FPSemantics = FPSemanticsMode.Precise;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        // The four user-approved stereo masters are read through the UE
        // platform file API. Never stage an entire user music directory.
        foreach (var cue in new[] { "Journey", "Village", "Relic", "Combat" })
            RuntimeDependencies.Add("$(ProjectDir)/Content/Music/" + cue + ".wav", StagedFileType.UFS);
        RuntimeDependencies.Add("$(ProjectDir)/Content/Sounds/MercyField.wav", StagedFileType.UFS);
        PrivateDependencyModuleNames.AddRange(new[] { "ProceduralMeshComponent", "ApplicationCore", "OnlineSubsystem", "CoreOnline", "SlateCore", "RHI", "RenderCore" });
        if (target.bBuildEditor)
            PrivateDependencyModuleNames.AddRange(new[] { "MeshDescription", "StaticMeshDescription", "AssetRegistry",
                "SkeletalMeshDescription", "SkeletalMeshUtilitiesCommon", "AnimationCore" });
        if (target.Platform == UnrealTargetPlatform.Win64)
            PrivateDependencyModuleNames.AddRange(new[] { "Sockets", "SteamSockets", "Steamworks" });
    }
}
