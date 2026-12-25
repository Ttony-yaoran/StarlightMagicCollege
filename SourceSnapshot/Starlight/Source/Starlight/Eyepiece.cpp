#include "AstralMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/Controller.h"
#include "Components/StaticMeshComponent.h"

// PDF 59. Six points in the northeast sky. No lines between them, including on paper.
void AAstralWalker::ObserveWinter(float D,float Power,bool Centre)
{
 if(!Telescope||Guide||OpenAtlas){HeldField=0;return;}
 auto R=Controller->GetControlRotation().GetNormalized();
 R.Yaw=FMath::Clamp(R.Yaw,-71.88,-11.88);
 R.Pitch=FMath::Clamp(R.Pitch,4.,61.);
 if(Centre)R=FRotator(22.,-41.88,0.);
 Controller->SetControlRotation(R);
 Field=FMath::Clamp(Field-D*19.f*Power,12.3f,38.f);
 ShiftX=float(R.Yaw+41.88);
 ShiftY=float(R.Pitch-22.);
 const bool Trained=FMath::Abs(ShiftX)<1.04f&&FMath::Abs(ShiftY)<.92f;
 if(!SeenMarks){
  HeldField=Night&&Trained&&Zoom<=18.f?FMath::Min(1.f,HeldField+D/1.83f):0.f;
  if(HeldField>=1.f){
   SeenMarks=true;
   Sfx(TEXT("star"),GetActorLocation(),.21f);
   UE_LOG(LogTemp,Display,TEXT("Six stars found at night"));
  }
 }
}
void AAstralWalker::InkStars()
{
 if(CopiedMarks){Say(TEXT("纸上的六枚墨点和昨年的空白对上了。"));return;}
 if(!SeenMarks){
  Say(Night?TEXT("旧星图上方留了一处空白。到右侧望远镜前，按 W 拉近雪山上空。"):
            TEXT("往年的记录中，这片天空总是空着。入夜后再看一眼吧。"));
  return;
 }
 CopiedMarks=true;
 if(ChartInk)ChartInk->SetVisibility(true);
 Sfx(TEXT("pages"),GetActorLocation(),.48f);
 Say(TEXT("已补下六枚墨点。回到广场中央，按 B 对照星际信号。"));
 UE_LOG(LogTemp,Display,TEXT("Six ink marks added to the paper"));
}
void AAstralHUD::DrawLens(AAstralWalker* W)
{
 const float H=Canvas->SizeY,Width=Canvas->SizeX,M=Width*.5f,V=H*.5f;
 const float K=FMath::Min(H/950.f,Width/1280.f);
 const float R=FMath::Min(Width*.489f,H*.43f);
 const FLinearColor Rim(.65f,.404f,.151f,.74f),Gold(1.f,.763f,.397f,.94f);
 const FLinearColor Blue(.32f,.876f,1.f,.95f),Shade(.002f,.006f,.013f,.965f),Bone(.98f,.931f,.791f,.99f);
 auto Label=[&](const FString& S,float X,float Y,float Sc,FLinearColor Col){
  UFont* Font=GEngine->GetMediumFont();float TW=0,TH=0;
  GetTextSize(S,TW,TH,Font,K*Sc);
  DrawText(S,FLinearColor(0,0,0,.98),X-TW*.5f+K,Y+K,Font,K*Sc);
  DrawText(S,Col,X-TW*.5f,Y,Font,K*Sc);
 };
 auto Stroke=[&](float a,float b,float u,float v,FLinearColor c,float w){
  DrawLine(M+a,V+b,M+u,V+v,c,FMath::Max(1.f,w*K));
 };
 auto Arc=[&](float radius,int pieces,FLinearColor c,float w){
  for(int i=0;i<pieces;i++){
   float p=i*(2*PI/180.f),q=(i+1)*(2*PI/180.f);
   Stroke(radius*FMath::Sin(p),-radius*FMath::Cos(p),radius*FMath::Sin(q),-radius*FMath::Cos(q),c,w);
  }
 };
 // Circular stop with thin, engraved subdivisions around the clear field.
 DrawRect(Shade,0,0,Width,V-R);DrawRect(Shade,0,V+R,Width,V-R);
 for(int j=0;j<320;j++){
  float t=(j+.5f)/160.f-1;
  float dx=FMath::Sqrt(FMath::Max(0.f,1.f-t*t))*R,y=V-R+j*R/160.f;
  DrawRect(Shade,0,y,M-dx,R/160.f+.45f);
  DrawRect(Shade,M+dx,y,M-dx,R/160.f+.45f);
 }
 Arc(R-3*K,180,Rim,2);Arc(R+5*K,180,Gold,1.4);Arc(R-21*K,180,Rim,.72);
 const bool Lock=W->SeenMarks||W->HeldField>0;
 for(int j=0;j<120;j++){
  float t=j*PI/60.f,x=FMath::Cos(t),y=FMath::Sin(t);
  float r=R-6*K,s=r-K*(j%10==0?27.f:j%5==0?14.f:6.f);
  Stroke(x*r,y*r,x*s,y*s,j%5==0?Gold:Rim,j%10==0?2.f:1.f);
 }
 for(float z:{-1.f,1.f}){
  Stroke(z*18*K,0,z*77*K,0,Rim,1);Stroke(0,z*18*K,0,z*77*K,Rim,1);
  for(int k=1;k<=4;k++){
   float p=z*(15+12*k)*K;
   Stroke(p,-4*K,p,4*K,Rim,1);Stroke(-4*K,p,4*K,p,Rim,1);
  }
 }
 Arc(12*K,180,Lock?Blue:Rim,1);
 if(!W->SeenMarks)Arc(15*K,FMath::RoundToInt(180*W->HeldField),Blue,2.4);
 const float X=M-(R+M)*.493f,S=M+(R+M)*.493f;
 Label(TEXT("星 辰 天 台"),M,V-R-49*K,1.32f,Gold);
 Label(TEXT("方 位"),X,V-73*K,1.13,Gold);
 Label(FString::Printf(TEXT("%06.2f°"),48.12f+W->ShiftX),X,V-39*K,1.63f,Bone);
 Label(TEXT("仰 角"),X,V+12*K,1.13,Gold);
 Label(FString::Printf(TEXT("%05.2f°"),22.f+W->ShiftY),X,V+43*K,1.63f,Bone);
 Label(TEXT("视 场"),S,V-73*K,1.13,Gold);
 Label(FString::Printf(TEXT("%04.1f°"),W->Zoom),S,V-39*K,1.63f,Bone);
 Label(TEXT("W  放大     S  缩小"),S,V+15*K,1.1f,Gold);
 Label(TEXT("空格  回中"),S,V+49*K,1.1f,Bone);
 FString Prompt=!W->Night?TEXT("天光太亮    N  等待入夜"):W->CopiedMarks?TEXT("冬夜观测已记录"):
   W->SeenMarks?TEXT("认出六颗新星    收镜后到东南木桌按 E 补记"):
   FMath::Abs(W->ShiftX)>=1.04f||FMath::Abs(W->ShiftY)>=.92f?TEXT("空格回中    对准东北雪山上空"):
   W->Zoom>18.f?TEXT("按住 W    将视场缩至 18° 以内"):TEXT("保持稳定    辨认雪山上方的星点");
 Label(Prompt+TEXT("       /       Esc  收镜"),M,V+R+22*K,1.19f,Lock?Blue:Bone);
}
