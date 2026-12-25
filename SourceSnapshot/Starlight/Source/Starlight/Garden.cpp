#include "AstralMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void AAstralWalker::CastCoin()
{
 if(!Offering||!Ripples||CoinClock<2.7f)return;
 FVector Center(9200,9600,83.7);
 FVector Radial=GetActorLocation()-Center;Radial.Z=0.;Radial.Normalize();
 FVector Tangent(-Radial.Y,Radial.X,0.);
 Release=Camera->GetComponentLocation()-Radial*38.+Tangent*19.-FVector(0,0,22);
 Impact=Center+338.*Radial;
 CoinClock=0;InFlight=true;CheckedSpring=false;
 Offering->SetVisibility(true);
 Sfx(TEXT("coin"),Release,.28f);
 Say(TEXT("许愿币  ·  轻轻掷向水面"));
}

void AAstralWalker::SprayAtBasin()
{
 if(!Mist||FVector::DistSquared(GetActorLocation(),Mist->GetComponentLocation())>FMath::Square(3200.))return;
 // Separate trajectories for all four falling sheets, eight jets and four crown spouts.
 // Each drop gets its own launch phase, velocity and time of flight. Local cm, g=980.
 Droplets.Reset(268);
 const double Az=FMath::Atan2(-57.,-16.)+UE_DOUBLE_PI/8.;
 const double Clock=Elapsed;
 for(int k=0;k<16;k++){
  int Row=k/4;
  double A=Az+(k%4)*UE_DOUBLE_PI/2.+(Row==1?UE_DOUBLE_PI/4.:0.);
  FVector Radial(FMath::Cos(A),FMath::Sin(A),0);
  FVector Side(-Radial.Y,Radial.X,0.);
  const double Z[4]={0.,0.,140.9,277.1};
  const double R[4]={261.,302.9,135.1,62.8};
  const double W[4]={34.,11.2,7.,2.7};
  const double Power[4]={1.,.88,.63,.49};
  const int Count[4]={25,19,13,8};
  for(int i=0;i<Count[Row];i++){
   double Seed=k*8.562+i*32.132;
   double Flight=(.363+.099*FMath::Sin(Seed*1.032))*Power[Row];
   double Age=FMath::Fmod(Clock+2.+Seed*.383,Flight);
   double Height=490.*Age*(Flight-Age);
   double B=FMath::Sin(Seed*3.43)*W[Row]*.5;
   FVector Start=Radial*R[Row]+Side*B+FVector(0,0,Z[Row]-.6);
   FVector Out=Radial*FMath::Cos(Seed*.653)+Side*FMath::Sin(Seed*.653);
   FVector Pos=Start+Age*((74.+34.*FMath::Cos(Seed))*Out+Radial*19.)+FVector(0,0,Height);
   double Size=(.86+.418*FMath::Sin(Seed*24.))*Power[Row]*FMath::Min(1.,Height*.39);
   double Stretch=1.+FMath::Abs(Flight*.5-Age)*4.;
   Droplets.Emplace(FQuat::Identity,Pos,FVector(Size,Size,Size*Stretch));
  }
 }
 if(!Mist->GetInstanceCount())Mist->AddInstances(Droplets,false,false,false);
 else Mist->BatchUpdateInstancesTransforms(0,Droplets,false,FlowLegacy,true);
}

void AAstralWalker::Ripple(float D)
{
 SprayAtBasin();
 if(!Offering||!Ripples||!Response||CoinClock>3.f)return;
 CoinClock+=D;
 constexpr float FlightDuration=.814f;
 if(CoinClock<FlightDuration){
  double T=CoinClock/FlightDuration;
  FVector Arc=FMath::Lerp(Release,Impact,T);
  Arc.Z+=490.*FlightDuration*FlightDuration*T*(1.-T);
  Offering->SetWorldLocationAndRotation(Arc,FRotator(855.*T,260.*T,27.));
  return;
 }
 if(InFlight){
  InFlight=false;WishMade=true;
  Offering->SetVisibility(false);
  Sfx(TEXT("splash"),Impact,.71f);
  Ripples->SetWorldLocation(Impact+FVector(0,0,1.35));
  Ripples->SetVisibility(true);
  Say(TEXT("硬币沉入泉底。等涟漪散去，再看看泉水。"));
 }
 float Age=CoinClock-FlightDuration;
 float R=.12f+1.934f*Age;
 Ripples->SetWorldScale3D(FVector(R,R,1.f));
 if(Age>1.45f)Ripples->SetVisibility(false);
 Response->SetWorldLocation(Impact+FVector(0,0,33));
 Response->SetIntensity(180.f*FMath::Exp(-2.8f*Age));
 if(Age>2.f)Response->SetIntensity(0);
}

void AAstralWalker::InspectGarden(float D,FVector2D& Stick)
{
 Stick=FVector2D::ZeroVector;
 if(Elapsed<3.f)return;
 if(Targets.IsEmpty()){
  auto Add=[&](double X,double Y,double Z,int Action=-1){Targets.Add(FVector4(X,Y,Z,Action));};
  auto Bridge=[&](double U){double Len=FMath::Sqrt(76.*76.+39.*39.);
    Add(16+76*U/Len,57+39*U/Len,-1.2+1.4*FMath::Clamp((U-4.)/36.5,0.,1.));};
  Add(0,3.77,0,3);Add(0,14,-1.2);Add(0,32,-1.2);Add(15.96,42,-1.2);
  Add(16,51,-1.2);Add(16,57,-1.2);
  for(double U:{5.,12.,20.,28.,34.,40.,53.,64.,70.,74.,78.})Bridge(U);
  auto Court=[&](double Radius,double A,int Action=-1){Add(92+Radius*FMath::Cos(A),96+Radius*FMath::Sin(A),.2,Action);};
  double A=FMath::Atan2(-39.,-76.);
  Court(5.52,A,19);Court(5.36,A,20);
  for(int i=0;i<=24;++i)Court(6.86,A+2.*UE_DOUBLE_PI*i/24.);
  Court(8.2,A); Court(10.,A);
  for(int i=0;i<=64;++i)Court(12.22,A+2.*UE_DOUBLE_PI*i/64.);
  for(double U:{74.,70.,60.,40.,27.,12.,4.,0.})Bridge(U);
  Add(16,48,-1.2);Add(0,26,-1.2);Add(0,13,-1.2);Add(0,2,0);Add(-1,0,0);
  LastFrame=FPlatformTime::Seconds();
 }
 double Now=FPlatformTime::Seconds();
 if(Now>LastFrame){Times.Add((Now-LastFrame)*1000.);FrameAreas.Add(Area());}
 LastFrame=Now;
 if(ShotClock>0){ShotClock-=D;return;}
 if(Point>=Targets.Num()||Failed){
  bool Good=!Failed&&Point==Targets.Num()&&CheckedSpring&&WishMade;
  FIntPoint Size=GEngine->GameViewport->Viewport->GetSizeXY();
  Report+=FString::Printf(TEXT("result=%s reached=%d/%d wish=%d spring=%d frames=%d size=%dx%d\n"),Good?TEXT("PASS"):TEXT("BLOCKED"),Point,Targets.Num(),int(WishMade),int(CheckedSpring),Times.Num(),Size.X,Size.Y);
  FString Csv=TEXT("dt_ms,area\n");
  for(int i=0;i<Times.Num();i++)Csv+=FString::Printf(TEXT("%.4f,%s\n"),Times[i],*FrameAreas[i]);
  FFileHelper::SaveStringToFile(Report,*(ShotFolder/TEXT("garden.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  FFileHelper::SaveStringToFile(Csv,*(ShotFolder/TEXT("gardenframes.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  FGenericPlatformMisc::RequestExit(false);return;
 }
 const auto T=Targets[Point];const FVector P=GetActorLocation()*.01;
 FVector To(T.X-P.X,T.Y-P.Y,0);
 RunClock+=D;
 if(RunClock>15.f||P.Z<-1.0){
  Failed=true;Report+=FString::Printf(TEXT("obstruction at %.2f %.2f %.2f toward %.2f %.2f\n"),P.X,P.Y,P.Z,T.X,T.Y);
  return;
 }
 if(To.Size()<.28){
  int Id=int(T.W);
  if(Id>=0){
   if(Choice!=Id)Failed=true;else Handle(Choice);
   ShotClock=Id==19?3.38f:1.31f;
  }
  if(FMath::Abs(P.Z-.90-T.Z)>.43)Failed=true;
  Report+=FString::Printf(TEXT("%d arrived %.2f %.2f %.2f action %d actual %d %s\n"),Point,P.X,P.Y,P.Z,Id,Choice,*Area());
  UE_LOG(LogTemp,Display,TEXT("GARDEN %d %.2f %.2f %.2f failed=%d"),Point,P.X,P.Y,P.Z,int(Failed));
  if(Point==31)SetNight(true);
  ++Point;RunClock=0;return;
 }
 FRotator Rot=To.Rotation();
 if(Point==17||Point==18)Rot.Pitch=-17.;
 Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Rot,D,5.7f));
 auto Local=FRotator(0,-Controller->GetControlRotation().Yaw,0).RotateVector(To.GetSafeNormal());
 Stick=FVector2D(Local.X,Local.Y)*FMath::Min(1.,To.Size()*1.26);
}
