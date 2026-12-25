#include "AstralMode.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Engine/World.h"
#include "AudioMixerDevice.h"
#include "AudioMixerPlatformNonRealtime.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Optional self-contained run for the review reel. Uses the game viewport, main submix
// and normal constrained player movement; never reads any other application or monitor.
void AAstralWalker::RecordRoute(float D,FVector2D& Stick)
{
 struct FLeg{double X,Y;float Pan,Tilt,Hold;int Action;};
 static const FLeg East[]={
 {-1,0,0,8,1.15,-1},{6.9,0,0,12,.12,-1},{10.2,0,28,56,1.35,-1},
 {12.25,0,19,1,.1,-1},{16.4,.12,4,6,0,-1},{20,0,-22,3,.18,-1},
 {24,-.06,-90,10,.82,-1},{24,-1.46,-90,6,1.06,0},{24,-5.55,-90,11,1.05,-1},
 {25.02,-9.48,-90,-15,1.65,5},{22.99,-9.46,-90,-20,1.6,6},
 {23.3,-8.3,-49,19,.66,-1},{27.98,-8,0,6,.95,1},{32.5,-8,-22,5,.14,-1},
 {34.5,-7.9,-49,-1,1.4,-1},{36.03,-8.13,-50,-18,1.33,-1},{36,-6.23,90,4,.5,-1},
 {36,-4.87,90,0,1.12,2},{36,-.04,130,7,.5,-1},{30,0,180,6,.16,-1},
 {25,0,-154,9,1.07,14},{22.6,0,-180,9,0,-1},{7.65,0,-180,5,.1,-1},
 {0,0,114,9,.5,-1},{0,3.72,90,6,1.17,3},{0,11.62,90,4,.25,-1},
 {0,18.87,91,7,.35,-1},{0,21.35,-89,30,2.42,-1},{0,21.35,-89,30,2.04,14}
 };
 static const FLeg StarPaw[]={
 {-1,0,0,11,1.75,-1},{5.85,0,6,20,.52,-1},{9.63,0,28,58,1.66,-1},
 {11.81,0,33,3,.16,-1},{15.72,.12,32,-7,.55,-1},{20,0,-22,3,.18,-1},
 {24,-.06,-90,9,.96,-1},{24,-1.46,-90,2,1.21,0},{24,-4.81,-90,9,1.45,-1},
 {24,-5.83,-90,30,1.48,-1},{24,-7.64,-90,3,1.08,-1},{25.02,-9.48,-90,-18,1.77,5},
 {22.94,-9.47,-90,-23,1.61,6},{24,-9.46,-90,-8,1.34,-1},{24,-9.46,-90,-7,1.51,18},
 {23.51,-8,-180,19,.63,-1},{20,-8,-180,9,1.14,4},{17.32,-8,-178,7,1.25,-1},
 {15.45,-8,-131,18,1.25,-1},{14.41,-8,-178,7,.63,-1},{13.08,-8,-180,-25,1.55,16},
 {13.48,-7.63,134,2,.62,-1},{14.96,-5.26,90,-16,1.51,17},{15.57,-7.8,-51,27,1.13,-1},
 {16.29,-8,-12,9,.73,-1},{20.19,-8,0,4,.3,-1},{21.45,-8,-39,8,1.26,-1},
 {24,-8,-90,4,1.4,-1},{24,-8,-90,13,2.06,14},{24,-8,-90,9,1.79,14},
 {27.98,-8,0,6,1.23,1},{32.5,-8,-22,5,.19,-1},{34.5,-7.9,-49,-1,1.21,-1},
 {36.03,-8.13,-50,-18,1.02,-1},{37.62,-8.81,-84,-34,1.43,-1},{36,-6.23,90,4,.76,-1},
 {36,-4.87,90,0,1.12,2},{36,-.04,130,7,.49,-1},{30,0,180,6,.16,-1},
 {24,0,-136,9,.93,-1},{20,0,-180,9,0,-1},{7.65,0,-180,5,.1,-1},
 {0,0,114,9,.5,-1},{0,3.72,90,6,1.17,3},{0,11.62,90,4,.25,-1},
 {0,18.87,91,7,.35,-1},{0,26.35,-89,30,2.42,-1},{0,26.35,-89,30,2.04,14}
 };
 static const FLeg North[]={
 {-1,0,177,12,1.72,-1},{-4.05,0,180,6,1.2,8},{0,0,-92,12,.47,-1},{0,-7.47,-90,17,.39,-1},
 {-1.76,-7.47,-90,18,.26,-1},{-1.76,-14.36,-81,34,.81,-1},{1.76,-14.36,68,27,.48,-1},
 {1.76,-7.47,93,19,.22,-1},{-1.76,-7.47,-69,25,.65,-1},{-1.76,-14.36,-89,20,.61,-1},
 {1.76,-14.36,65,22,.65,-1},{1.76,-7.47,93,17,.2,-1},{.18,-7.37,88,6,.18,-1},
 {.18,-3.70,157,12,1.05,-1},{-5.24,-3.70,181,9,.71,-1},{-8.04,-3.70,171,17,.78,-1},
 {-14.27,-3.70,222,8,1.45,-1},{-14.27,-3.70,36,24,1.61,-1},
 {-8.04,-3.70,48,3,.18,-1},{-8.04,-.51,145,5,.37,-1},
 {-10.60,-.51,90,14,1.45,-1},{-10.60,-.51,90,-11,.75,33},
 {-8.04,-.51,-79,12,.19,-1},{-8.04,-3.70,6,8,.18,-1},{.18,-3.70,73,17,.78,-1},
 {2.09,-3.19,92,-27,1.31,13},{3.97,-3.13,44,22,.21,-1},{3.99,1.29,151,15,.86,-1},
 {.01,2.47,179,1,.15,-1},{-3.08,2.47,176,-21,.58,9},
 {-3.14,2.47,0,13,1.32,-1},{-.21,2.47,-84,8,1.12,-1},{-.21,2.47,-106,13,1.56,-1},
 {-.54,-3.94,-123,16,.24,-1},{-.75,-6.78,-148,11,2.06,-1},
 {-.75,-6.78,-148,36,1.88,-1},{-.75,-6.78,-148,11,2.55,14},
 {-.75,-6.78,-34,8,1.38,-1},{.51,-1.73,-29,6,.39,-1},
 {2.32,-.04,-41,19,1.8,-1},{2.32,-.04,-41,19,2.23,10},{2.32,-.04,-41,19,.23,10},
 {6.36,2.36,25,-17,.33,-1},{6.36,2.36,91,-23,1.26,11},{1.1,1.19,-135,11,.34,-1},
 {-.84,-1.22,-152,19,.26,-1},{-2.12,-2.12,-160,26,3.43,12},{-.72,-.92,-135,18,1.56,-1}
 };
 static const FLeg Visit[]={
 {-1,0,0,10,1.35,-1},{6.9,0,0,14,.4,-1},{14.83,0,63,16,2.2,-1},
 {20.2,0,-20,5,.74,-1},{24,-.05,-90,14,1.4,-1},{24,-1.42,-90,8,1.15,0},
 {24,-5.6,-90,15,1.5,-1},{25.08,-9.48,-90,-17,1.53,5},{22.94,-9.47,-90,-23,1.7,6},
 {24,-9.46,-90,-5,2.43,-1},{24,-9.46,-90,-5,1.3,18},{23.51,-8,-180,19,1.38,-1},
 {20,-8,-180,9,1.4,4},{17.32,-8,-179,8,2.36,-1},{15.45,-8,-131,20,2.02,-1},
 {15.26,-8,-156,48,2.52,-1},{14.41,-8,-178,7,1.5,-1},{13.08,-8,-180,-25,2.96,16},
 {13.48,-7.63,134,2,1.58,-1},{14.96,-5.26,90,-16,2.72,17},
 {14.94,-5.56,92,20,1.5,-1},{15.57,-7.8,-156,9,2.86,14},{16.25,-8,-119,16,1.42,-1},
 {16.29,-8,-12,9,1.96,-1},{20.19,-8,0,4,.75,-1},{23.78,-8,-91,6,1.8,-1},
 {24,-5.04,88,12,1.23,-1},{24,0,174,7,1.8,-1},{17,0,185,9,1.69,-1}
 };
 static const FLeg Healing[]={
 {-1,0,91,11,1.32,-1},{0,3.75,90,7,1.22,3},{0,13,72,1,.21,-1},{0,21,5,10,.26,-1},
 {2,29,-94,26,1.16,-1},{9,36,46,3,.27,-1},{16,43.5,89,6,.68,-1},{16,52,85,9,.25,-1},
 {16,57,30,9,.5,-1},{25.8,62.03,24,25,.21,-1},{35.58,67.05,30,8,.36,-1},
 {46.25,72.52,72,23,.95,-1},{52.48,75.72,19,3,.12,-1},{66.7,83.04,26,10,.08,-1},
 {76.5,88.04,28,14,.73,-1},{81.86,90.8,26,10,1.05,-1},{85.85,92.83,26,9,1.25,-1},
 {87.4,93.63,28,-23,3.48,19},{87.41,93.63,26,-13,1.12,20},{88.17,90.56,55,13,.71,-1},
 {92,89.3,87,27,.5,-1},{95.35,90.19,119,8,.5,-1},{97.84,92.56,149,3,.46,-1},
 {98.71,96,177,11,1.29,14},{97.81,99.35,206,12,.22,-1},{95.35,101.82,227,7,.23,-1},
 {92,102.73,254,6,1.02,-1},{88.65,101.82,-111,15,.24,-1},{86.19,99.35,-44,15,.32,-1},
 {85.26,96,-22,11,.4,-1},{85.94,92.87,-142,12,1.45,-1},{80.84,90.27,-153,8,1.22,-1},
 {72.06,85.73,-151,8,1.87,-1}
 };
 static const FLeg Supper[]={
 {-1,0,188,9,1.25,-1},{-3.92,-3.5,180,5,1.26,21},{-8.54,-3.5,174,16,1.06,-1},
 {-11.82,-1.72,135,8,1.17,-1},{-14.5,-.47,95,5,1.36,-1},{-17.78,0,183,4,.89,-1},
 {-21.26,-.31,218,15,1.26,-1},{-23.07,-.793,269,-28,1.85,22},
 {-27.04,-.49,224,11,.58,-1},{-31.49,-.34,271,9,1.18,-1},
 {-31.5,-5.56,268,48,1.66,-1},{-31.5,-8.96,297,9,.73,-1},
 {-29.05,-8.98,270,-32,2.11,23},{-31.5,-8.96,215,9,.24,-1},{-38.45,-8.95,188,18,.61,-1},
 {-41.29,-9.28,184,-11,3.86,26},{-41.36,-9.31,179,-22,1.24,27},
 {-41.04,-13.57,326,6,.6,-1},{-40.01,-16.31,24,-7,1.93,24},
 {-41.03,-18.37,21,12,.83,14},{-36.41,-18.54,29,13,1.36,-1},
 {-31.6,-18.41,270,12,1.67,25},{-31.49,-18.57,258,-13,1.27,-1},
 {-31.5,-15.82,164,26,1.13,-1},{-31.5,-12.14,98,11,1.92,-1},{-31.49,-6.81,76,19,1.74,-1}
 };
 const FLeg* Route=PawFilm?StarPaw:WestFilm?Supper:GardenFilm?Healing:ClerkFilm?Visit:AscentFilm?North:East;
 const int Count=PawFilm?int(UE_ARRAY_COUNT(StarPaw)):WestFilm?int(UE_ARRAY_COUNT(Supper)):GardenFilm?int(UE_ARRAY_COUNT(Healing)):ClerkFilm?int(UE_ARRAY_COUNT(Visit)):AscentFilm?int(UE_ARRAY_COUNT(North)):int(UE_ARRAY_COUNT(East));
 Stick=FVector2D::ZeroVector;
 if(Elapsed<4)return;
 if(EndRecord>0){if(Elapsed>EndRecord)FGenericPlatformMisc::RequestExit(false);return;}
 const double Now=FPlatformTime::Seconds();
 if(PawProof){
  if(Started<=0)Started=Now;
  if(Point>=Count||Now-Started>89){
   UE_LOG(LogTemp,Display,TEXT("REHEARSAL ended at leg %d / %d duration %.2f"),Point,Count,Now-Started);
   FGenericPlatformMisc::RequestExit(false);return;
  }
 }else{
 // Offline mixer otherwise advances at a constant startup delta, even on variable frame rates.
 auto* Device=static_cast<Audio::FMixerDevice*>(GetWorld()->GetAudioDeviceRaw());
 auto* Platform=Device?Device->GetAudioMixerPlatform():nullptr;
 auto* Offline=Platform&&Platform->GetPlatformApi()==TEXT("NonRealtime")
   ?static_cast<Audio::FMixerPlatformNonRealtime*>(Platform):nullptr;
 if(!Reel){
  Reel.Reset(IFileManager::Get().CreateFileWriter(*(ShotFolder/TEXT("walk.bgra"))));
  if(!Reel){FGenericPlatformMisc::RequestExit(false);return;}
  if(Offline)Offline->SetRenderOnRequestOnly(true);
  UAudioMixerBlueprintLibrary::StartRecordingOutput(this,90);
  LastFrame=Started=Now;
  UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,[this](int X,int Y,const TArray<FColor>& Pixels)
  {
   if(!Reel||Pixels.Num()!=X*Y)return;
   Reel->Serialize(const_cast<FColor*>(Pixels.GetData()),Pixels.Num()*4);
   Stamps+=FString::Printf(TEXT("%.6f\n"),FPlatformTime::Seconds()-Started);
  });
 }
 if(Offline&&Now>LastFrame)Offline->RenderAudio(Now-LastFrame);
 LastFrame=Now;
 if(Now-Started>=NextFrame&&Point<Count&&Now-Started<89){
  FScreenshotRequest::RequestScreenshot(false);
  NextFrame=FMath::Max(Now-Started,NextFrame+1./25);
 }
 if(Point>=Count||Now-Started>89){
  UGameViewportClient::OnScreenshotCaptured().RemoveAll(this);
  Reel->Close();Reel.Reset();
  FFileHelper::SaveStringToFile(Stamps,*(ShotFolder/TEXT("stamps.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("courtyard"),ShotFolder);
  if(Offline)Offline->SetRenderOnRequestOnly(false);
  UE_LOG(LogTemp,Display,TEXT("REEL ended at leg %d / %d duration %.2f"),Point,Count,Now-Started);
  EndRecord=Elapsed+3;
  return;
 }
 }
 if(InLesson){AutoPractice();return;}
 if(Moving){
  Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),FRotator(LiftTime>5.5f?7:34,181+LiftTime*21.7,0),D,3.2f));
  return;
 }
 const auto& L=Route[Point];
 auto P=GetActorLocation()*.01;
 FVector To(L.X-P.X,L.Y-P.Y,0);
 FRotator ViewRot=FMath::RInterpTo(Controller->GetControlRotation(),FRotator(L.Tilt,L.Pan,0),D,2.9f);
 Controller->SetControlRotation(ViewRot);
 if(ShotClock>0){ShotClock-=D;if(ShotClock<=0)Point++;return;}
 if(To.Size()<.16){
  if(L.Action==14)SetNight(!Night);
  else if(L.Action>=0 && L.Action==Choice)Handle(Choice);
  UE_LOG(LogTemp,Display,TEXT("REEL at leg %d action %d available %d"),Point,L.Action,Choice);
  ShotClock=L.Hold*(AscentFilm?.57f:PawFilm?.68f:1.f);if(ShotClock<=0)Point++;return;
 }
 auto Local=FRotator(0,-ViewRot.Yaw,0).RotateVector(To.GetSafeNormal());
 Stick=FVector2D(Local.X,Local.Y)*FMath::Min(1.,To.Size()*1.93);
}
