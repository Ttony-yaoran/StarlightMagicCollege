#include "AstralMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Misc/FileHelper.h"

void AAstralWalker::TurnWheels(double TravelCM)
{
 // A 3:1 reduction on the 60 cm drum drives two mirrored gear trains.
 for(int i=0;i<Train.Num();++i){
  if(!Train[i])continue;
  const int Index=i%3;
  const double U=Index?.5160254:-.35;
  const double H=Index==1?1642.3:Index==2?1542.3:1592.3;
  const FVector Pivot=i<3?FVector(-320-100*U,68.8,H):FVector(-142,247-100*U,H);
  const FVector Axle=i<3?FVector(0,-1,0):FVector(1,0,0);
  const FQuat Spin(Axle,TravelCM/180.*(Index?-1.5:1.));
  Train[i]->SetWorldLocationAndRotation(Pivot-Spin.RotateVector(Pivot),Spin);
 }
}
void AAstralWalker::UpperAudit(float D,FVector2D& Stick)
{
 Stick=FVector2D::ZeroVector;
 if(Elapsed<3)return;
 if(Targets.IsEmpty()){
  auto Add=[&](double X,double Y,double Z,int Id=-1){Targets.Add(FVector4(X,Y,Z,Id));};
  Add(-4.05,0,0,8);Add(0,0,0);Add(0,-5,0);Add(0,-7.47,0);
  for(int i=0;i<2;++i){
   Add(-1.76,-7.47,5.5*i);Add(-1.76,-14.36,5.5*i+2.75);
   Add(1.76,-14.36,5.5*i+2.75);Add(1.76,-7.47,5.5*(i+1));
  }
  Add(.18,-7.37,11);Add(.18,-3.70,11);
  Add(-8.04,-3.70,11);Add(-15.85,-3.7,11);Add(-8.04,-3.7,11);
  Add(-8.04,-.50,11);Add(-10.60,-.5,11,33);
  Add(-8.04,-.50,11);Add(-8.04,-3.70,11);Add(.18,-3.7,11);
  Add(.18,-3.45,11);Add(2.09,-3.19,11,13);
  Add(3.97,-3.13,11);Add(4.04,-2.35,11);Add(9.02,-2.19,11,15);
  for(int i=0;i<3;i++)Add(9.02,-2.19,11,30);
  Add(10.53,-2.35,11,31);Add(10.53,-2.35,11,32);Add(4.04,-2.35,11);
  Add(3.99,1.29,11);Add(.01,2.47,11);Add(-3.08,2.47,11,9);
  Add(-.21,2.47,36);Add(2.32,-.04,36,10);Add(2.32,-.04,36,10);
  Add(6.37,2.36,36,11);Add(1.1,1.19,36);Add(-.84,-1.22,36);
  Add(-2.12,-2.12,36,12);Add(.22,-.43,36);Add(.21,2.47,36);Add(-3.12,2.47,35.46,9);
  Add(.16,2.47,11);Add(.16,-7.52,11);
  for(int i=1;i>=0;--i){
   Add(1.76,-7.53,5.5*(i+1));Add(1.76,-14.36,5.5*i+2.75);
   Add(-1.76,-14.36,5.5*i+2.75);Add(-1.76,-7.47,5.5*i);
  }
  Add(0,-7.47,0);Add(0,0,0);
 }
 const double Stamp=FPlatformTime::Seconds();
 if(LastFrame>0&&Stamp>LastFrame){Times.Add((Stamp-LastFrame)*1000);FrameAreas.Add(Area());}
 LastFrame=Stamp;
 if(Moving)return;
 if(InLesson){AutoPractice();return;}
 if(ShotClock>0){ShotClock-=D;return;}
 if(Point>=Targets.Num()||Failed){
  bool Good=!Failed&&PracticeDone&&ReadBook&&FoundCup&&Tuned&&Orbit>0&&!Top&&Permit;
  Report+=FString::Printf(TEXT("result=%s reached=%d/%d permit=%d read=%d orbit=%.1f top=%d lesson=%d\n"),Good?TEXT("PASS"):TEXT("BLOCKED"),Point,Targets.Num(),Permit,ReadBook,Orbit,Top,PracticeDone);
  FFileHelper::SaveStringToFile(Report,*(ShotFolder/TEXT("upper.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  FString Csv=TEXT("dt_ms,area\n");
  for(int i=0;i<Times.Num();++i)Csv+=FString::Printf(TEXT("%.4f,%s\n"),Times[i],*FrameAreas[i]);
  FFileHelper::SaveStringToFile(Csv,*(ShotFolder/TEXT("upperframes.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  FGenericPlatformMisc::RequestExit(false);return;
 }
 const auto T=Targets[Point];auto P=GetActorLocation()*.01;
 FVector To(T.X-P.X,T.Y-P.Y,0);
 RunClock+=D;
 if(To.Size()<.192||RunClock>9){
  int Id=int(T.W);
  if(RunClock>9||FMath::Abs(P.Z-T.Z-.9)>.35||(Id>=0&&Id!=Choice))Failed=true;
  Report+=FString::Printf(TEXT("%s %d actual (%.2f, %.2f, %.2f) toward (%.2f, %.2f, %.2f) action %d active %d %s\n"),Failed?TEXT("FAIL"):TEXT("PASS"),Point,P.X,P.Y,P.Z,T.X,T.Y,T.Z,Id,Choice,*Area());
  if(Id>=0&&!Failed){Handle(Id);ShotClock=Id==30?1.51f:Id==31?3.51f:.47f;}
  UE_LOG(LogTemp,Display,TEXT("ASCENT %d %.2f %.2f %.2f failed=%d"),Point,P.X,P.Y,P.Z,Failed);
  Point++;RunClock=0;return;
 }
 auto Rotation=To.Rotation();
 Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Rotation,D,9));
 auto Local=FRotator(0,-Controller->GetControlRotation().Yaw,0).RotateVector(To.GetSafeNormal());
 Stick=FVector2D(Local.X,Local.Y)*FMath::Min(1.,To.Size()*1.83);
}
