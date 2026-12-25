#include "AstralMode.h"
#include "Components/StaticMeshComponent.h"

bool AAstralWalker::OnMoonWalk(const FVector& P)const
{
 if(P.Z<.8||P.Z>6.||P.X> -65.||P.X< -107.3||P.Y>65.8)return false;
 return (P.X< -82.&&P.Y>=13.5&&P.Y<=57.08)||(P.X>=-82.&&P.Y>=38.6);
}
int AAstralWalker::CourtAction(const FVector& P)
{
 if(!OnMoonWalk(P))return -2;
 if(FVector::Dist2D(P,FVector(-75.,42.405,0.))<1.93){
  Prompt=FluteVisited?TEXT("再看长笛匣里的夹条"):TEXT("察看长笛匣");return 110;
 }
 if(FVector::Dist2D(P,FVector(-101.95,45.2,0.))<1.95){
  Prompt=HasPracticeBall?TEXT("看发球练习卡"):TEXT("取一筐练习球");return 111;
 }
 if(FMath::Abs(P.X+95.)<=3.85&&P.Y>44.65&&P.Y<46.8){
  Prompt=!HasPracticeBall?TEXT("看地上的指引"):FlightTime>=0?TEXT("观察落点"):TEXT("朝对角发球  ·  在底线左右换位可换区");
  return 112;
 }
 return -1;
}
void AAstralWalker::CourtUse(int Id)
{
 const auto At=GetActorLocation();
 if(Id==110){
  FluteVisited=true; Sfx(TEXT("pages"),FVector(-7500.,4240.,237.),.22f);
  Say(TEXT("琴匣里的夹条    吹完记得擦干银键。去网球场请沿南廊向西走，球筐在底线西端。"));return;
 }
 if(Id==111){
  HasPracticeBall=true;Sfx(TEXT("clink"),FVector(-10195.,4520.,199.),.24f);Say(TEXT("发球练习    沿白色底线走到中央，面北按 E。落点在网对面的半场。"));return;
 }
 if(Id!=112||FlightTime>=0)return;
 if(!HasPracticeBall){Say(TEXT("先去西边的小推车取球，再回南侧底线。"));return;}
 if(!TennisBall)return;
 const FVector P=At*.01;
 ShotStart=FVector(FMath::Clamp(P.X+.21,-98.9,-91.1),44.836,3.972);
 ShotSide=ShotStart.X>=-95.?-1:1;
 ShotEnd=FVector(-95.+ShotSide*2.264,27.963,1.495);
 FlightTime=0;ClearedNet=false;HitGround=false;
 Sfx(TEXT("wood1"),ShotStart*100.,.46f);
 TennisBall->SetWorldLocation(ShotStart*100.);
 TennisBall->SetVisibility(true);
}
void AAstralWalker::CourtTick(float D)
{
 if(FlightTime<0||!TennisBall)return;
 // Ball-centre launch and rebound, dimensions in metres. Stop before the fence.
 constexpr double G=9.80665, Span=1.014;
 const double H=ShotStart.Z-ShotEnd.Z;
 const double Vz=(G*.5*Span*Span-H)/Span;
 const double NetTime=Span*(ShotStart.Y-33.)/(ShotStart.Y-ShotEnd.Y);
 const auto AtTime=[&](double T){
  FVector B=FMath::Lerp(ShotStart,ShotEnd,T/Span);
  B.Z=ShotStart.Z+Vz*T-G*.5*T*T;
  return B;
 };
 FlightTime+=D;
 if(!ClearedNet&&FlightTime>=NetTime){
  const FVector Net=AtTime(NetTime);
  const double Clearance=Net.Z-.034-(1.44+.914+.156*FMath::Square((Net.X+95.)/6.395));
  ClearedNet=Clearance>0.&&FMath::Abs(Net.X+95.)<6.39;
  NetHeight=Clearance;
 }
 FVector Pos;
 if(FlightTime<Span)Pos=AtTime(FlightTime);
 else{
  if(!HitGround){
   HitGround=true;Sfx(TEXT("rug2"),ShotEnd*100.,.51f);
   const bool InBox=FMath::Abs(ShotEnd.X+95.)<4.115&&ShotSide*(ShotEnd.X+95.)>0&&ShotEnd.Y>=26.597&&ShotEnd.Y<33.;
   if(FieldWalk)UE_LOG(LogTemp,Display,TEXT("LUNA hit=1 over=%d clearance=%.4f side=%d bounce=1 inside=%d"),int(ClearedNet),NetHeight,ShotSide,int(InBox));
   Say(ClearedNet&&InBox?(ShotSide<0?TEXT("界内    左侧发球区。试试从底线另一侧发球。"):TEXT("界内    右侧发球区。可从网柱外侧绕到北半场。")):TEXT("出界"));
  }
  const double B=(G*Span-Vz)*.68;
  const double T=FMath::Min(FlightTime-Span,2.*B/G);
  Pos=ShotEnd+(ShotEnd-ShotStart)*(.69*T/Span);
  Pos.Z=ShotEnd.Z+B*T-G*.5*T*T;
  if(T>=2.*B/G){TennisBall->SetVisibility(false);FlightTime=-1;return;}
 }
 TennisBall->SetWorldLocation(Pos*100.);
}
