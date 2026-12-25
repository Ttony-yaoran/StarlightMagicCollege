#include "AstralMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"

// The wall unit runs a quiet route check. The book only describes the room and
// never exposes visitor names or accepts clinical input.
int AAstralWalker::WardAction(FVector P)
{
 if(P.Z>4||P.X<40.3||P.X>60.5||P.Y< -5.18||P.Y>5.18)return -1;
 if(FVector2D::Distance({P.X,P.Y},{43.84,-1.96})<2.17){
  Prompt=Calling?TEXT("停止无声演练"):TEXT("定位符文  ·  无声演练");return 34;
 }
 if(FVector2D::Distance({P.X,P.Y},{53.50,2.08})<1.87&&P.Y<1.79){
  Prompt=Calling?TEXT("值班台  ·  核对地点并复位"):TEXT("值班台  ·  查阅交接簿");return 35;
 }
 if(FVector2D::Distance({P.X,P.Y},{52.25,-2.01})<1.51&&P.Y<-.73){
  Prompt=TEXT("床尾  ·  看未完成的水彩");return 36;
 }
 if(P.X<42.23&&P.Y> -2.69&&P.Y<2.71){Prompt=TEXT("前往医疗部");return 7;}
 return -1;
}
void AAstralWalker::WardUse(int Id)
{
 if(Id==34){
  Calling=!Calling;
  Say(Calling?TEXT("演练中  ·  走进东厅，到右边的值班台核对符文位置。"):TEXT("演练已停止。"));
  // Exercise mode is visual only. No alert is sent.
 }else if(Id==35){
  Sfx(TEXT("pages"),FVector(5350,208,106),.39f);
  if(Calling){
   Calling=false;MatchedWard=true;
   if(WardReceipt)WardReceipt->SetVisibility(true);
   Say(TEXT("东翼一层  ·  医疗部西廊。交接簿已盖印，符文已复位。"));
  }else Say(MatchedWard?TEXT("西廊符文检验完毕。下一班由灵愈学院师生轮值。"):
                        TEXT("灵愈学院轮值  ·  换班前，请核对西廊墙上定位符文的回传位置。"));
 }else if(Id==36){
  ViewedSketch=true;
  Say(TEXT("纸上的叶片还差最后一笔。调色盘里的绿已经干了。"));
 }
}
void AAstralWalker::WardTick(float D)
{
 if(!WardNeedle||!WardLamp)return;
 WardLevel=FMath::FInterpTo(WardLevel,Calling?1.f:0.f,D,5.8f);
 if(WardLevel>.002f||WardSpin>0){
  WardSpin=FMath::Fmod(WardSpin+D*WardLevel*61.f,360.f);
  if(WardLevel<.003f&&!Calling){WardLevel=0;WardSpin=0;}
  WardNeedle->SetWorldRotation(FRotator(WardSpin,0,0));
  float Strength=WardLevel*(.76f+.24f*FMath::Cos(Elapsed*4.1f));
  WardLamp->SetIntensity(66*Strength);
  if(DeskLamp)DeskLamp->SetIntensity(41*Strength);
 }
}
