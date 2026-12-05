using UnrealBuildTool;
public class TidePost : ModuleRules {
    public TidePost(ReadOnlyTargetRules Target) : base(Target) {
        if (Target.Platform == UnrealTargetPlatform.Win64) {
            RuntimeDependencies.Add("$(ProjectDir)/Binaries/Win64/WreckVoice.exe", "$(ProjectDir)/Tools/WreckVoice.exe");
        }
        if (Target.Platform == UnrealTargetPlatform.Android) {
            AdditionalPropertiesForReceipt.Add("AndroidPlugin", System.IO.Path.Combine(ModuleDirectory, "../../Build/Android/TidePost_UPL.xml"));
        }
        PrivateDependencyModuleNames.Add("Json");
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new [] { "Core","CoreUObject","Engine","InputCore","HeadMountedDisplay","XRBase","UMG","Slate","SlateCore","ImageWrapper","RenderCore","EnhancedInput","MovieScene","LevelSequence","CinematicCamera" });
    }
}
