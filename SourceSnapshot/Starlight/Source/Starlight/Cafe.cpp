#include "AstralMode.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Controller.h"

// Rigid pieces are authored in the same world frame as the figured basket.
// The head pivots within the neck ruff and the blink replaces the visible cornea.
void AAstralWalker::CafeTick(float D)
{
 const FVector Pawn=GetActorLocation();
 const FVector Head(924.26,-26.78,1232.);
 const FVector Delta=Pawn+FVector(0,0,75)-Head;
 const bool Near=(Delta.Size()<470. && Pawn.Y<-45 && Pawn.Z>1100 && Pawn.Z<1300);
 const bool Present=Status[0];
 const float T=Elapsed-StrokeAt;
 const bool Snub=Touches>3;
 const float Stroke=T<1.35f?FMath::Square(FMath::Sin(T*PI/1.35f)):0.f;
 if(Present&&Near)AwayAt=Elapsed;
 if(Touches&&(!Present||Elapsed-AwayAt>8.f)){Touches=0;StrokeAt=-20.f;}
 if(Director.Num()==6){
  float Angle=Near?FMath::Clamp(float(FRotator::NormalizeAxis(Delta.Rotation().Yaw+101.17f)),-24.f,24.f):2.f;
  float Height=Near?FMath::Clamp(float(Delta.Rotation().Pitch),-10.f,19.f):-6.f;
  Angle+=FMath::Cos(1.57f*Elapsed)*1.3f;
  if(Snub){Angle=-29.f;Height=-7.f;Angle-=Stroke*12.f;}
  if(!Snub)Height+=Stroke*(Touches==2?9.f:5.f);
  CatAz=FMath::FInterpTo(CatAz,Angle,D,5.4f);
  CatEl=FMath::FInterpTo(CatEl,Height,D,6.6f);
  const auto Swing=FQuat(FVector::UpVector,FMath::DegreesToRadians(CatAz))*
     FQuat(FVector(.981,-.194,0),FMath::DegreesToRadians(-CatEl))*
     FQuat(FVector(.194,.981,0),FMath::DegreesToRadians(2.2f*FMath::Sin(Elapsed*1.37f)+Stroke*9));
  const auto Breathe=FVector(0,0,.14*FMath::Sin(Elapsed*3.14)-.18*Stroke);
  const bool Shut=(Stroke>.32f&&!Snub)||(!Shots&&FMath::Fmod(Elapsed,5.86f)<.163f);
  if(!ModernDirector)for(int i=0;i<6;i++){
   if(auto* Part=Director[i].Get()){
    const bool Show=Present&&(i!=1||!Shut)&&(i!=2||Shut);
    if(Part->IsVisible()!=Show)Part->SetVisibility(Show);
    if(!Show)continue;
    if(i<3)Part->SetWorldLocationAndRotation(Head-Swing.RotateVector(Head)+Breathe,Swing);
    else if(i==3){
     const FVector Base(939,-11,1210);
     const auto Sway=FQuat(FVector::UpVector,FMath::DegreesToRadians(
          FMath::Sin(Elapsed*2.1f)*(Snub?11.5f:2.83f)+Stroke*3.8f));
     Part->SetWorldLocationAndRotation(Base-Sway.RotateVector(Base),Sway);
    }
    else Part->SetWorldLocation(Breathe);
   }
  }
 }
 const float Pour=Elapsed-BrewAt;
 if(BrewLever&&Pour<=4.f){
  const FVector Pivot(1161,-225,1248);
  const float Depressed=FMath::SmoothStep(0.f,.35f,Pour)-FMath::SmoothStep(3.08f,3.63f,Pour);
  const FQuat Swing(FVector(1,0,0),FMath::DegreesToRadians(-36.f*Depressed));
  BrewLever->SetWorldLocationAndRotation(Pivot-Swing.RotateVector(Pivot),Swing);
 }
 if(Flow&&Crema){
  const bool Stream=Pour>.38f&&Pour<3.08f;
  if(Flow->IsVisible()!=Stream)Flow->SetVisibility(Stream);
  if(Crema->IsVisible()!=(Pour>.62f&&Poured))Crema->SetVisibility(Pour>.62f&&Poured);
  if(Poured)Crema->SetWorldLocation(FVector(0,0,-5*(1-FMath::SmoothStep(.62f,3.07f,Pour))));
 }
}

int AAstralWalker::CafeAction(const FVector &P)
{
 if(P.X>10.19 && FMath::Abs(P.Y+2.35)<.77){
  if(Poured&&Elapsed-BrewAt<3.12f){Prompt=TEXT("咖啡正落入杯中");return -1;}
  Prompt=Poured?TEXT("尝一口热咖啡"):TEXT("扳下黄铜手柄，煮一杯咖啡");
  return Poured?32:31;
 }
 if(FVector2D::Distance({P.X,P.Y},{9.02,-1.05})<1.91){
  if(FoundCup&&Status[0]&&FMath::Abs(P.X-9.18)<1.06&&P.Y> -2.76){
   if(Touches>3||Elapsed-StrokeAt<1.23f)return -1;
   Prompt=Touches==3?TEXT("她已摆尾提醒  ·  还要再摸一次？"):
     FString::Printf(TEXT("轻抚喵白  ·  %d / 3    右键细看"),Touches);
   return 30;
  }
  Prompt=TEXT("读猫篮边的小笺    右键细看");return 15;
 }
 return -1;
}

void AAstralWalker::CafeUse(int Id)
{
 if(Id==30){
  if(!Status[0]||!FoundCup||Touches>3||Elapsed-StrokeAt<1.23f)return;
  StrokeAt=Elapsed;
  ++Touches;
  const bool Rebuff=Touches>3;
  Sfx(Rebuff?TEXT("ruffle"):TEXT("purr"),FVector(920,-44,1232),Rebuff?.51f:.59f);
  if(Rebuff)Say(TEXT("喵白一爪拨开你的袖口，扭过了头。先让她休息吧。"));
  else if(Touches==3)Say(TEXT("第三下。她甩了甩尾巴。该收手了。"));
  else Say(Touches==1?TEXT("喵白眯了眯眼，喉咙里响起了呼噜声。"):TEXT("她把下巴抬高了一点。还剩最后一下。"));
 }
 if(Id==31&&!Poured){
  Poured=true;BrewAt=Elapsed;
  Sfx(TEXT("espresso"),FVector(1158,-235,1217),.52f);
  Say(TEXT("铜阀轻响，咖啡慢慢注入瓷杯。"));
 }
 if(Id==32&&Poured&&Elapsed-BrewAt>=3.12f){
  Poured=false;
  Sfx(TEXT("clink"),FVector(1158,-235,1217),.28f);
  Say(TEXT("先尝到烘烤的坚果味，紧接着是奶泡的甜味。"));
 }
}
