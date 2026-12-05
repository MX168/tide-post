using UnrealBuildTool;
public class TidePostEditorTarget : TargetRules {
    public TidePostEditorTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("TidePost");
    }
}
