#include "AstralMode.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "AudioMixerBlueprintLibrary.h"
#include "AudioMixerDevice.h"
#include "AudioMixerPlatformNonRealtime.h"
#include "ImageUtils.h"
#include "ImageCore.h"

// Optional QA modes only. Every traversal begins at PlayerStart. Only the fixed camera survey uses Warp.
static bool FieldInput(TArray<FString>& Rows,const FString& Folder,const FString& File)
{
 if(FFileHelper::LoadFileToStringArray(Rows,*(Folder/File))&&Rows.Num())return true;
 return FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectContentDir()/TEXT("WalkData")/File))&&Rows.Num();
}

// FieldRoute=32 only. Run32.py supplies normal path points and two negative
// aim cues. They never open a door, change a transform, or give access rights.
// FieldRoute is a one-controller QA session. Collect POD in memory and emit
// its observations only after the last interval has been sampled.
namespace AsterFlowRush32
{
struct FFrame
{
 int32 Leg;
 float SimMs, X, Y, FeetZ, Speed, Heading, Turn, Requested;
};
struct FRun
{
 TArray<FFrame> Samples;
 FVector PreviousPosition=FVector::ZeroVector;
 double PreviousYaw=0., Remaining=0., Issued=0., Travel=0., PeakSpeed=0., TurnObserved=0.;
 int32 PreviousLeg=0, StartedAt=-1, Revolutions=0;
 float PreviousDelta=0.f;
 bool Invalid=false;

 void Begin()
 {
  Samples.Reset(24000);
  Remaining=Issued=Travel=PeakSpeed=TurnObserved=0.;
  StartedAt=-1;
  Revolutions=0;
  PreviousDelta=0.f;
  Invalid=false;
 }

 void Observe(AAstralWalker& Pawn,int32 Leg,float Delta,bool HasInterval)
 {
  const FVector At=Pawn.GetActorLocation()*.01;
  const double Yaw=Pawn.GetController()->GetControlRotation().Yaw;
  if(HasInterval){
   const double V=Pawn.GetVelocity().Size2D()*.01;
   const double A=FRotator::NormalizeAxis(Yaw-PreviousYaw);
   const double Moved=FVector::Dist2D(At,PreviousPosition);
   Travel+=Moved;
   PeakSpeed=FMath::Max(PeakSpeed,V);
   if(Issued!=0.)TurnObserved+=FMath::Abs(A);
   // This route has no lifts or warps. Fail a discontinuity; do not repair it.
   if(Moved>5.2*Delta+.24||FMath::Abs(At.Z-PreviousPosition.Z)>.52)Invalid=true;
   Samples.Add(FFrame{PreviousLeg,PreviousDelta*1000.f,float(At.X),float(At.Y),float(At.Z-.90),
                      float(V),float(Yaw),float(A),float(Issued)});
  }
  PreviousYaw=Yaw;
  PreviousPosition=At;
  PreviousLeg=Leg;
  PreviousDelta=Delta;
  Issued=0.;
 }

 FRotator Look(const FRotator& Present,const FRotator& Desired,float D,int32 Leg,int32 Cmd)
 {
  if((Cmd==-32||Cmd==-33)&&StartedAt!=Leg){
   if(Remaining!=0.)Invalid=true;
   StartedAt=Leg;
   Remaining=Cmd==-32?360.:-360.;
  }
  FRotator View=FMath::RInterpConstantTo(Present,Desired,D,360.f);
  if(Remaining!=0.){
   const double MaxTurn=360.*FMath::Clamp(double(D),0.,.10);
   Issued=FMath::Clamp(Remaining,-MaxTurn,MaxTurn);
   Remaining-=Issued;
   if(Remaining==0.)++Revolutions;
   View.Yaw=FRotator::NormalizeAxis(Present.Yaw+Issued);
  }
  return View;
 }

 bool Complete(const AAstralWalker& Pawn)const
 {
  if(Invalid||Revolutions!=14||Remaining!=0.||Samples.Num()!=Pawn.Times.Num()||
     TurnObserved<14.*359.||PeakSpeed<4.75||Travel<535.||Travel>589.)return false;
  if(!Pawn.Rang||!Pawn.Posted||!Pawn.SeenMeals||!Pawn.RoseHeard)return false;
  for(int32 Id:{0,1,2,3,5}){
   if(!Pawn.Doors.IsValidIndex(Id)||!Pawn.Doors[Id].Open||Pawn.Doors[Id].Alpha<.999f)return false;
  }
  return true;
 }

 void Write(const FString& Folder)const
 {
  FString Cells=TEXT("n,leg,sim_ms,x_m,y_m,feet_z_m,speed_mps,view_yaw_deg,view_delta_deg,spin_input_deg\n");
  Cells.Reserve(100+Samples.Num()*99);
  int32 I=0;
  for(const FFrame& S:Samples){
   Cells+=FString::Printf(TEXT("%d,%d,%.5f,%.4f,%.4f,%.4f,%.4f,%.4f,%.5f,%.5f\n"),
    ++I,S.Leg,S.SimMs,S.X,S.Y,S.FeetZ,S.Speed,S.Heading,S.Turn,S.Requested);
  }
  const bool Written=FFileHelper::SaveStringToFile(Cells,*(Folder/TEXT("rush32.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  UE_LOG(LogTemp,Display,TEXT("FLOW RUSH32 samples=%d spins=%d observedDeg=%.3f distanceM=%.3f peakMps=%.3f invalid=%d saved=%d"),
   Samples.Num(),Revolutions,TurnObserved,Travel,PeakSpeed,int(Invalid),int(Written));
 }
};
static FRun& Run()
{
 static FRun Session;
 return Session;
}
}
void AAstralWalker::FieldRecord(bool Finish)
{
 auto* Device=static_cast<Audio::FMixerDevice*>(GetWorld()->GetAudioDeviceRaw());
 auto* Platform=Device?Device->GetAudioMixerPlatform():nullptr;
 auto* Offline=Platform&&Platform->GetPlatformApi()==TEXT("NonRealtime")?static_cast<Audio::FMixerPlatformNonRealtime*>(Platform):nullptr;
 double Now=FPlatformTime::Seconds();
 if(!Reel&&!Finish){
  const auto Dest=ShotFolder/TEXT("crossing.mjpg");
  if(IFileManager::Get().FileExists(*Dest)){Failed=true;return;}
  Reel.Reset(IFileManager::Get().CreateFileWriter(*Dest));
  if(!Reel){Failed=true;return;}
  if(Offline)Offline->SetRenderOnRequestOnly(true);
  UAudioMixerBlueprintLibrary::StartRecordingOutput(this,115);
  Started=Now;NextFrame=0;
  UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,[this](int X,int Y,const TArray<FColor>& Pixels){
   if(!Reel||Pixels.Num()!=X*Y)return;
   double Stamp=FPlatformTime::Seconds()-Started;
   TArray64<uint8> Encoded;
   if(!FImageUtils::CompressImage(Encoded,TEXT("jpg"),FImageView(Pixels.GetData(),X,Y),89)){Failed=true;return;}
   Reel->Serialize(Encoded.GetData(),Encoded.Num());
   Stamps+=FString::Printf(TEXT("%.6f,%lld,%d\n"),Stamp,(long long)Encoded.Num(),Point);
  });
 }
 if(!Reel)return;
 if(Offline&&Now>LastFrame&&Now>Started)Offline->RenderAudio(Now-LastFrame);
 const double Duration=FieldRoute==56?89.2:108.;
 if(!Finish&&Now-Started>=NextFrame&&Now-Started<Duration){
  FScreenshotRequest::RequestScreenshot(FieldRoute==56);
  NextFrame=FMath::Max(Now-Started,NextFrame+1./25);
 }
 if(Finish||Now-Started>Duration){
  UGameViewportClient::OnScreenshotCaptured().RemoveAll(this);Reel->Close();Reel.Reset();
  FFileHelper::SaveStringToFile(Stamps,*(ShotFolder/TEXT("moments.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this,EAudioRecordingExportType::WavFile,TEXT("passage"),ShotFolder);
  if(Offline)Offline->SetRenderOnRequestOnly(false);
  UE_LOG(LogTemp,Display,TEXT("FIELD REEL %.3fs  leg %d / %d"),Now-Started,Point,Targets.Num());
  FieldReel=false;EndRecord=Elapsed+3;
 }
}
void AAstralWalker::FieldFinish(bool AllDone)
{
 if(EndRecord>0)return;
 if(FieldRoute==32)AllDone=AllDone&&AsterFlowRush32::Run().Complete(*this);
 if(FieldReel)FieldRecord(true);
 FIntPoint Size=GEngine->GameViewport->Viewport->GetSizeXY();
 FString S=FString::Printf(TEXT("result=%s route=%d reached=%d/%d frames=%d size=%dx%d permits=%d%d%d%d done=%d%d%d%d notes=%d%d%d%d%d%d dock=%d\n"),
 AllDone?TEXT("PASS"):TEXT("BLOCKED"),FieldRoute,Point,Targets.Num(),Times.Num(),Size.X,Size.Y,
 int(GatePass[0]),int(GatePass[1]),int(GatePass[2]),int(GatePass[3]),int(Solved[0]),int(Solved[1]),int(Solved[2]),int(Solved[3]),
 int(Notes[0]),int(Notes[1]),int(Notes[2]),int(Notes[3]),int(Notes[4]),int(Notes[5]),Dock);
 FString Evidence=FString::Printf(TEXT("ASTER role invitation=%d receipt=%d filed=%d approved=%d denied=%d door=%d lower=%d case=%d records=%d warSealedRead=%d work=%d%d%d%d\n"),int(Invited),int(LetterSorted),int(Applied),int(PawPermit),int(Denied),int(GateReady),int(Downstairs),int(ReadCase),int(ReadRoll),int(CheckedSeal),int(HouseWork[0]),int(HouseWork[1]),int(HouseWork[2]),int(HouseWork[3]));
 Evidence+=FString::Printf(TEXT("ARC seat_sent=%d seat_approved=%d joint=%d denied=%d read=%d green=%d%d%d%d forge=%d%d%d%d\n"),SentSeats,Chiefs,int(JointOpening),int(SealDeclined),FieldMarks,int(ArcRecord[0]),int(ArcRecord[1]),int(ArcRecord[2]),int(ArcRecord[3]),int(ArcRecord[4]),int(ArcRecord[5]),int(ArcRecord[6]),int(ArcRecord[7]));
 Evidence+=FString::Printf(TEXT("ARC rune=%d%d%d%d shade=%d%d%d%d care=%d%d%d%d blind=%d reading=%d%d%d\n"),int(ArcRecord[22]),int(ArcRecord[23]),int(ArcRecord[24]),int(ArcRecord[25]),int(ArcRecord[26]),int(ArcRecord[27]),int(ArcRecord[28]),int(ArcRecord[29]),int(ArcRecord[30]),int(ArcRecord[31]),int(ArcRecord[32]),int(ArcRecord[33]),int(PrivacyBlind),int(ArcRecord[34]),int(ArcRecord[35]),int(ArcRecord[36]));
 UE_LOG(LogTemp,Display,TEXT("%s"),*Evidence);Report+=Evidence;
 UE_LOG(LogTemp,Display,TEXT("FIELD %s"),*S);Report+=S;
 FFileHelper::SaveStringToFile(Report,*(ShotFolder/TEXT("journey.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 FString Csv=TEXT("dt_ms,area\n");
 for(int i=0;i<Times.Num();i++)Csv+=FString::Printf(TEXT("%.4f,%s\n"),Times[i],*FrameAreas[i]);
 FFileHelper::SaveStringToFile(Csv,*(ShotFolder/TEXT("journey.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
 EndFlowProbe(AllDone);
 if(FieldRoute==32)AsterFlowRush32::Run().Write(ShotFolder);
 if(EndRecord<=0)EndRecord=Elapsed+.38f;
}
void AAstralWalker::FieldTest(float D,FVector2D& Stick)
{
 Stick=FVector2D::ZeroVector;
 if (FlowProbe && Elapsed < 3) WarmFlowProbe(-4);
 if(Elapsed<3)return;
 if(EndRecord>0){if(Elapsed>EndRecord)FGenericPlatformMisc::RequestExit(false);return;}
 if(Targets.IsEmpty()){
  if(FieldRoute==32)AsterFlowRush32::Run().Begin();
  TArray<FString> Rows;
  if(!FieldInput(Rows,ShotFolder,FString::Printf(TEXT("path%d.txt"),FieldRoute))){FieldFinish(false);return;}
  for(auto& Str:Rows){
   TArray<FString> Col;Str.ParseIntoArrayWS(Col);
   if(Col.Num()!=4){FieldFinish(false);return;}
   Targets.Add(FVector4(FCString::Atod(*Col[0]),FCString::Atod(*Col[1]),FCString::Atod(*Col[2]),FCString::Atoi(*Col[3])));
  }
  if(FieldRoute==32){
   if(Targets.Num()!=105){FieldFinish(false);return;}
   for(const auto& Goal:Targets){
    const int32 Cue=int32(Goal.W);
    if(Cue!=-1&&Cue!=-32&&Cue!=-33&&Cue!=0&&Cue!=1&&Cue!=2&&Cue!=3&&
        Cue!=5&&Cue!=6&&Cue!=21&&Cue!=22&&Cue!=68){FieldFinish(false);return;}
   }
  }
 }
 if(FieldReel)FieldRecord(false);
 double Now=FPlatformTime::Seconds();
 if (FlowProbe && LastFrame == 0.) SampleFlowProbe(0, Now, 0.);
 if(LastFrame>0&&Now>LastFrame){Times.Add((Now-LastFrame)*1000.);FrameAreas.Add(Area());
  if (FlowProbe) SampleFlowProbe(Times.Num(), Now, Times.Last());
  if(Times.Last()>16.666667){
   const auto V=GetActorLocation()*.01;
   UE_LOG(LogTemp,Display,TEXT("ASTER SLOW n=%d frame=%llu tick=%.6f dt=%.4f leg=%d p=%.3f,%.3f,%.3f"),Times.Num(),(unsigned long long)GFrameCounter,Now,Times.Last(),Point,V.X,V.Y,V.Z);
  }
 }
 if(FieldRoute==32)AsterFlowRush32::Run().Observe(*this,Point,D,LastFrame>0.&&Now>LastFrame);
 LastFrame=Now;
 if(UnderTravel||Moving||ShotClock>0){
  if(ShotClock>0&&Point>0&&int(Targets[Point-1].W)==191&&IndexStep==3&&(FieldRoute==54||FieldRoute==56)){
   const auto Aim=FVector(106.08275,-44.40898,5.151)-GetActorLocation()*.01-FVector(0,0,.75);
   Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Aim.Rotation(),D,5.712f));
   if(ShotClock<=.16f&&ShotClock+D>.16f&&FParse::Param(FCommandLine::Get(),TEXT("TravelAlbum")))
    FScreenshotRequest::RequestScreenshot(ShotFolder/TEXT("OpenCatch.png"),true,false);
  }
  if(ShotClock>0&&Point>0&&FieldRoute>=33&&FParse::Param(FCommandLine::Get(),TEXT("TravelAlbum"))){
   const int32 Prev=int(Targets[Point-1].W);
   if(Prev>=130&&Prev<=133&&FieldRoute==33){
    const int32 K=Prev-130;
    const double X=(K>=2?11.26:8.58)+(K&1?-.94:.94);
    const auto Aim=FVector(X,K&1?3.328:-3.328,21.721)-GetActorLocation()*.01-FVector(0,0,.75);
    Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Aim.Rotation(),D,3.62f));
    if(ShotClock>.857f&&ShotClock-D<=.857f)
     FScreenshotRequest::RequestScreenshot(ShotFolder/FString::Printf(TEXT("Wait%d.png"),K),true,false);
   }
   if(Prev==195&&ShotClock>.112f&&ShotClock-D<=.112f)
    FScreenshotRequest::RequestScreenshot(ShotFolder/FString::Printf(TEXT("Mood%d.png"),RuneMood),true,false);
   const float RecordAt=Prev==146?1.74f:Prev==126?.96f:Prev==127?2.1f:.108f;
   if(Prev>=120&&Prev<=156&&ShotClock>RecordAt&&ShotClock-D<=RecordAt)
    FScreenshotRequest::RequestScreenshot(ShotFolder/FString::Printf(TEXT("Route%02d_%04d_b.png"),FieldRoute,Point-1),true,false);
  }
  ShotClock=FMath::Max(0.f,ShotClock-D);return;
 }
 if(Point>=Targets.Num()||Failed){FieldFinish(!Failed&&Point==Targets.Num());return;}
 auto P=GetActorLocation()*.01;auto T=Targets[Point];const int Id=int(T.W);
 FVector To(T.X-P.X,T.Y-P.Y,0);double Dist=To.Size();
 if(Dist<BestDist-.055){BestDist=Dist;Stuck=0;}else Stuck+=D;
 RunClock+=D;
 const bool Reached=Dist<.18;
 if(Reached&&AimProfessor(Id,D))return;
 if(Reached&&Id==182&&DragonScope&&RunClock<1.64f)return;
 // Inject into this game's viewport and let the regular E/Esc path resolve
 // the conversation. TestTap survives the early return on the Escape frame.
 if(Reached&&((Id>=160&&Id<180)||(Id>=184&&Id<=195))&&TestTap<2){
  auto View=GEngine->GameViewport;
  if(View&&View->Viewport){
   const bool Begin=TestTap==0;
   const FKey Key=(Id>=176&&Id<180)?EKeys::Escape:EKeys::E;
   View->InputKey(FInputKeyEventArgs(View->Viewport,FInputDeviceId::CreateFromInternalId(0),Key,Begin?IE_Pressed:IE_Released,Begin?1.f:0.f,false,FPlatformTime::Cycles64()));
   UE_LOG(LogTemp,Display,TEXT("SPIRE viewport id=%d input=%s phase=%d"),Id,*Key.ToString(),TestTap);
   ++TestTap;return;
  }
 }
 if(Id==141&&RunClock<1.33f&&SealDeclined&&!JointOpening){
  Controller->SetControlRotation(FRotator(0.,-90.,0.));Stick=FVector2D(1,0);return;
 }
 if(Id==105&&RunClock<1.47f&&Denied&&!PawPermit){
  Controller->SetControlRotation(FRotator(0.,90.,0.));
  Stick=FVector2D(1,0);return;
 }
 if(Reached&&Id==72&&Choice==72&&!InkDone&&RunClock<16.){
  if(Elapsed-InkAt>20.f)Handle(Id);
  Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),FRotator(-24,-36.141,0),D,5));
  return;
 }
 if(Reached&&Id==100&&Applied&&Elapsed-SealTime<3.8f)return;
 // The temporal echo needs five real observations, independent of screenshot output latency.
 if(Reached&&Id==94&&EchoTrail.Num()<5&&RunClock<1.25f)return;
 if(Reached&&Id==80&&!SeenMarks&&RunClock<8.)return;
 if(Reached&&Id>=54&&Id<=57&&Practicum==Id-54&&!Solved[Id-54]&&RunClock<23){
  auto Look=FVector(Id==54?-86:Id==55?101:Id==56?-99:110,Id==54?-31:Id==55?-45:Id==56?96:122,P.Z-.01)-P;
  FRotator Desired=Look.Rotation();Desired.Pitch=-3;
  Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Desired,D,6));
  if(DestinationLine().Contains(TEXT("现在"))&&Choice==Id)Handle(Id);
  return;
 }
 if(Reached||Stuck>3.5||RunClock>37){
  int Need=(Id==70||Id==71)?9:Id;
  bool Error=!Reached||FMath::Abs(P.Z-.90-T.Z)>.338||(Need>=0&&Need<75&&Need!=Choice);
  if(!Error&&Id>=54&&Id<=57&&!Solved[Id-54]){
   if(Practicum!=Id-54){Handle(Id);RunClock=0;return;}
   Error=true;
  }
  if(!Error&&Id>=0){
   if(Id==70||Id==71){
    Ride(Dock+(Id==70?1:-1));Error=!Moving;
   }else if(Id==80){Error=!Telescope||!SeenMarks||Choice!=10;if(!Error)Handle(10);}
   else if(Id==81){bool Prior=Festival;WinterMode(!Festival);Error=Festival==Prior;}
   else if(Id==82){WinterMode(true);Error=Festival;}
   else if(Id>=64&&Id<=67){Handle(Id);Error=Favourite!=Id-64;}
   else if(Id>=83&&Id<=91){
    Error=Choice!=Id;
    if(!Error){
     Handle(Id);
     Error=Id==85?!Programmed:!Sites[Id-83];
     if(Id==84)Error|=Demonstrations[14]==nullptr;
     if(Id==86||Id==91)Error|=Demonstrations[2]==nullptr;
     if(Id==88)Error|=Demonstrations[8]==nullptr;
    }
   }
   else if(Id==105){
    Error=!Denied||PawPermit||GateReady||P.Y>3.971||P.Y<3.73||Choice!=47||PawBarrier->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
    UE_LOG(LogTemp,Display,TEXT("ASTER PAW PUSH %.3fs stop-y=%.4f denied=%d accepted=%d"),RunClock,P.Y,int(Denied),int(PawPermit));
   }
   else if(Id==140||Id==141){
    if(Id==140&&Choice==134)Handle(134);
    Error=Choice!=134||!SealDeclined||JointOpening||Chiefs==15||ConcordStop->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
    if(Id==141)Error|=P.Y< -8.65||P.Y> -8.38;
    UE_LOG(LogTemp,Display,TEXT("CONCORD lock test=%d at=%.4f pawnpermit=%d chiefs=%d error=%d"),Id,P.Y,int(PawPermit),Chiefs,int(Error));
   }
   else if(Id>=186&&Id<=195){
    Error=Choice!=Id||StationLast!=Id||TestTap!=2||StationAt+1.f<Elapsed;
    if(Id==192)Error|=!Cooked;
    if(Id==195){
     int Sequence=1;
     while(Point>=Sequence&&int(Targets[Point-Sequence].W)==195)++Sequence;
     Error|=RuneMood!=(Sequence%3);
    }
    if(Id!=191)Error|=(StationChecks&(1<<(Id-186)))==0;
    else{
     int Consecutive=1;
     while(Point>=Consecutive&&int(Targets[Point-Consecutive].W)==191)++Consecutive;
     Error|=IndexStep!=Consecutive||(Consecutive==3&&!(StationChecks&32));
    }
   }
   else if(Id==184||Id==185){Error=Choice!=Id||!PetVisible(Id-183)||LastPet!=Id-183||TestTap!=2;}
   else if(Id==180){Error=Choice!=Id;if(!Error){Handle(Id);Error=TemperedAt<Elapsed-.001f;}}
   else if(Id==181||Id==182){Error=Choice!=181||DragonScope!=(Id==182);if(!Error){Handle(181);Error=DragonScope!=(Id==181);}}
   else if(Id>=160&&Id<180){Error=!CheckProfessor(Id);}
   else if(Id>=120&&Id<=156){
    Error=Choice!=Id;
    if(!Error){
     Handle(Id);Error=!ArcRecord[Id-120];
     if(Id==145)Error|=!Trainer;
       if(Id==155)Error|=WheelPhase<0;
       if(Id==156)Error|=ScrollNumber!=1;
     if(Id==146)Error|=!SafetyLight||!LampTrail;
     if(Id==151)Error|=!Shutter;
     if(Id==122)Error|=!Sapling;
     if(Id==126)Error|=!DieHead;
     if(Id==134)Error|=Chiefs!=15||!JointOpening;
     if(Id>=135&&Id<=139)Error|=!InsideWell(P)||ConcordStop->GetCollisionEnabled()!=ECollisionEnabled::NoCollision;
    }
   }
   else if(Id>=95){
    Error=Choice!=Id;
    if(!Error){
     Handle(Id);
     switch(Id){
      case 95:case 96:case 97:case 98:Error=!HouseWork[Id-95];break;
      case 99:Error=!Applied||PawPermit;break;
      case 100:Error=!PawPermit;break;
      case 101:Error=!UnderTravel||!PawPermit;break;
      case 102:Error=!ReadCase;break;
      case 103:Error=!ReadRoll;break;
      case 104:Error=!CheckedSeal;break;
      case 110:Error=!FluteVisited||!GatePass[2];break;
      case 111:Error=!HasPracticeBall||!GatePass[2];break;
      case 112:Error=!HasPracticeBall||!TennisBall||!TennisBall->GetStaticMesh()||!TennisBall->IsVisible()||FlightTime<0.;break;
      default: Error=true;
     }
    }
   }
   else if(Id==92)Error=!Programmed||!SensorReady||Triggered;
   else if(Id==93)Error=!Triggered||!Sites[2]||!Demonstrations[7]||!Demonstrations[7]->IsVisible();
   else if(Id==94)Error=!Demonstrations[3]||!Demonstrations[3]->IsVisible()||EchoTrail.Num()<5;
   else if(Id==68){Handle(Id);Error=!RoseHeard;}
   else if(Id==69){Handle(Id);Error=!BedRead;}
   else if(Id==72){
    Error=!InkDone;
    for(int k=0;k<3;k++)Error|=!InkGlyphs[k]||InkGlyphs[k]->IsVisible();
   }
   else if(Id==77){SetNight(!Night);}
   else if(Id==78){OpenAtlas=true;AtlasPage=FloorPlan();}
   else if(Id==79){OpenAtlas=false;}
   else if(Id>=60&&Id<=63){
    int k=Id-60;
    Error=GatePass[k]||Crossings.Num()!=11||Crossings[7+k]->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
    if(!Error){Handle(Id);Error=!GatePass[k]||Crossings[7+k]->GetCollisionEnabled()!=ECollisionEnabled::NoCollision;}
   }
   else if(Id<54){
    if(Id==40)Error=(Dock==Deck()||Crossings[Deck()]->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
    Handle(Id);
    if(FieldRoute==55||FieldRoute==57){
     if(Id==26)Error|=!Cooked;
     if(Id==27)Error|=!CarryBun;
     if(Id==28)Error|=!ServedBun;
     if(Id==29)Error|=!TastedBun;
    }
    if(Id==11&&!CopiedMarks)Error=true;if(Id==40)Error|=!CallingCar;
    if(Id>=45&&Id<=50)Error|=!Notes[Id-45];
    if(Id==47)Error|=PawPermit?!GateReady:(!Denied||GateReady||PawBarrier->GetCollisionEnabled()==ECollisionEnabled::NoCollision);
   }
  }
  if(!Moving&&!Error&&Dock>=0&&Crossings.Num()==11){
   for(int k=0;k<7;k++)if((Crossings[k]->GetCollisionEnabled()==ECollisionEnabled::NoCollision)!=(k==Dock))Error=true;
  }
  FString Row=FString::Printf(TEXT("%s %d  actual %.3f %.3f %.3f  destination %.3f %.3f %.3f  command %d available %d  %.3fs  %s\n"),Error?TEXT("FAIL"):TEXT("PASS"),Point,P.X,P.Y,P.Z-.90,T.X,T.Y,T.Z,Id,Choice,Elapsed,*Area());
  UE_LOG(LogTemp,Display,TEXT("FIELD %s"),*Row);Report+=Row;
  if(Error){Failed=true;FieldFinish(false);return;}
  if(Id>=0)ShotClock=(Id>=130&&Id<=133)?1.76f:Id==155?1.88f:Id==145?.91f:Id==146?3.45f:Id==151?1.3f:Id==134?1.84f:Id==122?1.49f:Id==126?1.60f:Id==127?2.61f:Id==112?1.59f:Id==3?1.f:Id==77?.94f:FieldReel?1.35f:.46f;
  if(Id==195)ShotClock=1.22f;
  if(Id==191&&IndexStep==3)ShotClock=FieldReel?1.86f:1.18f;
  if(FieldReel&&FieldRoute==56&&(Id==161||Id==165))ShotClock=3.64f;
  if(FieldReel&&FieldRoute==56&&Id==190)ShotClock=2.35f;
  if(FParse::Param(FCommandLine::Get(),TEXT("TravelAlbum"))&&
      (Id==16||Id==17||Id==18||Id==47||Id==3||(Id>=60&&Id<=63)||Id>=95||Id==77||Point%13==0||Point==Targets.Num()-1)){
   FScreenshotRequest::RequestScreenshot(ShotFolder/FString::Printf(TEXT("Route%02d_%04d.png"),FieldRoute,Point),true,false);
  }
  Point++;TestTap=0;Stuck=0;RunClock=0;BestDist=99999;return;
 }
 FRotator Desired=To.Rotation();
 Desired.Pitch=(FMath::Abs(T.Z-P.Z+.9)>.639&&Dist<10.)?(T.Z>P.Z?9.:-16.):.5;
 if(Id>=120&&Id<=127&&Dist<2.3){
  Desired.Yaw=Id>=124?(Id==127?139.8f:-40.2f):Id==121||Id==123?56.5f:-123.5f;
  Desired.Pitch=-13.;
 }
 if(Dist<2.32&&Id>=142&&Id<=156){
  constexpr float Yaw[]={180,-90,-90,-90,-141,-129,-133,139,180,0,180,90,-90,180,90};
  Desired.Yaw=Yaw[Id-142];Desired.Pitch=Id==146?-19.f:Id==153?-23.f:-11.f;
 }
 if(Dist<2.4&&Id>=135&&Id<=139){
  constexpr float Heading[]={-135,135,45,-45,90};
  Desired.Yaw=Heading[Id-135];Desired.Pitch=-16.f;
 }
 if(FieldRoute==22&&(Id==112||Id==110||Id==111)&&Dist<3.35){
  Desired.Yaw=Id==111?180.:-90.;
  Desired.Pitch=Id==110?-24.:Id==111?-30.:0.;
 }
 if(FieldRoute==32)
  Controller->SetControlRotation(AsterFlowRush32::Run().Look(Controller->GetControlRotation(),Desired,D,Point,Id));
 else
  Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Desired,D,FieldReel?3.38:8.7));
 FVector Local=FRotator(0,-Controller->GetControlRotation().Yaw,0).RotateVector(To.GetSafeNormal());
 Stick=FVector2D(Local.X,Local.Y)*FMath::Min(1.,Dist*1.56);
}
void AAstralWalker::FieldSurvey(float D)
{
 ShotClock-=D;if(ShotClock>0)return;
 if(FramesToTake.IsEmpty()){
  if(!FieldInput(FramesToTake,ShotFolder,TEXT("vistas.txt"))){FGenericPlatformMisc::RequestExit(false);return;}
 }
 if(FieldFrame>=FramesToTake.Num()*2){FGenericPlatformMisc::RequestExit(false);return;}
 TArray<FString> C;FramesToTake[FieldFrame/2].ParseIntoArrayWS(C);
 if(C.Num()!=8){UE_LOG(LogTemp,Error,TEXT("Bad field camera"));FGenericPlatformMisc::RequestExit(false);return;}
 if(FieldFrame%2==0){
  int Flags=FCString::Atoi(*C[7]);
  if(FParse::Param(FCommandLine::Get(),TEXT("PortraitFocus")))Camera->SetFieldOfView(39.f);
  SetNight(FCString::Atoi(*C[6])!=0);
  Warp(FCString::Atod(*C[1]),FCString::Atod(*C[2]),FCString::Atod(*C[3]),FCString::Atof(*C[4]),FCString::Atof(*C[5]));
  GetCharacterMovement()->SetMovementMode(MOVE_Flying);
  if((Flags==3)!=Festival)WinterMode(Flags==3,true);
  if(Flags==4){InkAt=-100;UseSite(72);}
  if(Flags>=83&&Flags<=91){
   if(Flags==84)Sites[0]=true;
   if(Flags==89||Flags==90)Fixtures[Flags-83]->SetIntensity(0);
   if(Flags==85){Programmed=true;SensorReady=true;}
   else ActivateExhibit(Flags);
  }
  HiddenUI=Flags==0||Flags==3||Flags>=4;OpenAtlas=Flags==2;AtlasPage=FloorPlan();
  for(int i=0;i<4;i++)GatePass[i]=Flags!=1;
  RefreshGates();
  ShotClock=Flags==4?1.06f:1.53f;
 }else{
  FString Name=FPaths::GetCleanFilename(C[0]);
  if(Name.Contains(TEXT("."))||Name.IsEmpty()){FGenericPlatformMisc::RequestExit(false);return;}
  FScreenshotRequest::RequestScreenshot(ShotFolder/(Name+TEXT(".png")),!HiddenUI,false);
  UE_LOG(LogTemp,Display,TEXT("FIELD VIEW %s %s"),*Name,*GetActorLocation().ToString());
  ShotClock=.324f;
 }
 FieldFrame++;
}
