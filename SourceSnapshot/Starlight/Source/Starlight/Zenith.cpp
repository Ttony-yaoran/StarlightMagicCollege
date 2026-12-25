#include "AstralMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
namespace Zenith {
static constexpr double Decks[]={11.,20.34,23.43,26.52,29.61,32.70,35.46};
static const FVector Entrances[]={{-24.8,24,-1.20},{24.8,24,-1.20},{-16,53.54,-1.20},{97.32,108.95,.20}};
static const FVector Stands[]={{-86,-31,4.93},{101,-45,5.62},{-99,96,2.68},{110,122,1.31}};
static const FVector Tables[]={{3.37,3.51,20.34},{16.17,-4.03,20.34},{0,5.04,23.43},{3.39,3.94,26.52},{3.13,-2.62,29.61},{2.72,-2.43,32.70}};
static const TCHAR* Rooms[]={TEXT("二层 · 普通图书馆"),TEXT("三层 · 首席议事厅"),TEXT("四层 · 档案核验室"),TEXT("五层 · 植物标本研究室"),TEXT("六层 · 光谱实验室"),TEXT("七层 · 星象测绘室"),TEXT("星辰天台 · 观星台")};
static const TCHAR* Houses[]={TEXT("炽焰"),TEXT("符术"),TEXT("影时"),TEXT("灵愈")};
static const TCHAR* Courts[]={TEXT("炽焰  ·  黑曜石训练场"),TEXT("符术  ·  青金石院舍"),TEXT("影时  ·  影月回廊"),TEXT("灵愈  ·  玻璃温室")};
static const TCHAR* Studies[]={TEXT("火种辨识"),TEXT("符文断笔"),TEXT("影迹追读"),TEXT("生命感知")};
static constexpr double Bearings[]={-135.,-38.367,135.,41.681};
static float Phase(int i,float t){return FMath::Fmod(FMath::Max(t,0.f)/(i==1?4.7f:i==2?3.6f:i==3?4.2f:3.f),1.f);}
static bool Aligned(int i,float r){
 return i==0?(r>.36f&&r<.8f):i==1?(r<.064f||r>.931f):i==2?(r>.166f&&r<.33f):(r>.365f&&r<.623f);
}
}
int AAstralWalker::Deck()const
{
 const double H=GetActorLocation().Z*.01-.90;
 if(H<10.54)return -1;
 if(H<18.)return 0;
 if(H>=35.39)return 6;
 return FMath::Clamp(1+FMath::RoundToInt((H-20.34)/3.09),1,5);
}
int AAstralWalker::Region()const
{
 const auto P=GetActorLocation()*.01;
 if(OnMoonWalk(P))return 2;
 if(P.X< -23.64&&P.Y<51.&&(P.Y>13||P.X< -44.))return 0;
 if(P.X>23.64&&(P.Y>12.3||P.X>61.2)&&P.Y<51.)return 1;
 if(P.X< -10.&&P.Y>52.74)return 2;
 if(P.X>102.3&&P.X<138.7&&P.Y>62.&&P.Y<95.75)return 3;
 if(P.X>76.6&&P.X<91.2&&P.Y>65.43&&P.Y<83.4)return 3;
 if(P.X>95.7&&P.Y>106.32)return 3;
 return -1;
}
FString AAstralWalker::RegionName()const
{
 const int I=Region();
 const auto P=GetActorLocation()*.01;
 if(I>=0){
  FString AreaLabel=Landmark();if(!AreaLabel.IsEmpty())return AreaLabel;
  if(I==3&&P.Y<84.)return TEXT("灵愈  ·  治愈蔷薇花圃");
  if(I==1&&P.X>107.6)return P.X>128.?TEXT("符术  ·  悬浮分支研究室"):P.X>115.?TEXT("符术  ·  高空廊桥"):TEXT("符术  ·  研究室楼梯");
  if(FVector::Dist2D(P,Zenith::Stands[I])<14.)return Zenith::Courts[I];
  return FString(Zenith::Houses[I])+TEXT("  ·  跨谷廊桥");
 }
 if(P.Y< -6.)return TEXT("主楼  ·  高窗北阶");
 if(P.X>6.1&&Deck()==1)return P.X<14.?TEXT("三层  ·  首席办公廊"):TEXT("三层  ·  阶梯教室");
 return Zenith::Rooms[FMath::Clamp(Deck(),0,6)];
}
void AAstralWalker::InstallGates(UStaticMesh* Landing,UStaticMesh* Rune)
{
 if(!Landing||!Rune){UE_LOG(LogTemp,Error,TEXT("Missing lift or bridge protection"));return;}
 for(double Z:Zenith::Decks){
  auto GateMesh=AddMesh(Landing,FVector(-165,247,Z*100),true);
  auto Wall=AddBox(FVector(-165,247,Z*100+111),FVector(13,302,222),true);
  Grilles.Add(GateMesh);Crossings.Add(Wall);
 }
 for(int i=0;i<4;i++){
  auto P=Zenith::Entrances[i]*100;
  const double Heading=i==0?90.:i==1?-90.:i==2?0.:-22.2;
  auto GateMesh=AddMesh(Rune,P,true);
  GateMesh->SetWorldRotation(FRotator(0,Heading,0));
  auto Wall=AddBox(P+FVector(0,0,123),FVector(i==3?516:710,14,246),true);
  Wall->SetWorldRotation(FRotator(0,Heading,0));
  Grilles.Add(GateMesh);Crossings.Add(Wall);
  auto C=Lamp(Zenith::Stands[i]*100+FVector(0,0,53),48,1.57,3840);
  const FLinearColor Hue[]={{1,.34f,.06f},{.11f,.56f,1.f},{.69f,.24f,1.f},{.35f,1.f,.59f}};
  C->SetLightColor(Hue[i]);Cores.Add(C);
 }
 RefreshGates();
}
void AAstralWalker::RefreshGates()
{
 for(int I=0;I<Grilles.Num();I++){
  bool Open=I<7?(!Moving&&I==Dock):GatePass[I-7];
  Grilles[I]->SetVisibility(!Open);
  Crossings[I]->SetCollisionEnabled(Open?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryOnly);
 }
}
void AAstralWalker::Ride(int Level,bool Call)
{
 if(Moving||Level==Dock||Level<0||Level>6)return;
 if(!Call&&Level==6&&!Permit){
  Say(TEXT("需要导师许可  ·  在一层大厅西墙星图领取，或在二层升降台核验。"));return;
 }
 if(!Call&&Choice!=9){Say(TEXT("先站到升降台金环里。"));return;}
 Boarded=GetActorLocation();Destination=Level;CallingCar=Call;Moving=true;LiftTime=0;
 GetCharacterMovement()->StopMovementImmediately();
 if(!Call)GetCharacterMovement()->SetMovementMode(MOVE_Flying);
 RefreshGates();
 Sfx(TEXT("hoist"),Boarded,.67f);
 Say(FString(Call?TEXT("正在召回升降台    "):TEXT("前往    "))+Zenith::Rooms[Level]);
}
void AAstralWalker::MoveLift(float D)
{
 if(Turning&&Sphere){Orbit=FMath::Fmod(Orbit+D*14.8f,360.f);Sphere->SetWorldRotation(FRotator(0,Orbit,0));}
 if(!Moving)return;
 const double A=Zenith::Decks[Dock],B=Zenith::Decks[Destination];
 const float Duration=FMath::Clamp(float(FMath::Abs(A-B)*.301+.885),1.95f,8.25f);
 float Before=LiftTime;
 LiftTime+=D;
 double T=FMath::Min(1.f,LiftTime/Duration);
 double H=100.*(A+(B-A)*T*T*(3-2*T));
 const double K=FMath::Min(1.f,LiftTime/.68f);
 FVector Pos(-320,247,H);
 TurnWheels(H-1100);
 Car->SetWorldLocation(Pos);
 LiftFloor->SetWorldLocation(Pos-FVector(0,0,12));
 if(!CallingCar){
  FVector Rider=FMath::Lerp(Boarded,Pos,K*K*(3-2*K));
  Rider.Z=H+90.2;SetActorLocation(Rider,false);
 }
 if(Before<Duration*.5&&LiftTime>=Duration*.5)Sfx(TEXT("star"),Pos,.34f);
 if(T>=1.){
  Moving=false;Dock=Destination;Top=Dock==6;RefreshGates();
  if(!CallingCar)GetCharacterMovement()->SetMovementMode(MOVE_Walking);
  Sfx(TEXT("bell"),Pos,.42f);
  Say(FString(Zenith::Rooms[Dock])+(CallingCar?TEXT("    升降台已就位。"):TEXT("    从东侧金边门槛出站。")));
  CallingCar=false;
 }
}
int AAstralWalker::NearSite()
{
 auto P=GetActorLocation()*.01;
 const int Extra=NearExhibit();if(Extra>=0)return Extra;
 int L=Deck();
 if(L>=0&&P.X>-4.59&&P.X<-.055&&FMath::Abs(P.Y-2.47)<1.24&&FMath::Abs(P.Z-.90-Zenith::Decks[L])<.39){
  if(L!=Dock&&P.X> -1.65){Prompt=TEXT("召回升降台");return 40;}
  if(L==Dock&&P.X< -2.32&&P.X> -4.47&&FMath::Abs(P.Y-2.47)<1.11){
   Prompt=L==0?(Permit?TEXT("直达天台    F 上三层"):TEXT("核验观星许可    F 上三层")):TEXT("返回图书馆");
   return 9;
  }
 }
 for(int i=0;i<4;i++){
  if(!GatePass[i]&&FVector::Dist2D(P,Zenith::Entrances[i])<2.91&&FMath::Abs(P.Z-Zenith::Entrances[i].Z)<1.63){
   Prompt=FString(TEXT("核验参访登记    "))+Zenith::Houses[i]+TEXT("参访");return 60+i;
  }
  if(FVector::Dist2D(P,Zenith::Stands[i])<2.83&&FMath::Abs(P.Z-Zenith::Stands[i].Z)<1.76){
   Prompt=FString(Practicum==i?TEXT("回应    "):Solved[i]?TEXT("再试    "):TEXT("开始    "))+Zenith::Studies[i];return 54+i;
  }
 }
 if(FVector::Dist2D(P,FVector(84.962,73.453,1.79))<2.58&&P.Z<2.4){Prompt=TEXT("聆听治愈蔷薇");return 68;}
 if(FVector::Dist2D(P,FVector(83.553,68.938,1.149))<2.04&&P.Z<2.4){Prompt=TEXT("查阅花圃养护册");return 69;}
 if(FVector::Dist2D(P,FVector(134.542,-49.709,32.78))<2.02&&FMath::Abs(P.Z-32.70)<.66){
  Prompt=Elapsed-InkAt<6.0?TEXT("观察三道笔迹"):TEXT("在三种载体上同时落笔");return 72;
 }
 if(Festival&&P.Z<3.){
  for(int i=0;i<4;i++){
   if(FMath::Abs(P.X-(i%2?11.88:-11.88))<1.96&&FMath::Abs(P.X)<12.01&&FMath::Abs(P.Y-(i>=2?41.:30.))<2.07){
    static const TCHAR* Names[]={TEXT("熔心炽橙"),TEXT("星轨密语"),TEXT("月影流年"),TEXT("初雪薄荷")};
    Prompt=FString(TEXT("品尝    "))+Names[i];return 64+i;
   }
  }
 }
 if(L>0&&L<6){
  static const TCHAR* Tasks[]={TEXT("查阅四席会议簿"),TEXT("翻看讲台上的课表"),TEXT("核验禁书区申请"),TEXT("比对压制叶片"),TEXT("查看分光记录"),TEXT("校对星图记录")};
  for(int i=0;i<6;i++){
   const auto& Q=Zenith::Tables[i];
   if(FMath::Abs(P.Z-.9-Q.Z)<.53&&FVector::Dist2D(P,Q)<2.03){Prompt=Tasks[i];return i+45;}
  }
  return -1;
 }
 return Region()>=0?-1:-2;
}
void AAstralWalker::UseSite(int Id)
{
 if(Id>=83&&Id<=91){ActivateExhibit(Id);return;}
 if(Id==68){
  if(Elapsed-RoseAt>4.83f){RoseAt=Elapsed;RoseHeard=true;Sfx(TEXT("rose"),FVector(8496.2,7345.3,179),.69f);}
  Say(TEXT("治愈蔷薇    手停在花瓣上方。听，花心在一声声地应和。"));return;
 }
 if(Id==69){
  BedRead=true;Say(RoseHeard?TEXT("养护册    花朵唱完便收手。在花期只记录回声，请勿摘取。"):TEXT("养护册    从育苗床绕回中央花架。靠近开得最高的那一朵，轻轻回应。"));
  Sfx(TEXT("pages"),GetActorLocation(),.45f);return;
 }
 if(Id==72){
  if(Elapsed-InkAt<6.f)return;
  InkAt=Elapsed;InkDone=false;
  for(int k=0;k<3;k++)if(InkGlyphs[k])InkGlyphs[k]->SetVisibility(true);
  Sfx(TEXT("pages"),GetActorLocation(),.52f);
  Say(TEXT("符墨与载体    同一笔划，左纸、中石、右金属。记下它们熄灭的次序。"));return;
 }
 if(Id==40){Ride(Deck(),true);return;}
 if(Id>=64&&Id<=67&&Festival){
  Favourite=Id-64;LastTaste=Elapsed;
  static const TCHAR* Treats[]={
   TEXT("熔心炽橙    黑巧克力里藏着橙皮。连指尖都暖了。"),
   TEXT("星轨密语    海盐牛乳脆巧。符文把刚才的欢笑留在记忆里。"),
   TEXT("月影流年    薰衣草蓝莓酸奶。欢笑间，雪花慢了半拍。"),
   TEXT("初雪薄荷    开心果与薄荷。随风飘过一阵清凉。")};
  Say(Treats[Favourite]);Sfx(TEXT("star"),GetActorLocation(),.53f);return;
 }
 if(Id>=60&&Id<=63){
  int i=Id-60;GatePass[i]=true;RefreshGates();Sfx(TEXT("star"),GetActorLocation(),.55f);
  Say(FString(Zenith::Houses[i])+TEXT("    开放参访登记已核准，不计学分。其他受限设施仍须许可。"));return;
 }
 if(Id>=45&&Id<=50){
  int i=Id-45;Notes[i]=true;
  static const TCHAR* notebook[]={
   TEXT("四席会议簿    已登记古战场巡检请求。请到东侧四间办公室分别呈交，四位首席需共同开启。"),
   TEXT("一年级合班    稳焰、断笔、隐匿、生命感知。讲台后的粉笔还留着余温。"),
   TEXT("权限不足    此处只核验申请。地下密室需要喵白批准的爪印令牌。"),
   TEXT("压制记录    左侧叶脉还有水分，换一张吸水纸，明天再收存。"),
   TEXT("分光记录    调到第二道刻线。窄缝内可以分辨两条相邻的蓝线。"),
   TEXT("观测记录    旧图东北角还有空白。请在夜里到天台核对。")};
  const TCHAR* extra[]={
   TEXT("扉页    医疗部今天由灵愈师生轮值。四位首席的圆桌照旧不留座。"),
   TEXT("练习须知    风中稳焰后要听令熄灯。高温考核另行安排。"),
   notebook[2],TEXT("标本编号    新叶尚未展开。请到愈园温室观察活株的节律。"),
   TEXT("分光记录    收窄入射缝，蓝线更清晰了。请把旋钮调回原位。"),
   CopiedMarks?TEXT("记录已比对    六枚墨点和星图桌上的新记录相符。"):notebook[5]};
  Say((PageTurns[i]++%2)?extra[i]:notebook[i]);Sfx(i==2?TEXT("bell"):TEXT("pages"),GetActorLocation(),.39f);return;
 }
 if(Id<54||Id>57)return;
 int i=Id-54;
 if(Practicum!=i){
  Practicum=i;Correct=0;ExerciseStart=Elapsed;NextResponse=Elapsed+.37f;NoticeEnd=0;
  Sfx(TEXT("pages"),GetActorLocation(),.31f);return;
 }
 if(Elapsed<NextResponse)return;
 const auto Fraction=Zenith::Phase(i,Elapsed-ExerciseStart);
 bool Ok=Zenith::Aligned(i,Fraction);
 if(Ok){
  Correct++;Sfx(TEXT("star"),GetActorLocation(),.46f);
  if(Correct>=(i==3?3:2)){
   Practicum=-1;Solved[i]=true;
   const TCHAR* NotesDone[]={TEXT("右盏温度更稳。两次试火的余光都比左盏长。"),TEXT("两处断笔已经相接，蓝光重新沿线流动。"),TEXT("两道残影都穿过了上刻线。后一道追上了先前的方向。"),TEXT("三次回应后收手，幼苗自己舒展了新叶。")};
   Say(NotesDone[i]);return;
  }
  Say(i==3?TEXT("听见回应了。停手，等下一次舒展。"):TEXT("已记录第一次。等下一个周期。"));NoticeEnd=Elapsed+1.43f;
  NextResponse=Elapsed+1.48f;
 }else{
  Sfx(TEXT("pages"),GetActorLocation(),.22f);
  Say(i==3?TEXT("节律过急，停一停再试。"):TEXT("时机不对，留意器具的变化。"));NextResponse=Elapsed+.29f;NoticeEnd=Elapsed+1.32f;
 }
}
void AAstralWalker::CycleSites(float D)
{
 LiveExhibits(D);
 const float Since=Elapsed-RoseAt;
 if(RoseLight&&Since<5.34f){
  float Amount=0;
  for(float Start:{.03f,.61f,1.04f,1.76f,2.48f,3.24f}){
   float Delta=Since-Start;
   if(Delta>=0)Amount+=Delta*14.3f*FMath::Exp(-Delta*5.3f);
  }
  RoseLight->SetIntensity(Since>5.f?0.f:33.f*Amount);
 }
 float Age=Elapsed-InkAt;
 if(Age<7.5f){
  for(int k=0;k<3;k++){
   if(!InkGlyphs[k])continue;
   const float Hold=k==0?1.5f:k==1?6.f:3.f;
   const float Bright=k==0?16.f:k==1?7.f:32.f;
   InkLights[k]->SetIntensity(Bright*FMath::Clamp((Hold-Age)*2.f,0.f,1.f));
   if(Age>Hold&&InkGlyphs[k]->IsVisible()){
    InkGlyphs[k]->SetVisibility(false);
    Sfx(TEXT("star"),InkLights[k]->GetComponentLocation(),.19f);
   }
  }
  if(!InkDone&&Age>6.f){
   InkDone=true;
   if(Choice==72)Say(TEXT("试写小记    纸一秒半，金属三秒，石片六秒。久亮选石片，短促强光选金属。"));
  }
 }
 if(Practicum>=0&&FVector::Dist2D(GetActorLocation()*.01,Zenith::Stands[Practicum])>2.92){Practicum=-1;NoticeEnd=0;}
 for(int i=0;i<4;i++){
  auto C=Instruments[i];if(!C||!Cores.IsValidIndex(i))continue;
  auto A=Zenith::Stands[i];FVector P=100.*A;
  const bool Active=i==Practicum;
  float T=Zenith::Phase(i,Active?Elapsed-ExerciseStart:Elapsed+i);
  float Pulse=(1-FMath::Cos(2*PI*T))*.5f;
  const bool Good=Active&&Zenith::Aligned(i,T)&&Elapsed>=NextResponse;
  Cores[i]->SetIntensity((Good?121:27+Pulse*42)*(i==3?.226f:1.f));
  double Yaw=Zenith::Bearings[i]-90;
  auto Local=FRotator(0,Yaw,0);
  if(i==0){
   auto V=Local.RotateVector(FVector(24.1,0,0));
   P.Z+=36.1;
   C->SetWorldLocation(P+V);C->SetWorldScale3D(FVector(1,1,.63+.33*Pulse+.093*FMath::Cos(Elapsed*11.)));
   if(SecondFire){SecondFire->SetWorldLocation(P-V);SecondFire->SetWorldScale3D(FVector(1,1,.82+.43*Pulse+.056*FMath::Sin(Elapsed*13.)));}
  }else if(i==3){
   C->SetWorldLocation(P+FVector(0,0,39));C->SetWorldScale3D(FVector(.74+.27*Pulse,.74+.27*Pulse,.73+.36*Pulse));
  }else{
   P.Z+=i==1?54:52.6;
   const FVector Axis=Local.RotateVector(FVector(0,1,0));
   C->SetWorldLocationAndRotation(P,FQuat(Axis,(i==1&&Solved[1]&&!Active)?0.:-T*2*PI));
  }
 }
}
FString AAstralWalker::DestinationLine()const
{
 if(UnderTravel)return {};
 const FVector MoonAt=GetActorLocation()*.01;
 if(MoonAt.X< -43.63&&MoonAt.X> -54.59&&MoonAt.Y< -5.73&&MoonAt.Y> -16.79&&MoonAt.Z<2.){
  if((StationChecks&448)==448)return TEXT("穿过东侧麦穗拱门回餐厅，沿墙到传菜台    /    木盘在长桌上");
  return TEXT("中央是烹饪阵，面包炉在西墙    /    走向南窗可以核对糖盐砝码");
 }
 if(MoonAt.X< -39.&&MoonAt.X>= -43.63&&MoonAt.Y< -4.&&MoonAt.Y> -16.79&&MoonAt.Z<2.)
  return TEXT("沿西墙传菜台向北，穿过麦穗铜拱去后厨    /    木盘在长桌上");
 if(MoonAt.X< -87.7&&MoonAt.Y< -28.&&MoonAt.Z>6.21&&FVector::DistSquared2D(MoonAt,FVector(-104,-44,0))<16.91*16.91){
  if(MoonAt.Z>38.16)return TEXT("黑曜石祭坛    /    入门处读试炼告示，沿西侧原梯下楼");
  if(MoonAt.Z>29.84)return TEXT("沿环廊看结界记录台    /    由西梯继续上行至试炼厅");
  if(MoonAt.Z>22.12)return TEXT("查看量表    /    南拱门通往露台，沿西梯上行去观测环");
  if(MoonAt.Z>14.83)return TEXT("查看护具    /    穿过西侧拱门，沿石阶上行去量室");
  return TEXT("西梯    /    在长窗前折返，第二处平台通往护具整备室");
 }
 if(MoonAt.Z>8.72&&MoonAt.Y< -19.72&&MoonAt.Y> -47.3&&MoonAt.X> -61.9&&MoonAt.X< -20.){
  if(DragonScope)return TEXT("护炉塔    /    鼠标观察    /    E 或 Esc 放下测角镜");
  return MoonAt.Z>16.8?TEXT("上层东拱通往观龙台    /    靠近铜镜按 E"):TEXT("回火工坊    /    绕过试验炉，循双折楼梯上行");
 }
 if(MoonAt.Z>8.73&&MoonAt.Z<11.9&&MoonAt.Y< -28.&&MoonAt.Y> -47.3&&MoonAt.X<= -61.9&&MoonAt.X> -76.)
  return TEXT("工坊上层    /    在高窗边右转，过拱廊去护炉塔");
 if(InsideWell(MoonAt)){
  if(ArcRecord[19]){
   if(MoonAt.Y> -10.51&&MoonAt.Z< -26.)return TEXT("已核对刻痕    /    由北面双柱之间的石拱门离开遗址");
   if(MoonAt.Y< -18.8)return TEXT("沿两圈铜扶手上行    /    顶层红色圆毯通往南侧长阶");
   return MoonAt.Z< -25.?TEXT("向北走到石廊尽头    /    右转再左转，登阶返回"):TEXT("沿长阶向南上行    /    穿过四席封门回到一层");
  }
  if(MoonAt.Y< -18.8)return TEXT("沿铜边扶手下行两圈    /    井底朝南穿过石拱门    /    M 查看平面图");
  if(MoonAt.Y< -10.5)return TEXT("北面是悬钟井    /    旧战场由南面进入    /    四处界碑在遗址四角");
  return FieldMarks==15?TEXT("封印锚点旁核对刻痕    /    向北从原拱门返回"):TEXT("沿圆环检查四方旧界碑    /    保持封印完整");
 }
 if(MoonAt.X>107.4&&MoonAt.X<127.4&&MoonAt.Y< -54.1&&MoonAt.Z>25.41)
  return TEXT("主厅看记录    /    东室找回路    /    回到主厅调整    /    北室验证");
 if(MoonAt.X< -114.&&MoonAt.Y>107.2&&MoonAt.Z<7.2)return TEXT("横轨灯    /    柱后标志    /    镜前银蛾    /    测时器");
 if(MoonAt.X>46.2&&MoonAt.X<61.5&&MoonAt.Y< -5.30&&MoonAt.Y> -20.4&&MoonAt.Z<4.15)
  return TEXT("内窗遮板可推合    /    资料柜保持锁闭    /    来访请沿原廊返回");
 if(MoonAt.Z>20.97&&MoonAt.Z<21.9&&MoonAt.X< -6.15&&MoonAt.X> -13.15)return TEXT("北窗取样    /    西墙对照旧抄件    /    南窗登记异文");
 if(MoonAt.Z>20.97&&MoonAt.Z<21.9&&MoonAt.X>6.45&&MoonAt.X<13.5&&FMath::Abs(MoonAt.Y)<5.4)
  return !Notes[0]?TEXT("先在议事厅南侧的会议簿登记巡检"):Chiefs==15?TEXT("四席已齐    /    去一层北阶右侧封门"):FString::Printf(TEXT("依次向两侧办公室呈交    /    已收到 %d 份批注"),int((Chiefs&1)+((Chiefs>>1)&1)+((Chiefs>>2)&1)+((Chiefs>>3)&1)));
 if(MoonAt.X>115.5&&MoonAt.Y>96.55&&MoonAt.Y<117.2&&MoonAt.Z<3.75&&GatePass[3])return TEXT("封闭标本    /    对照药瓶    /    伴生苗床    /    修复簿");
 if(MoonAt.X> -80.1&&MoonAt.X< -57.&&MoonAt.Y< -33.5&&MoonAt.Y> -60.&&MoonAt.Z>6.94&&GatePass[0])return TEXT("名册与护臂    /    工作间压头    /    登阶到焰色灯台");
 if(OnMoonWalk(MoonAt)){
  if(MoonAt.X< -83.85&&MoonAt.Y<52.05){
   if(MoonAt.Y<33.)return TEXT("沿网柱外侧绕行    /    南端门洞通往露台南廊");
   return HasPracticeBall?TEXT("站在南侧白线后朝北按 E    /    在中线两侧练习对角发球"):
    TEXT("西侧的黄铜推车上有练习球    /    回南端白线后发球");
  }
  if(MoonAt.Y<53.)return TEXT("露台北面放着长笛匣    /    南口出去向西是网球场");
  return TEXT("南廊    /    西端进网球场    /    月纹亭内看长笛    /    东端下阶返回影时桥");
 }
 if(FVector::Dist2D(MoonAt,FVector(-67.845,68.54,0.))<7.5)return TEXT("桥面北侧的短阶通影月露台和网球场    /    沿主桥继续去影时院    /    M 路线图");
 if(Downstairs)return TEXT("北端查封签    /    东厅对目录    /    南侧铜笼原路上行    /    M 位置图");
 if(GetActorLocation().Z>2360&&GetActorLocation().Z<2535&&GetActorLocation().Y>287&&FMath::Abs(GetActorLocation().X)<901){
  if(GateReady)return TEXT("南墙隐门内转向西侧，铜笼按 E 下行    /    北阶返回上层");
  return PawPermit?TEXT("南墙正中按 E 核验爪印令牌"):TEXT("地下目录须单独申请    /    一层东翼投信、按铃、领签后去办公室");
 }
 if(Moving)return CallingCar?TEXT("等候升降台    /    请勿倚靠门栅"):FString();
 if(Choice==9){
  if(Dock==6)return TEXT("E  返回二层     G  下到七层     出站向北前往观星台");
  return Dock==0?TEXT("F  上三层     E  观星台     站在金环内选择目的地"):TEXT("F  上一层     G  下一层     E  返回二层     离开金环后向北可走楼梯");
 }
 if(Practicum>=0){
  const TCHAR* Directions[]={TEXT("右侧火种升至高处时按 E 试火"),TEXT("十字笔画接回上方双环时按 E 接笔"),TEXT("残影的亮端转到正上方时按 E 记下方位"),TEXT("幼苗完全舒展时轻按 E，收拢时停手")};
  auto T=Zenith::Phase(Practicum,Elapsed-ExerciseStart);
  bool Good=Zenith::Aligned(Practicum,T)&&Elapsed>=NextResponse;
  return FString::Printf(TEXT("%s    ·    %s    %d / %d    Esc 收起"),Directions[Practicum],Good?TEXT("现在"):TEXT("观察"),Correct,Practicum==3?3:2);
 }
 int House=HouseInterior();
 if(House>=0){
  static const TCHAR* Guides[]={TEXT("沿连廊进宿舍，折返两层去烘衣间"),TEXT("穿过装订室，走到庭院另一侧上楼校印"),TEXT("乐室旁上楼，沿长廊找窗边投诉簿"),TEXT("沿花井楼梯上行，去藤廊尽头看轮值册")};
  return FString(HouseWork[House]?TEXT("已留意本院寝室的日常    /    沿楼梯返回"):Guides[House])+TEXT("    /    M  室内路线");
 }
 if(Region()>=0){
  int i=Region();
  auto Name=Landmark();
  if(i==1&&Programmed&&!Sites[2])return SensorReady?TEXT("条件已接通    /    走回符文计算机，让入口刻线感知脚步"):TEXT("感应条件    /    往入口退三步，离开桌边的刻线");
  if(!Name.IsEmpty()){
   if(Name.Contains(TEXT("炽星塔")))return TEXT("誓印台取火    /    西侧拱门入塔，东侧石阶通向露天祭坛");
   if(Name.Contains(TEXT("时间镜")))return TEXT("第一道阶梯通向时间镜    /    对镜按 E，再侧身移动");
   if(Name.Contains(TEXT("符文立方")))return TEXT("沿灯列走到符文计算机    /    原路返回梯顶，向东过桥到研究室");
   return TEXT("靠近器具时按 E 互动    /    M 查看四院方位    /    沿原路返回");
  }
  if(i==3&&GetActorLocation().Y<8400.)return TEXT("听花架上的蔷薇唱歌    /    绕到另一侧查看育苗床");
  if(i==1&&GetActorLocation().X>10760.)return TEXT("沿楼梯向上    /    顶层西侧符文立方，东面高桥通向悬浮研究室");
  if(i==1&&Solved[1])return TEXT("断笔已接好    /    绕到书架后的侧门，可沿楼梯前往悬浮研究室");
  if(!GatePass[i])return TEXT("在桥头星环登记参访，获准后沿路前行");
  if(i==0&&Solved[0])return TEXT("从训练台右侧进塔底厅，取火后沿石阶上祭坛");
  if(i==2&&Solved[2])return TEXT("从水榭向东去钟塔与错层楼梯，第一处平台通往时间镜");
  if(i==3&&Solved[3])return TEXT("喷泉外廊通往蔷薇花圃和临园宿舍，沿廊绕行寻找侧门");
  return FString(Zenith::Studies[i])+(Solved[i]?TEXT("已完成    /    沿原路返回广场"):TEXT("    /    前往厅内中央操作台，右键可细看"));
 }
 const auto At=GetActorLocation()*.01;
 if(Festival&&At.Y>11.&&At.Y<53.&&FMath::Abs(At.X)<24.)return TEXT("星辉圣诞冰淇淋节    /    到各院摊位按 E 品尝    /    B 结束    ·    仅本机体验");
 if(CopiedMarks&&!Festival&&At.Y>11.&&At.Y<53.&&FMath::Abs(At.X)<24.)return TEXT("走到五芒星中央按 B    /    查看星图与国际冰淇淋协会收到的星际信号");
 if(Deck()>0&&Deck()<6)return TEXT("北侧折返楼梯连通三至七层    /    西南金环可召回升降台    /    M 楼层图");
 return {};
}
