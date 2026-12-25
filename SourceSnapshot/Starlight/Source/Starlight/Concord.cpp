#include "AstralMode.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

namespace ArcHall
{
 static const TCHAR* Signatures[]={TEXT("姚尔"),TEXT("马舒羽"),TEXT("刘玄希"),TEXT("沈惟")};
 static const TCHAR* Opinions[]={
 TEXT("姚尔同意巡检。只看外圈遗迹，不触碰封印锚点。"),
 TEXT("马舒羽同意巡检。以北门铜钟定位，切勿追随重影。"),
 TEXT("刘玄希同意巡检。记录刮痕，勿补写缺失的符文。"),
 TEXT("沈惟同意巡检。残留魔力会放大血脉代价，如有不适请原路撤离。")};
 static const TCHAR* ClassPrompts[]={TEXT("隔着玻璃辨认晦斑"),TEXT("比较两瓶不同次序的魔药"),TEXT("将伴生苗移到枯茎旁"),TEXT("核对共生修复簿"),
 TEXT("翻开烈焰锻造术名册"),TEXT("察看护臂的嵌纹槽"),TEXT("合下符纹压头"),TEXT("用焰色灯给观测廊发信号")};
 static const FVector Work[]={{119.772,109.802,.2},{126.83,110.044,.2},{131.491,103.717,.2},{135.297,105.442,.2},{-76.70674,-48.13239,6.383},{-67.57684,-51.39605,6.383},{-66.45494,-37.54983,6.383},{-74.13448,-43.10527,9.983}};
 static const TCHAR* Report[]={TEXT("露光落在封闭的叶脉上，晦斑边缘泛起灰绿。去下一室比较两瓶试样。"),TEXT("两瓶配方相同。先引露光的一瓶保持水绿色，另一瓶的紫光时断时续。"),
 TEXT("伴生苗滑到枯茎旁。两束叶脉的光连起来了，去看窗边轮值簿。"),TEXT("修复簿    前两次夜间记录仍有断光，今日保留支护，交下一班继续观察。"),
 TEXT("二年级本院选修，需先通过基础控火考核。访客可观摩护具试片演示。"),TEXT("火光下，护臂内侧的槽口浅了一线。到工作间试合符纹压头。"),
 TEXT("试片的印痕在接缝处连成一线。上楼到观测廊，试试焰色灯。"),TEXT("灯火一长两短，隔着护栏也能看见。名册上的练习到此结束。")};
}
bool AAstralWalker::InsideWell(const FVector& P)const
{
 if(!JointOpening||P.Z< -29.4||P.Z>2.61)return false;
 return (P.Y< -8.44&&P.Y> -31.42&&P.X> -9.21&&P.X<3.68)||(P.Z< -26.&&P.SizeSquared2D()<16.*16.);
}
FString AAstralWalker::ArcName(const FVector& P)const
{
 if(P.X>107.4&&P.X<127.4&&P.Y< -54.1&&P.Y> -78.9&&P.Z>25.41)return TEXT("符术  ·  悬空调试辅塔");
 if(P.X< -114.&&P.X> -138.&&P.Y>107.2&&P.Y<131.&&P.Z<7.2)return TEXT("影时  ·  光影与时序观测塔");
 if(P.X>46.2&&P.X<61.5&&P.Y< -5.30&&P.Y> -20.4&&P.Z<4.15)return TEXT("东翼  ·  心理医疗部");
 if(P.X< -6.1&&P.X> -13.1&&P.Z>20.74&&P.Z<22.8&&P.Y> -3.8&&P.Y<2.89)return TEXT("三层  ·  西翼校勘室");
 if(InsideWell(P)||(FieldViews&&P.Z< -25.)){
  if(P.Z< -26.&&P.Y> -10.57)return TEXT("地下古战场  ·  四元封印遗址");
  return P.Y< -18.8?TEXT("主楼地底  ·  悬钟井"):TEXT("北阶  ·  巡检通道");
 }
 if(P.X>115.5&&P.X<140.4&&P.Y>96.55&&P.Y<117.2&&P.Z<3.75)
  return P.X<123.8?TEXT("灵愈  ·  毒理与净化术"):P.X<130.4?TEXT("灵愈  ·  魔药调配学"):TEXT("灵愈  ·  魔植共生修复");
 if(P.X> -80.1&&P.X< -57.&&P.Y< -33.5&&P.Y> -60.&&P.Z>6.94)
  return P.Z>10.2?TEXT("炽焰  ·  焰色信号观测廊"):P.Y< -44.?TEXT("炽焰  ·  烈焰锻造教室"):TEXT("炽焰  ·  护具嵌纹工房");
 return FString();
}
int AAstralWalker::ArcAction(const FVector& P)
{
 using namespace ArcHall;
 static const FVector Extra[]={{110,-61.5,25.95},{121.5,-63.85,25.95},{115.15,-64.6,25.95},{112.67,-70.8,25.95},
 {-117.34035,111.19955,1.44},{-120.18116,112.75730,1.44},{-128.17244,115.66141,1.44},{-127.04726,122.77839,1.44},
 {50,-10.35,0},{52.14,-12.41,0},{50.1,-16.45,0},{57.01,-12.15,0}};
 static const TCHAR* Prompts[]={TEXT("查看门扇故障记录"),TEXT("追踪误触发的符纹"),TEXT("调整来访感应条件"),TEXT("核验缩尺门的响应"),TEXT("拉下横轨灯的扳杆"),TEXT("标出遮蔽点和退路"),TEXT("辨一辨银蛾的镜像"),TEXT("对照三座测时器"),TEXT("查看高阶选修公告"),TEXT("合上内窗遮板"),TEXT("查看资料柜的封缄"),TEXT("确认会谈席已清空")};
 for(int i=0;i<12;i++){
  const auto& Spot=Extra[i];
  if((i<8&&!GatePass[1+i/4])||FMath::Abs(P.Z-.90-Spot.Z)>.551||FVector::DistSquared2D(P,Spot)>2.273)continue;
  Prompt=i==9&&PrivacyBlind?TEXT("重新打开内窗遮板"):Prompts[i];return 142+i;
 }
 if(P.X< -8.04&&P.X> -11.15&&P.Z>20.74&&P.Z<22.8&&P.Y> -3.31&&P.Y<2.36){
  if(P.Y< -1.157){Prompt=TEXT("取书页对照样");return 154;}
  if(P.Y>.464){Prompt=TEXT("在勘校簿登记异文");return 156;}
  if(P.X< -9.267){Prompt=TEXT("核对六面转轮书架上的旧抄件");return 155;}
 }
 if(P.Z< -26.&&InsideWell(P)){
  for(int i=0;i<4;i++){
   FVector S(i>=2?5.495:-5.495,(i==1||i==2)?5.495:-5.495,0);
   if(FVector::Dist2D(P,S)<1.931){Prompt=TEXT("查验旧界碑上的刻痕");return 135+i;}
  }
  if(P.SizeSquared2D()<5.18){Prompt=TEXT("从裂隙边核对四处刻痕");return 139;}
 }
 if(InsideWell(P))return -1;
 if(P.Z>.38&&P.Z<1.39&&P.X>.43&&P.X<3.22&&P.Y< -6.92&&P.Y> -8.91&&!JointOpening){
  Prompt=Chiefs==15?TEXT("请四位首席共同开启北阶封门"):TEXT("核验古战场巡检权限");return 134;
 }
 if(P.Z>20.84&&P.Z<21.69&&FMath::Abs(P.Y)>1.655&&FMath::Abs(P.Y)<3.93&&P.X>7.46&&P.X<12.33){
  int i=(P.Y>0?1:0)+(P.X>9.94?2:0);
  Prompt=FString(Signatures[i])+((Chiefs&(1<<i))?TEXT("  ·  查看批注"):(SentSeats&(1<<i))?TEXT("  ·  等候批示"):TEXT("  ·  敲门呈交巡检请求"));
  return 130+i;
 }
 for(int i=0;i<8;i++){
  if(!GatePass[i<4?3:0]||FMath::Abs(P.Z-.90-Work[i].Z)>.541||FVector::DistSquared2D(P,Work[i])>2.935)continue;
  Prompt=i==2&&ArcRecord[i]?TEXT("观察两束叶脉"):ClassPrompts[i];return 120+i;
 }
 return -2;
}
void AAstralWalker::ArcUse(int Id)
{
 using namespace ArcHall;
 if(Id>=142&&Id<=153){
  static const TCHAR* ResponseLine[]={TEXT("故障簿    无人经过，门却一直开合。去东室查前一次动作的回流。"),TEXT("追踪台    门扇每次移动都会再次点亮触发纹。回主厅调整来访感应。"),
  TEXT("回路已改接来访纹。现在每次来访只触发一次。请到北室查看缩尺门。"),TEXT("缩尺门已经开启，回路没有再次触发。此处只供课堂演示。"),
  TEXT("遮光灯沿横轨移动。留意立柱影子和侧边的亮线。"),TEXT("柱后标记始终避开亮线。侧廊就在左手边。"),
  TEXT("只有支针连着底座的那一只银蛾是实物。其余的影像在镜后。"),TEXT("十二时整、十二时零七、十二时零七。偏差出现在前两具钟之间。"),
  TEXT("职位公告    高阶选修魔法疗愈心理学的学生可申请心理医疗部职位。"),TEXT("内窗已遮蔽，公共急诊通路保持畅通。"),
  TEXT("封缄完好。来访记录由当值人员保管，未开启资料柜。"),TEXT("会谈席    杯垫已换好，桌面没有留下姓名。")};
  if((Id>142&&Id<=145&&!ArcRecord[Id-121])||(Id==147&&!ArcRecord[26])){Say(TEXT("请从前一处的记录开始，完成观察后再试。"));return;}
  ArcRecord[Id-120]=true;
  if(Id==146)BeamTime=0;
  if(Id==151)PrivacyBlind=!PrivacyBlind;
  Say(Id==151&&!PrivacyBlind?TEXT("内窗重新打开。"):ResponseLine[Id-142]);
  UE_LOG(LogTemp,Display,TEXT("CONCORD lesson=%d private=%d"),Id,int(PrivacyBlind));
  return;
 }
 if(Id>=154&&Id<=156){
  if(Id>154&&!ArcRecord[Id-121]){Say(TEXT("先去北窗取对照样，再到西墙的转轮书架前查校。"));return;}
  if(Id==155&&WheelPhase<0&&ReadingWheel&&!ReadingTrays.Contains(nullptr))WheelPhase=0;
  ArcRecord[Id-120]=true;
  Say(Id==154?TEXT("北窗    纸上是同一段校史的两种抄法。到转轮书架前看看上下行。"):Id==155?TEXT("中间一行有笔画向下溢出。旧抄件多了一列窄窄的旁注。去南窗登记。"):TEXT("勘校簿    标出旁注的位置，暂不并入正文。对照样归回北窗抽屉。"));
  return;
 }
 if(Id>=120&&Id<=127){
  int i=Id-120;
  if(!GatePass[i<4?3:0])return;
  if((i==2||i==3||i==6||i==7)&&!ArcRecord[i-1]){Say(i<=3?TEXT("请按入口、对照台、共生苗床、修复簿的顺序观察。"):TEXT("先观摩护臂，再在试片上合纹，最后去二层。"));return;}
  if(i==2&&!ArcRecord[i])LeafTime=0;
  if(i==6)PressTime=0;
  if(i==7)BeaconTime=0;
  if(i!=7)ClassLights[i]->SetIntensity(i==6?38.f:17.f);
  ArcRecord[i]=true;Say(ArcHall::Report[i]);
  UE_LOG(LogTemp,Display,TEXT("CONCORD workshop=%d garden=%d forge=%d"),Id,int(Sapling!=nullptr),int(DieHead!=nullptr));return;
 }
 if(Id>=130&&Id<=133){
  const int i=Id-130;
  if(!Notes[0]){Say(TEXT("请先在三层议事厅会议簿登记巡检事由。"));return;}
  if(Chiefs&(1<<i)){Say(Opinions[i]);return;}
  if(!(SentSeats&(1<<i))){SentSeats|=1<<i;ReplyTime[i]=Elapsed+1.03f+.14f*i;ArcRecord[Id-120]=true;}
  Say(FString(TEXT("已向"))+Signatures[i]+TEXT("呈交，等候批示。"));return;
 }
 if(Id==134){
  if(!Notes[0]||Chiefs!=15||SentSeats!=15){
   SealDeclined=true;
   UE_LOG(LogTemp,Display,TEXT("CONCORD refused chiefs=%d sent=%d paw=%d"),Chiefs,SentSeats,int(PawPermit));
   Say(TEXT("常封。爪印令牌不能开启此门。三层会议簿登记后，须由四位首席共同开启。"));return;
  }
  if(Concord&&ConcordStop&&!JointOpening){
   JointOpening=true;JointTime=0;ArcRecord[14]=true;
   UE_LOG(LogTemp,Display,TEXT("CONCORD opening chiefs=%d sent=%d paw=%d"),Chiefs,SentSeats,int(PawPermit));
   Say(TEXT("姚尔、马舒羽、刘玄希、沈惟共同开门。沿井梯下行。血脉反噬会在遗址放大。"));
  }
  return;
 }
 if(Id<135||Id>139||!JointOpening||Chiefs!=15)return;
 if(Id==139){
  if(FieldMarks!=15){Say(TEXT("先查验四角旧界碑，勿越过中心的封印。"));return;}
  Say(TEXT("四道刻痕同向，唯独立约者的名字被刮去。保留缺口，不补写。由北拱门循阶返回。"));
 }else{
  static const TCHAR* Legends[]={TEXT("西北    铜片背面留着荆棘的压痕。血脉代价在此放大，不宜停留。"),TEXT("西南    同一刻度有两道重影。入口在北，勿跟随浮动的指针。"),
   TEXT("东南    残缺的石板下，藤蔓仍护着一道细小的裂痕。"),TEXT("东北    刻文的笔画在名字前突然中断，刮痕比周围更新。")};
  FieldMarks|=1<<(Id-135);Say(Legends[Id-135]);
 }
 ArcRecord[Id-120]=true;
 UE_LOG(LogTemp,Display,TEXT("CONCORD field=%d records=%d"),Id,FieldMarks);
}
void AAstralWalker::ArcTick(float D)
{
 if(WheelPhase>=0.f){
  WheelPhase=FMath::Min(WheelPhase+D,1.72f);
  const double Angle=60.*(ScrollNumber+FMath::SmoothStep(0.f,1.72f,WheelPhase));
  const FRotator Motion(Angle,0.,0.);
  const FVector Pivot(-1156.1,-45.2,2165.3);
  ReadingWheel->SetWorldLocationAndRotation(Pivot-Motion.RotateVector(Pivot),Motion);
  // Free pivots keep the six trays level as the toothed wheel rotates.
  for(int i=0;i<6;i++){
   const FVector Radius=FRotator(i*60.,0.,0.).RotateVector(FVector(86.6,0.,0.));
   ReadingTrays[i]->SetWorldLocation(Motion.RotateVector(Radius)-Radius);
  }
  if(WheelPhase>=1.72f){
   ScrollNumber=(ScrollNumber+1)%6;WheelPhase=-1;
   UE_LOG(LogTemp,Display,TEXT("CONCORD bookwheel tray=%d"),ScrollNumber);
  }
 }
 if(Trainer){
  const double Target=ArcRecord[25]?1.:(ArcRecord[22]&&!ArcRecord[24])?.5-.5*FMath::Cos(Elapsed*3.26):0.;
  if(FMath::Abs(DoorDemo-Target)>.0001){
   DoorDemo=FMath::FInterpConstantTo(DoorDemo,float(Target),D,1.54f);
   Trainer->SetWorldLocation(FVector(11267+96*DoorDemo,-7242,2737));
  }
 }
 if(Shutter&&Blind!=(PrivacyBlind?1.f:0.f)){
  Blind=FMath::FInterpConstantTo(Blind,PrivacyBlind?1.f:0.f,D,.881f);
  Shutter->SetWorldLocation(FVector(0,-108.*FMath::SmoothStep(0.f,1.f,Blind),0));
 }
 if(BeamTime>=0&&SafetyLight&&LampTrail){
  BeamTime+=D;
  const FVector Shift=FVector(127.943,153.723,0)*(.5-.5*FMath::Cos(FMath::Min(1.f,BeamTime/3.35f)*2*PI));
  SafetyLight->SetWorldLocation(Shift);
  LampTrail->SetWorldLocation(FVector(-11794.808,11046.937,447)+Shift);
  if(BeamTime>=3.35f){BeamTime=-1;UE_LOG(LogTemp,Display,TEXT("CONCORD beam returned"));}
 }
 if(Chiefs!=SentSeats){
  for(int i=0;i<4;i++){
   int Bit=1<<i;
   if(!(SentSeats&Bit)||(Chiefs&Bit)||Elapsed<ReplyTime[i])continue;
   Chiefs|=Bit;ConcordGems[i]->SetIntensity(17);
   Say(Chiefs==15?TEXT("四席已同意。回到一层北阶右侧，请四人共同开门。"):ArcHall::Opinions[i]);
   UE_LOG(LogTemp,Display,TEXT("CONCORD approval seat=%d chiefs=%d"),i,Chiefs);
  }
 }
 if(JointOpening&&JointTime<1.61f){
  JointTime=FMath::Min(1.61f,JointTime+D);
  FVector Shift(0,0,-273.*FMath::SmoothStep(0.f,1.61f,JointTime));
  Concord->SetWorldLocation(Shift);
  if(JointTime>=1.61f)ConcordStop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 }
 if(LeafTime>=0&&Sapling){
  LeafTime+=D;float T=FMath::SmoothStep(0.f,1.28f,LeafTime);
  FVector Travel=FVector(20,-13.25,0).GetSafeNormal()*100*T;
  Sapling->SetWorldLocation(Travel);ClassLights[2]->SetWorldLocation(FVector(13149.1,10371.7,150)+Travel);
  if(T>=1.f){LeafTime=-1;UE_LOG(LogTemp,Display,TEXT("CONCORD sapling distance=%.2f"),Travel.Size());}
 }
 if(PressTime>=0&&DieHead){
  PressTime+=D;
  float H=FMath::SmoothStep(0.f,.48f,PressTime)-FMath::SmoothStep(.77f,1.46f,PressTime);
  DieHead->SetWorldLocation(FVector(0,0,-12*H));
  if(PressTime>=1.46f){PressTime=-1;UE_LOG(LogTemp,Display,TEXT("CONCORD press returned"));}
 }
 if(BeaconTime>=0){
  BeaconTime+=D;
  const float T=BeaconTime;
  bool On=T<.81f||(T>1.22f&&T<1.51f)||(T>1.94f&&T<2.25f);
  ClassLights[7]->SetIntensity(On?406.f:11.f);
  if(T>2.45){BeaconTime=-1;UE_LOG(LogTemp,Display,TEXT("CONCORD beacon complete"));}
 }
}
