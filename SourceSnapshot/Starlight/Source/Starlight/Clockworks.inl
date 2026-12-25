// Free-standing metal tracery around the four existing seal lights and a gravity-fed
// demonstration inside the original time-house clock. No new loading during movement.
namespace Spire
{
struct FClockworks
{
 using Part=UProceduralMeshComponent;
 Part* Seal[4]={};
 Part* Frame=nullptr;
 Part* Dial=nullptr;
 Part* Heap=nullptr;
 Part* Rain[8]={};
 bool Equipped=false,Moving=false;
 float Deadline=-1.f,Level=279.f,Initial=279.f;
 int LastCohort=-1;
 float DialStart=0.f;
 static void SetShown(Part* P,bool b){
  if(P&&P->IsVisible()!=b)P->SetVisibility(b);
 }
 void Mount(AActor* Host){
  static const TCHAR* Keys[]={TEXT("SealRose"),TEXT("SealSilver"),TEXT("SealCyan"),TEXT("SealJade")};
  for(int i=0;i<4;i++){
   Seal[i]=Load(Host,Keys[i],FVector(-19.60+4.*i,-14.6,i==0||i==3?60.45:62.15),0.f,24000.f);
   if(Seal[i])Seal[i]->SetCastShadow(false);
  }
  const FVector Throat(-73.,88.,6.6);
  Frame=Load(Host,TEXT("SieveWorks"),Throat,0.f,6100.f);
  Dial=Load(Host,TEXT("SieveDial"),Throat,0.f,6100.f);
  Heap=Load(Host,TEXT("SieveHeap"),FVector(-73.,88.,2.79),0.f,5350.f);
  Equipped=Frame&&Dial&&Heap;
  if(Frame){
   Frame->SetCustomPrimitiveDataFloat(5,-105.4f);
   Frame->SetCustomPrimitiveDataFloat(6,73.55f);
  }
  for(auto& P:Rain){
   P=Load(Host,TEXT("SieveRain"),Throat,0.f,4900.f);
   if(P){P->SetBoundsScale(3.35f);P->SetCastShadow(false);SetShown(P,false);}
   else Equipped=false;
  }
  if(!Equipped){SetShown(Frame,false);SetShown(Dial,false);SetShown(Heap,false);}
  UE_LOG(LogTemp,Display,TEXT("SPIRE clockworks seal=%d%d%d%d sieve=%d"),Seal[0]!=nullptr,Seal[1]!=nullptr,Seal[2]!=nullptr,Seal[3]!=nullptr,int(Equipped));
 }
 void Move(float Now,float Until){
  static constexpr float Speed[]={2.4f,-1.9f,1.7f,-2.1f};
  for(int i=0;i<4;i++)
   if(Seal[i])Seal[i]->SetWorldRotation(FRotator(0.,FMath::Fmod(Now*Speed[i],360.f),0.));
  if(!Equipped||Until<=0.f||(!Moving&&Until==Deadline))return;
  if(Until!=Deadline){
   Initial=Level;
   DialStart=Dial->GetComponentRotation().Yaw;
   Deadline=Until;Moving=true;LastCohort=-1;
   UE_LOG(LogTemp,Display,TEXT("SPIRE sieve begin h=%.3f time=%.3f"),Level,Now);
  }
  const float t=FMath::Clamp(Now+14.f-Until,0.f,14.f);
  const float Release=FMath::SmoothStep(0.f,.65f,t);
  const float Fraction=FMath::Clamp((t-.74f)/13.16f,0.f,1.f);
  const float Measured=21.8f*FMath::Pow(Fraction,1.f/3.f);
  Level=279.f+Measured+(Initial-279.f)*(1.f-Release);
  // The receiver is conical. Couple the upper reservoir to displaced volume.
  const float Height=FMath::Clamp((Level-279.f)/21.8f,0.f,1.f);
  Frame->SetCustomPrimitiveDataFloat(1,Height*Height*Height);
  const float Aperture=FMath::SmoothStep(0.f,.13f,t)*(1.f-FMath::SmoothStep(13.10f,13.24f,t));
  Frame->SetCustomPrimitiveDataFloat(0,FMath::DegreesToRadians(32.f)*Aperture);
  Heap->SetWorldLocation(FVector(-7300.,8800.,Level));
  Dial->SetWorldRotation(FRotator(0.,360.*(t/14.f)+DialStart*(1.f-Release),0.));
  // Each small cloud leaves the neck once. A cohort receives a turn of the golden angle,
  // and individual grains fan apart in the same motion frame as the falling column.
  for(int i=0;i<8;i++){
   const int Batch=i+8*FMath::FloorToInt((t-.11f*i)/.88f);
   const float Age=t-.11f*Batch;
   const bool Show=Now<Until&&Batch>=0&&Batch<120&&Age>=0.f&&Age<.88f;
   auto* P=Rain[i];
   if(Show){
    LastCohort=FMath::Max(LastCohort,Batch);
    const float Z=674.4f-66.7f*Age-490.5f*Age*Age;
    P->SetWorldLocationAndRotation(FVector(-7300.,8800.,Z),FRotator(0.,FMath::Fmod(137.507764*Batch,360.),0.));
    P->SetCustomPrimitiveDataFloat(1,Age-.44f);
   }
   SetShown(P,Show);
  }
  if(Now>=Until){
   Moving=false;
   UE_LOG(LogTemp,Display,TEXT("SPIRE sieve settled h=%.3f time=%.3f last=%d"),Level,Now,LastCohort);
  }
 }
};
}
