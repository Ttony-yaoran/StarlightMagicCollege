using UnrealBuildTool;
public class StarlightEditorTarget : TargetRules
{
 public StarlightEditorTarget(TargetInfo Target) : base(Target)
 {
  Type = TargetType.Editor;
  DefaultBuildSettings = BuildSettingsVersion.V8;
  IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
  ExtraModuleNames.Add("Starlight");
 }
}
