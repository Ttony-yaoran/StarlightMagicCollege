#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
// Do not let the engine periodically inject synthetic mouse movement.
// Process local only. Leave the user's display and power settings alone.
class FStarlightModule final : public FDefaultGameModuleImpl
{
public:
 virtual void StartupModule() override
 {
  FDefaultGameModuleImpl::StartupModule();
#if PLATFORM_WINDOWS
  if(!IsRunningCommandlet() && !FParse::Param(FCommandLine::Get(),TEXT("EngineInhibitor")))
  {
   FPlatformMisc::SetEnvironmentVar(TEXT("UE-DisallowScreenSaverInhibitor"),TEXT("1"));
   UE_LOG(LogTemp,Display,TEXT("Starlight: periodic synthetic input disabled in this game process"));
  }
#endif
 }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FStarlightModule,Starlight,"Starlight");
