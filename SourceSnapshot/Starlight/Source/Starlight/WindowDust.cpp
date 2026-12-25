#include "AstralMode.h"
#include "Components/InstancedStaticMeshComponent.h"

// Fine airborne fibres visible at grazing angles in shafts of daylight.
// Positions remain fixed to the architecture as the observer turns.
// Each particle follows a slow lateral eddy and settles by a few cm/sec.
void AAstralWalker::WindowDust(float D)
{
 if(!Sunbeam)return;
 if(Night||Telescope){
  if(Sunbeam->IsVisible())Sunbeam->SetVisibility(false);
  return;
 }
 DustTimer-=D;
 if(DustTimer>0)return;
 DustTimer=1.f/42.f;
 const FVector Viewer=GetActorLocation()+FVector(0,0,75);
 struct FShaft{FVector From,To;float R;};
 static const FShaft Shafts[]={
  {{1130,253,412},{944,-163,74},77},
  {{1687,249,377},{1490,-153,63},69},
  {{2341,232,395},{2136,-141,79},57},
  {{3408,252,393},{3179,-163,81},78},
  {{2512,-1393,649},{2302,-691,54},131},
  {{3957,-917,464},{3438,-1171,71},94},
  {{1541,-1396,427},{1357,-627,74},72},
  {{5938,26,493},{5221,-113,58},115},
  {{-19,493,1556},{175,-159,1196},81},
  {{728,-518,1453},{957,-146,1198},75},
  {{-184,-1397,511},{-72,-990,203},66},
  {{332,513,516},{21,-89,65},110}
 };
 const double T=Elapsed;
 TArray<FTransform> Grain;
 Grain.Reserve(352);
 for(int j=0;j<UE_ARRAY_COUNT(Shafts);j++){
  const auto& Shaft=Shafts[j];
  if(FVector::DistSquared(Viewer,(Shaft.From+Shaft.To)*.5)>1380.*1380.)continue;
  FRandomStream Rand(5428+j*71);
  for(int i=0;i<31;i++){
   const double a=Rand.FRand()*2.*UE_DOUBLE_PI;
   const double r=FMath::Sqrt(Rand.FRand())*Shaft.R;
   const double fade=FMath::Fmod(Rand.FRand()+T*(.006+.009*Rand.FRand()),1.);
   const double phi=Rand.FRand()*6.28;
   const double Size=.011+Rand.FRand()*.012;
   FVector P=FMath::Lerp(Shaft.From,Shaft.To,fade);
   P+=FVector(r*FMath::Cos(a)+11*FMath::Sin(T*.42+phi),r*FMath::Sin(a)+7*FMath::Sin(T*.63+a),8*FMath::Cos(T*.64+phi));
   const double Dist=FVector::Distance(P,Viewer);
   const double Visibility=FMath::SmoothStep(38.,97.,Dist)*(1-FMath::SmoothStep(467.,797.,Dist));
   const double Radius=Size*Visibility*FMath::Sin(fade*UE_DOUBLE_PI)*(.84+.16*FMath::Sin(phi+T));
   Grain.Emplace(FQuat::Identity,P,FVector(FMath::Max(.00054,Radius)));
  }
 }
 if(Sunbeam->GetInstanceCount()!=Grain.Num()){
  Sunbeam->ClearInstances();
  if(!Grain.IsEmpty())Sunbeam->AddInstances(Grain,false,false,false);
 }else if(!Grain.IsEmpty())Sunbeam->BatchUpdateInstancesTransforms(0,Grain,false,FlowLegacy,true);
 if(Sunbeam->IsVisible()!=!Grain.IsEmpty())Sunbeam->SetVisibility(!Grain.IsEmpty());
}
