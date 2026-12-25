#include "AstralMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
void AAstralWalker::WinterMode(bool Show,bool SurveyOnly)
{
 if(Festival==Show)return;
 auto P=GetActorLocation()*.01;
 if(!SurveyOnly&&Show){
  if(!CopiedMarks){Say(TEXT("先去天台，在夜空辨认六颗星，再将它们记在星图上。"));return;}
  if(FMath::Abs(P.X)>7.3||P.Y<23.||P.Y>42.8||P.Z>2.){Say(TEXT("请到五芒星中央，在开阔处对照星光。"));return;}
 }
 if(Show)WinterBefore=Night;
 Festival=Show;Favourite=-1;
 for(auto& Piece:Stalls)Piece->SetVisibility(Show);
 for(auto& Barrier:Stands)Barrier->SetCollisionEnabled(Show?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
 for(int i=0;i<Votives.Num();i++)Votives[i]->SetIntensity(Show?(i%2?96:191):0);
 for(auto& Cluster:Snow)Cluster->SetVisibility(Show);
 if(Constellation)Constellation->SetVisibility(Show);
 if(SurveyOnly)return;
 SetNight(Show||WinterBefore);
 Sfx(TEXT("star"),GetActorLocation(),.59f);
 Say(Show?TEXT("星际信号已抵达国际冰淇淋协会。抬头看主楼右上方！"):TEXT("节庆已收起。天台与四院照常开放。"));
 UE_LOG(LogTemp,Display,TEXT("WINTER enabled=%d stalls=%d colliders=%d"),int(Show),Stalls.Num(),Stands.Num());
}
void AAstralWalker::SnowTick()
{
 if(!Festival)return;
 auto P=GetActorLocation()*.01;
 bool InCourt=P.Y>8.&&P.Y<54.&&FMath::Abs(P.X)<24.&&P.Z<9.;
 if(Constellation)Constellation->SetVisibility(InCourt&&!Telescope);
 for(int i=0;i<Snow.Num();i++){
  auto C=Snow[i];
  float H=FMath::Fmod(i*2.4f+SnowClock*.681f,12.f);
  C->SetVisibility(InCourt);
  C->SetWorldLocationAndRotation(FVector(133*FMath::Sin(.6*SnowClock+i*1.4),3190+172*FMath::Cos(.24*SnowClock+i*1.87),-100-H*100),FRotator(0,i%2?180.:0.,0));
 }
 if(Votives.Num()==8){
  for(int i=0;i<4;i++){
   const int Flavor[]={0,2,1,3};
   bool Delight=Favourite==Flavor[i]&&Elapsed-LastTaste<6;
   Votives[2*i]->SetIntensity(Delight?272+49*FMath::Cos(Elapsed*3.1):191);
   Votives[2*i]->SetTemperature(Delight&&Favourite==0?2020:3020);
  }
 }
}
