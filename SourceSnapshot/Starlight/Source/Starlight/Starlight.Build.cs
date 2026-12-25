using UnrealBuildTool;
public class Starlight : ModuleRules
{
 public Starlight(ReadOnlyTargetRules Target) : base(Target)
 {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PrivateDependencyModuleNames.AddRange(new string[]{"ImageCore","ProceduralMeshComponent","AudioMixerCore","NonRealtimeAudioRenderer","SignalProcessing"});
  if(Target.Platform==UnrealTargetPlatform.Win64) DynamicallyLoadedModuleNames.Add("AudioMixerXAudio2");
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","RenderCore","RHI","SlateCore","Slate","AudioMixer"});
  if(Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new string[]{"UnrealEd","RawMesh","AssetRegistry","MeshDescription","StaticMeshDescription"});
 }
}
