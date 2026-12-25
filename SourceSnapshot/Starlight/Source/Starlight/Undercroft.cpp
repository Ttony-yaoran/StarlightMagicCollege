#include "AstralMode.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

int AAstralWalker::HouseInterior()const
{
 const auto P=GetActorLocation()*.01;
 if(P.X< -106.2&&P.X> -137.4&&P.Y< -14.6&&P.Y> -44.8&&P.Z>3.2&&P.Z<15)return 0;
 if(P.X>105.9&&P.X<124.9&&P.Y> -34.1&&P.Y< -2.1&&P.Z>5.39&&P.Z<12)return 1;
 if(P.X< -112.3&&P.X> -127.97&&P.Y>86.43&&P.Y<107.3&&P.Z>1.36&&P.Z<9)return 2;
 if(P.X>118.6&&P.X<137.42&&P.Y>69.7&&P.Y<89.7&&P.Z>0.12&&P.Z<8)return 3;
 return -1;
}

FString AAstralWalker::UnderName(const FVector& P)const
{
 if(P.Z< -18.)return TEXT("地下古战场  ·  常封");
 if(UnderTravel||((GateReady||FieldViews)&&P.X> -9.04&&P.X< -6.41&&P.Y>4.24&&P.Y<6.76&&P.Z<26.&&P.Z> -12.1))return TEXT("档案塔  ·  铜索升降笼");
 if(P.Z< -3.)return P.X> -1.61?TEXT("地下密室  ·  封存档案库"):TEXT("地下密室  ·  禁书区");
 if(P.Y>4.88&&P.Y<6.76&&P.Z>24.&&P.Z<25.5&&P.X> -9.&&P.X<1.5)return TEXT("四层  ·  隐门后的连桥");
 for(const auto& KV:Workpoints)
  if(FMath::Abs(P.Z-.90-KV.Value.Z)<1.18&&FVector::Dist2D(P,KV.Value)<5.9)return ShelfNames.FindRef(KV.Key);
 int I=HouseInterior();
 if(I==0)return P.Z>10.77?TEXT("炽焰宿舍  ·  烘衣层"):P.Z>6.7?TEXT("炽焰宿舍  ·  寝室层"):TEXT("炽焰宿舍  ·  耐火连廊");
 if(I==1)return P.Z>8.2?TEXT("符术宿舍  ·  校印层"):TEXT("符术宿舍  ·  装订与起居");
 if(I==2)return P.Z>4.84?TEXT("影时宿舍  ·  二层寝室"):TEXT("影时宿舍  ·  临窗乐室");
 if(I==3)return P.Z>3.61?TEXT("临园宿舍  ·  藤廊与寝室"):TEXT("临园宿舍  ·  花井与洗衣间");
 return FString();
}

int AAstralWalker::UnderAction(const FVector& P)
{
 for(const auto& KV:Workpoints){
  if(FMath::Abs(P.Z-.90-KV.Value.Z)<.53&&FVector::Dist2D(P,KV.Value)<1.54){
   Prompt=ShelfPrompts.FindRef(KV.Key);return KV.Key;
  }
 }
 if(Invited&&StampRead&&LetterSorted&&P.Z<1.93&&P.Z>0.&&FVector::Dist2D(P,FVector(11.99,-8,0))<1.83){
  Prompt=PawPermit?TEXT("核对喵白的批语"):!Applied?TEXT("向喵白申请查阅地下目录"):Elapsed-SealTime<3.6f?TEXT("申请待批"):TEXT("查收喵白的批复");
  return Applied?100:99;
 }
 if(GateReady&&P.Y>4.51&&P.Y<6.49&&FMath::Abs(P.X+7.7)<.97&&FMath::Abs(P.Z-.90-(Downstairs?-12.:23.43))<.36){
  Prompt=Downstairs?TEXT("返回四层隐门"):TEXT("降至地下密室");return 101;
 }
 if(P.Z< -3.0){
  if(PawPermit&&P.Z< -10.6){
   if(FVector::Dist2D(P,FVector(-7.7,-5.6,0))<2.02){Prompt=TEXT("查阅《时蚀抄本》封签");return 102;}
   if(FVector::Dist2D(P,FVector(4.68,0,0))<2.03){Prompt=TEXT("比对档案移交号");return 103;}
   if(FVector::Dist2D(P,FVector(-10.52,3.61,0))<1.79){Prompt=TEXT("辨认四席封印拓样");return 104;}
  }
  return -1;
 }
 if(FMath::Abs(P.Z-24.33)<.53&&P.Y>3.06&&P.Y<6.5&&FMath::Abs(P.X)<1.9){
  if(GateReady)return -1;
  Prompt=PawPermit?TEXT("嵌入喵白的爪印令牌"):TEXT("核验禁书区许可");return 47;
 }
 return -2;
}

void AAstralWalker::UnderUse(int Id)
{
 const auto At=GetActorLocation();
 if(Id>=95&&Id<=98&&Workpoints.Contains(Id)){
  HouseWork[Id-95]=true;
  static const TCHAR* Sound[]={TEXT("coalnotes"),TEXT("quillnotes"),TEXT("stringnotes"),TEXT("rainnotes")};
  Sfx(Sound[Id-95],At,.54f);Say(ShelfTexts.FindRef(Id));return;
 }
 if(Id==99&&Invited&&StampRead&&LetterSorted){
  if(!Status[0]){Say(TEXT("喵白正在巡查，请等她回来当值再提交申请。"));return;}
  Applied=true;SealTime=Elapsed;Sfx(TEXT("quillnotes"),At,.53f);
  Say(TEXT("已提交查阅申请，稍候回书桌收取批复。回执不具通行效力。"));return;
 }
 if(Id==100&&Applied){
  if(!PawPermit&&(Elapsed-SealTime<3.6f||!Status[0])){
   Say(Status[0]?TEXT("申请待批，请稍候。"):TEXT("喵白不当值，批复暂缓。"));return;
  }
  PawPermit=true;Sfx(TEXT("star"),At,.55f);
  Say(TEXT("喵白批复    准入地下两库，限查封签和移交目录。持爪印令牌去四层南墙。"));return;
 }
 if(Id==47){
  Notes[2]=true;
  if(!PawPermit){Denied=true;Say(TEXT("封印未解。需向喵白申请爪印令牌。东翼投信、按铃、领签后去办公室。"));Sfx(TEXT("pages"),At,.43f);return;}
  if(!GateReady){
   GateReady=true;Sfx(TEXT("bronzechain"),At,.62f);
   Say(TEXT("爪印吻合。过隐门右转，走到铜笼正中。古战场仍封印。"));
  }
  return;
 }
 if(!PawPermit||!GateReady)return;
 if(Id==101&&!UnderTravel){
  const FVector Expected(-770.,550.,Downstairs?-1200.:2343.);
  const bool Present=!ArchiveCar.IsEmpty()&&ArchiveCar[0]->GetComponentLocation().Equals(Expected,.5)&&BrassFloor->GetComponentLocation().Equals(Expected-FVector(0,0,12),.5);
  if(FieldWalk){
   UE_LOG(LogTemp,Display,TEXT("FLOW cage aligned=%d downstairs=%d"),int(Present),int(Downstairs));
   if(!Present){Failed=true;return;}
  }
  RideOrigin=At;TravelTime=0;UnderTravel=true;
  GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->SetMovementMode(MOVE_Flying);
  Sfx(TEXT("bronzechain"),At,.64f);
  Say(Downstairs?TEXT("升至四层。出笼向东再左转。"):TEXT("下行。落锁后面向北，封存档案库在禁书区东侧。"));return;
 }
 if(Id==102){ReadCase=true;Say(TEXT("《时蚀抄本》    封蜡无损。权限仅供查验封签，原本不得启阅。"));}
 if(Id==103){ReadRoll=true;Say(ReadCase?TEXT("移交号与封签吻合。此处留存移交记录，抄本仍在西厅。"):TEXT("移交簿    请先到西厅尽头查对封签。"));}
 if(Id==104){CheckedSeal=true;Say(TEXT("封印拓样    战场须四首席共同开启。可到三层会议簿登记，入口在一层北阶东侧。"));}
 Sfx(Id==104?TEXT("stringnotes"):TEXT("pages"),At,.53f);
}

void AAstralWalker::UnderTick(float D)
{
 if(Applied){
  bool Show=!PawPermit&&Status[0]&&Elapsed-SealTime>=3.6f;
  for(auto& Shape:PawCards)if(Shape->IsVisible()!=Show)Shape->SetVisibility(Show);
  PawSign->SetIntensity(Show?63.f:0.f);
 }
 if(GateReady&&Slide<1){
  Slide=FMath::Min(1.f,Slide+D/1.65f);
  auto Offset=FVector(-359*FMath::SmoothStep(0.f,1.f,Slide),0,0);
  for(auto& Shape:StoneDoors)Shape->SetWorldLocation(Offset);
  PawBarrier->SetWorldLocation(FVector(0,449,2481)+Offset);
 }
 if(D>0&&!UnderTravel)return;
 TravelTime+=D;
 double U=FMath::Clamp(double(TravelTime)/8.92,0.,1.);
 double F=U*U*(3-2*U);
 const double Height=2343.-3543.*(Downstairs?1.-F:F);
 auto Base=FVector(-770,550,Height);
 for(auto& Shape:ArchiveCar)Shape->SetWorldLocation(Base);
 BrassFloor->SetWorldLocation(Base-FVector(0,0,12));
 UnderLight->SetWorldLocation(Base+FVector(0,0,213));
 if(!UnderTravel)return;
 auto Seat=FMath::Lerp(RideOrigin,Base,FMath::SmoothStep(0.,.76,double(TravelTime)));
 Seat.Z=Height+90.2;SetActorLocation(Seat,false);
 if(U>=1.){
  Downstairs=!Downstairs;UnderTravel=false;
  GetCharacterMovement()->SetMovementMode(MOVE_Walking);
  Sfx(TEXT("bell"),Base,.44f);
  Say(Downstairs?TEXT("落锁。走出北门，封签在前方，向右可入档案库。"):TEXT("四层。出东口穿过连桥，左转返回。"));
 }
}
