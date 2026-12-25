#include "AstralMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"

namespace Exhibit {
static const FVector Stops[]={
 {-104,-44,3.75},{-79,-64,6.365},{100.0351,-44.4719,32.22},{-90,120,5.34},{-73,88,1.44},
 {124.737,82.43,.2},{-108.266,-10.725,3.75},{126.88,-27.02,5.86},{-119.11056,88.08591,1.44}};
static constexpr double Reach[]={2.68,2.78,2.13,2.856,2.805,1.923,1.971,1.931,2.756};
static const TCHAR* Names[]={TEXT("炽焰  ·  炽星塔底厅"),TEXT("炽焰  ·  净火祭坛"),TEXT("符术  ·  符文立方"),
 TEXT("影时  ·  时间镜"),TEXT("影时  ·  沙漏钟塔"),TEXT("灵愈  ·  临园宿舍"),TEXT("炽焰  ·  耐火宿舍"),TEXT("符术  ·  宿舍"),TEXT("影时  ·  宿舍")};
static const TCHAR* Action[]={TEXT("从誓印台传引火光"),TEXT("点亮练习火盆"),TEXT("接通脚步感应回路"),TEXT("唤出时间残影"),TEXT("拨动落砂开关"),TEXT("给窗台的新苗浇水"),TEXT("调节暖炉"),TEXT("点亮符阵书签"),TEXT("辨认不同时刻的自己")};
}
void AAstralWalker::InstallExhibits(){
 auto light=[&](FVector V,float R,float Temperature){
  auto* C=Lamp(V*100,0.f,R,Temperature);
  C->SetSourceRadius(21);C->SetSpecularScale(.26f);Fixtures.Add(C);
 };
 light(FVector(-104,-44,5.651),3.4f,2350);
 light(FVector(-79,-64,8.57),7.27f,2040);
 light(FVector(98.1491,-43.4396,34.66),4.8f,3170);
 light(FVector(-89.632,120.65,7.05),3.4f,7200);
 light(FVector(-73,88,3.235),5.31f,6800);
 light(FVector(124.24,82.96,1.878),1.91f,6300);
 light(FVector(-108.,-11.14,5.08),4.7f,2110);
 light(FVector(126.88,-27.02,6.874),.737f,4500);
 Fixtures[7]->SetSourceRadius(8);Fixtures[7]->SetSpecularScale(.08f);
 for(int k:{3,4})Fixtures[k]->SetLightColor(FLinearColor(.569f,.394f,1));
 Fixtures[5]->SetLightColor(FLinearColor(.247f,1,.57f));
 if(Instruments[0]){
  auto* AltarFire=AddMesh(Instruments[0]->GetStaticMesh(),FVector(-7900,-6400,804.1),true);
  if(auto* Gas=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Academy/M_Hearth.M_Hearth"))){
   AltarFire->SetMaterial(0,Gas);Instruments[0]->SetMaterial(0,Gas);if(SecondFire)SecondFire->SetMaterial(0,Gas);
  }
  AltarFire->SetVisibility(false);AltarFire->SetCastShadow(false);Demonstrations[14]=AltarFire;
 }
}
int AAstralWalker::NearExhibit(){
 const FVector P=GetActorLocation()*.01;
 for(int i=0;i<9;i++){
  if(FMath::Abs(P.Z-.9-Exhibit::Stops[i].Z)>.587||FVector::Dist2D(P,Exhibit::Stops[i])>Exhibit::Reach[i])continue;
  Prompt=Exhibit::Action[i];
  if(i==1&&!Sites[0])Prompt=TEXT("查看引火要求");
  if(i==2&&Programmed)Prompt=Sites[2]?TEXT("重置感应回路"):TEXT("查看感应条件");
  if(i==5&&Sites[5])Prompt=TEXT("查看新开的花");
  return 83+i;
 }
 return -1;
}
FString AAstralWalker::Landmark() const {
 const auto P=GetActorLocation()*.01;
 if(P.X>102.3&&P.Y<95.8&&P.Y>62.)return P.X>118?Exhibit::Names[5]:TEXT("灵愈  ·  临园花廊");
 if(P.X>109.4&&P.Y>-39.4&&P.Y<-24.)return P.X>120.?Exhibit::Names[7]:TEXT("符术  ·  宿舍连廊");
 if(P.X>87.&&P.X<110.54&&P.Y<-28.&&P.Z>30.7)return Exhibit::Names[2];
 if(P.Y>108.&&P.X<-75.&&P.X>-107.)return FMath::Abs(P.Z-6.24)<.54&&FVector::Dist2D(P,Exhibit::Stops[3])<8.?Exhibit::Names[3]:TEXT("影时  ·  错层楼梯");
 for(int i:{6,7,8,0,1,4})if(FVector::Dist2D(P,Exhibit::Stops[i])<(i>=6?6.4:10.3))return Exhibit::Names[i];
 return {};
}
void AAstralWalker::ActivateExhibit(int Id){
 int I=Id-83;if(I<0||I>8)return;
 if(I==1&&!Sites[0]){
  Say(TEXT("炉口未亮    沿石阶下行，先在炽星塔底厅点亮誓印台。"));return;
 }
 if(I==2){
  if(!Programmed){
   Programmed=true;SensorReady=false;Triggered=false;
   Say(TEXT("触发条件    走入刻线范围。往入口退三步再走近，观察上面的灯。"));
  }else if(Sites[2]){
   Programmed=false;Sites[2]=false;Triggered=false;SensorReady=false;
   Say(TEXT("已清除条件，灯光熄灭。按 E 可以重新编排。"));
  }else Say(TEXT("先走出桌边两米半，再回到计算机前，灯将随脚步亮起。"));
  Sfx(TEXT("pages"),GetActorLocation(),.399f);return;
 }
 Sites[I]=true;
 switch(I){
 case 0:Say(TEXT("誓印台    火光在铜环上停住了。穿过侧廊，沿石阶前往祭坛。"));break;
 case 1:FlameStart=Elapsed;Say(TEXT("净火祭坛    练习火盆已点燃。这里不举行塔顶试炼。"));break;
 case 3:case 8:HourStart=Elapsed;EchoTrail.Reset();Say(TEXT("试向两侧移动。最淡的残影记着你先前站过的位置。"));break;
 case 4:SandUntil=Elapsed+14;Say(TEXT("沙漏钟塔    接砂器开启。沿来路出塔，可在岔口转向错层楼梯。"));break;
 case 5:WaterStart=Elapsed;Say(TEXT("临园宿舍    窗下的新苗开花了。明天轮到邻床的同学浇水。"));break;
 case 6:{
  bool Warm=Fixtures[6]->Intensity<1.f;
  Fixtures[6]->SetIntensity(Warm?107.f:0.f);
  Sfx(Warm?TEXT("kindle"):TEXT("snuff"),GetActorLocation(),.45f);
  Say(Warm?TEXT("暖炉    炉膛升温，石墙慢慢暖了起来。"):TEXT("暖炉    已封住进风口。离开前记得取走烘干的衣物。"));return;
 }
 case 7:{
  bool Reading=Fixtures[7]->Intensity<.1f;
  Fixtures[7]->SetIntensity(Reading?8.6f:0.f);
  Say(Reading?TEXT("微型符阵    降低亮度，光只落在自己翻开的书页上。"):TEXT("合上书签，室友的床边仍然很暗。"));break;
 }
 }
 Sfx(I==1?TEXT("kindle"):I==7?TEXT("pages"):I==4?TEXT("bell"):TEXT("star"),GetActorLocation(),.51f);
}
void AAstralWalker::LiveExhibits(float D){
 if(Fixtures.Num()<6||Demonstrations.Num()<15)return;
 const FVector P=GetActorLocation()*.01;
 auto show=[&](int i,bool visible){
  auto* C=Demonstrations[i].Get();
  if(C&&C->IsVisible()!=visible)C->SetVisibility(visible);
  return C;
 };
 bool NearTower=FVector::Dist2D(P,Exhibit::Stops[0])<31.;
 if(auto* SunSeal=show(0,NearTower)){
  if(NearTower)SunSeal->SetWorldLocationAndRotation(FVector(-10400,-4400,556+2.65*FMath::Sin(Elapsed*2)),FRotator(0,-35,Elapsed*(Sites[0]?36.:5.)));
 }
 Fixtures[0]->SetIntensity(Sites[0]?132:27);
 const bool Burning=Elapsed-FlameStart<22;
 if(auto* Fire=show(14,Burning)){
  if(Burning){
   Fire->SetWorldScale3D(FVector(2.61,2.61,2.317+.29*FMath::Cos(Elapsed*6.28)+.24*FMath::Sin(Elapsed*13.3)));
   Fire->SetWorldRotation(FRotator(0,Elapsed*47,0));
  }
 }
 Fixtures[1]->SetIntensity(Burning?1096+143*FMath::Sin(Elapsed*11):0.f);
 double Distance=FVector::Dist2D(P,Exhibit::Stops[2]);
 if(Programmed&&Distance>2.73)SensorReady=true;
 bool ShouldGlow=Programmed&&SensorReady&&Distance<(Triggered?2.57:2.078)&&FMath::Abs(P.Z-33.12)<.744;
 if(ShouldGlow&&!Triggered){
  Sites[2]=true;Say(TEXT("检测到脚步    回路从输入端接通，灯亮了。离开刻线会自动熄灭。"));Sfx(TEXT("bell"),GetActorLocation(),.32f);
 }
 Triggered=ShouldGlow;
 show(5,Programmed);show(6,Triggered);show(7,Triggered);
 Fixtures[2]->SetIntensity(Triggered?682.f:0.f);
 bool First=FVector::Dist2D(P,Exhibit::Stops[3])<6.5&&FMath::Abs(P.Z-6.24)<1.4;
 bool Second=FVector::Dist2D(P,Exhibit::Stops[8])<5.4;
 bool Recall=((First&&Sites[3])||(Second&&Sites[8]))&&Elapsed-HourStart<15.&&HourStart>0.;
 FVector Anchor=First?FVector(-90.,120.,7.02):FVector(-119.11056,88.08591,3.062);
 const FRotator Plane(0,First?-29.25:73.431,0);
 const FVector Aim=Plane.RotateVector(FVector::RightVector);
 const FVector Axis=Plane.RotateVector(FVector::ForwardVector);
 if(Recall&&Elapsed>LastSample+.035){
  auto Drift=P-Anchor;
  EchoTrail.Add(FVector2D(FMath::Clamp(FVector::DotProduct(Drift,Axis)*.296,-.482,.482),Elapsed));
  LastSample=Elapsed;if(EchoTrail.Num()>62)EchoTrail.RemoveAt(0);
 }
 for(int k=2;k<=4;k++){
  bool Active=Recall&&EchoTrail.Num()>0;
  auto* Shadow=show(k,Active);if(!Shadow||!Active)continue;
  int Index=EchoTrail.Num()-1;
  while(Index>0&&EchoTrail[Index].Y>Elapsed-(k-2)*.681)Index--;
  const FVector Site=Anchor+Axis*EchoTrail[Index].X+Aim*(.099-(k-2)*.025)-FVector(0,0,.841);
  Shadow->SetWorldScale3D(FVector(.866,.133,1.));Shadow->SetWorldLocationAndRotation(100.*Site,Plane);
 }
 Fixtures[3]->SetIntensity(Recall&&First?128:0);
 const bool Pour=SandUntil>Elapsed;
 for(int i=0;i<5;i++){
  auto* C=show(i?8+i:1,Pour&&!Sandwork);
  if(!Sandwork&&Pour&&C)C->SetWorldLocationAndRotation(FVector(-7300,8800,291+FMath::Fmod(i*76.7+Elapsed*219.5,383.5)),FRotator(0,i*87+Elapsed*41,0));
 }
 Fixtures[4]->SetIntensity(Pour?299:0);
 if(auto* Sprout=show(8,Sites[5])){
  float t=FMath::Clamp((Elapsed-WaterStart)*1.25f,0.f,1.f);
  if(Sites[5])Sprout->SetWorldLocation(FVector(0,0,-24*FMath::Square(1-t)));
 }
 Fixtures[5]->SetIntensity(Sites[5]?54.f*FMath::Max(0.f,1.f-(Elapsed-WaterStart)*.31f):0.f);
}
