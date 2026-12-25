#include "AstralMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

void AAstralWalker::FireTick(float D)
{
 if(!Tongues||!Ember||!Stove||!Brioche||!Loaf)return;
 double T=Elapsed;
 if(FVector::DistSquared(GetActorLocation(),Tongues->GetComponentLocation())<FMath::Square(3400.)){
  Blaze.Reset(78);
  auto Noise=[&](double K){return .5*FMath::Sin(K*.642+T*8.7)+.34*FMath::Sin(K*3.141+T*13.2)+.16*FMath::Sin(K*.782-T*26.9);};
  for(int i=0;i<57;++i){
   double A=i*2.39996;
   double R=FMath::Sqrt((i+.04)/57.);
   double X=R*FMath::Cos(A);
   double Y=R*FMath::Sin(A);
   double Rise=(1.04-.381*R)*(.848+.343*Noise(i+1.)+.181*Noise(X*2.6));
   FRotator Rot(Noise(i*.5)*5+3*Noise(X*2.),13.*i+T*22,Noise(i*1.3)*7);
   Blaze.Emplace(Rot.Quaternion(),FVector(X*84,Y*25,-4.+1.4*Noise(2*i)),FVector(1.45-.42*R,1.4-.39*R,Rise));
  }
  for(int i=0;i<19;++i){
   double A=FMath::Fmod(T*(.95+.17*FMath::Cos(2.*i))+7.35982*i,1.);
   double Tiny=.074*(1-A*A);
   Blaze.Emplace(FQuat::Identity,FVector(63*FMath::Sin(4.79*i)+12*Noise(i*.093),26*FMath::Cos(i*6.19),35.+A*116.),FVector(Tiny,Tiny,.025*(1-A*A)));
  }
  if(!Tongues->GetInstanceCount())Tongues->AddInstances(Blaze,false,false,false);
  else Tongues->BatchUpdateInstancesTransforms(0,Blaze,false,FlowLegacy,true);
  Ember->SetIntensity(315.f+72.f*float(Noise(1.)));
  Ember->SetWorldLocation(FVector(-3150+18*Noise(.631),-1993,132+17*Noise(2.)));
 }
 double Since=T-BakeAt;
 if(Cooked&&Since<3.4){
  double W=FMath::Clamp(Since/3.,0.,1.);
  Brioche->SetWorldLocation(FVector(0.,0.,27.*FMath::Square(FMath::Sin(UE_DOUBLE_PI*W))));
  Stove->SetIntensity(428.*FMath::Square(FMath::Sin(UE_DOUBLE_PI*W)));
 }else if(!Cooked&&BreadTaken&&!CarryBun&&!ServedBun&&!TastedBun){
  Stove->SetIntensity(76+36*FMath::Sin(T*3.3));
 }else Stove->SetIntensity(0);
 if(ServedBun){
  double Land=FMath::Clamp((T-SetAt)/.57,0.,1.);
  Loaf->SetWorldLocation(FVector(0,0,17.5*(1.-Land*Land)*(1.-Land)));
 }
}

int AAstralWalker::WestAction(const FVector &P)
{
 auto Near=[&](double X,double Y,double R){return FMath::Square(X-P.X)+FMath::Square(Y-P.Y)<R*R;};
 if(Near(-23.07,-1.94,1.87)){Prompt=TEXT("翻看今日菜单");return 22;}
 if(Near(-29.05,-9.91,1.72)){
  if(!BreadTaken){Prompt=TEXT("尝尝桌上的面包");return 23;}
  if(CarryBun){Prompt=TEXT("把新面包放上木盘");return 28;}
  if(ServedBun&&Elapsed-SetAt>.68){Prompt=TEXT("掰开面包，尝一口");return 29;}
 }
 if(Near(-37.65,-15.14,2.76)){Prompt=TEXT("看看角落的橡木圆桌");return 24;}
 if(Near(-31.5,-20.5,3.14)){Prompt=TEXT("在炉火旁暖手");return 25;}
 if(Near(-42.75,-9.3,2.64)){
  if((Cooked&&Elapsed-BakeAt<3.4)||CarryBun||ServedBun)return -1;
  Prompt=Cooked?TEXT("端走刚出炉的面包"):TEXT("启动烹饪魔法阵");
  return Cooked?27:26;
 }
 return -1;
}

void AAstralWalker::Serve(int Id)
{
 if(Id==22){SeenMeals=true;Sfx(TEXT("pages"),GetActorLocation(),.42f);Say(TEXT("今日晚餐  ·  炖菜、南瓜浓汤和烤面包。学生可自由选座。"));}
 if(Id==23&&Loaf&&!BreadTaken){BreadTaken=true;Loaf->SetVisibility(false);Sfx(TEXT("clink"),GetActorLocation(),.43f);Say(TEXT("咸面包竟然是甜的。去西墙的传菜台再烤一只吧。"));}
 if(Id==24){ExaminedTable=true;Sfx(TEXT("pages"),GetActorLocation(),.28f);Say(TEXT("四副餐具围着橡木圆桌。四位首席习惯坐在这里。"));}
 if(Id==25){Warmed=true;Sfx(TEXT("wood1"),GetActorLocation(),.456f);Say(TEXT("炉膛里的木柴噼啪作响，指尖渐渐暖和了。"));}
 if(Id==26&&Brioche){Cooked=true;BakeAt=Elapsed;Brioche->SetVisibility(true);Sfx(TEXT("star"),GetActorLocation(),.57f);Say(TEXT("阵心升起了一只圆面包。趁热端走吧。"));}
 if(Id==27&&Brioche){Brioche->SetVisibility(false);Cooked=false;CarryBun=true;Sfx(TEXT("clink"),GetActorLocation(),.41f);Say(TEXT("沿横廊往东走，到地毯旁的长桌试试新面包。"));}
 if(Id==28&&CarryBun&&BreadTaken&&Loaf){
  CarryBun=false;ServedBun=true;SetAt=Elapsed;
  Loaf->SetWorldLocation(FVector(0.,0.,17.5));Loaf->SetVisibility(true);
  Sfx(TEXT("clink"),GetActorLocation(),.29f);Say(TEXT("新面包落在木盘上，麦香里透着一点迷迭香。"));
 }
 if(Id==29&&ServedBun&&Loaf&&Elapsed-SetAt>.68){
  ServedBun=false;TastedBun=true;Loaf->SetVisibility(false);
  Sfx(TEXT("wood1"),GetActorLocation(),.21f);Say(TEXT("这回咸味正好。厨房的魔法阵偶尔会弄反糖和盐。"));
 }
}

void AAstralWalker::InspectDining(float D,FVector2D& Stick)
{
 Stick=FVector2D::ZeroVector;
 if(Elapsed<3.f)return;
 if(Targets.IsEmpty()){
  auto Add=[&](double X,double Y,int Action=-1){Targets.Add(FVector4(X,Y,0.,Action));};
  Add(-3.92,-3.51,21);Add(-8.48,-3.5);Add(-12.76,-1.3);Add(-16.7,0.);Add(-20.63,0.);
  Add(-23.07,-.78,22);Add(-31.49,-.32);Add(-31.5,-8.97);Add(-29.05,-8.98,23);
  Add(-21.24,-8.98);Add(-21.24,-18.57);Add(-31.5,-18.44,25);
  Add(-37.65,-17.64,24);Add(-41.31,-18.32);Add(-41.16,-9.3,26);Add(-41.16,-9.3,27);
  Add(-41.16,-.55);Add(-31.45,-.28);Add(-31.45,-8.96);Add(-40.96,-8.98);
  Add(-41.26,-18.6);Add(-31.5,-18.47);Add(-31.5,-.34);Add(-20.85,-.09);
  Add(-16.52,.01);Add(-11.79,-1.44);Add(-8.28,-3.5,21);Add(-8.28,-3.5,21);
  Add(-3.77,-3.5);Add(-.98,0.);
  LastFrame=FPlatformTime::Seconds();
 }
 double Now=FPlatformTime::Seconds();
 if(Now>LastFrame){Times.Add((Now-LastFrame)*1000.);FrameAreas.Add(Area());}
 LastFrame=Now;
 if(ShotClock>0){ShotClock-=D;return;}
 if(Point>=Targets.Num()||Failed){
  bool Good=!Failed&&Point==Targets.Num()&&Warmed&&SeenMeals&&BreadTaken&&ExaminedTable&&!Cooked&&BakeAt>0;
  FIntPoint Size=GEngine->GameViewport->Viewport->GetSizeXY();
  Report+=FString::Printf(TEXT("result=%s reached=%d/%d menu=%d bread=%d oak=%d fire=%d oven=%d frames=%d size=%dx%d\n"),Good?TEXT("PASS"):TEXT("BLOCKED"),Point,Targets.Num(),int(SeenMeals),int(BreadTaken),int(ExaminedTable),int(Warmed),int(!Cooked&&BakeAt>0),Times.Num(),Size.X,Size.Y);
  FString Csv=TEXT("dt_ms,area\n");
  for(int i=0;i<Times.Num();i++)Csv+=FString::Printf(TEXT("%.4f,%s\n"),Times[i],*FrameAreas[i]);
  FFileHelper::SaveStringToFile(Report,*(ShotFolder/TEXT("west.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  FFileHelper::SaveStringToFile(Csv,*(ShotFolder/TEXT("westframes.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  FGenericPlatformMisc::RequestExit(false);return;
 }
 const auto T=Targets[Point]; const FVector P=GetActorLocation()*.01;
 FVector To(T.X-P.X,T.Y-P.Y,0);
 RunClock+=D;
 if(RunClock>12.f||P.Z<.45){
  Failed=true;Report+=FString::Printf(TEXT("obstruction at %.2f %.2f %.2f toward %.2f %.2f\n"),P.X,P.Y,P.Z,T.X,T.Y);
  return;
 }
 if(To.Size()<.222){
  int Id=int(T.W);
  if(Id>=0){if(Choice!=Id)Failed=true;else Handle(Choice);ShotClock=Id==26?3.76f:1.22f;}
  if(FMath::Abs(P.Z-.90)>.177)Failed=true;
  Report+=FString::Printf(TEXT("%d arrived %.2f %.2f %.2f action %d actual %d %s\n"),Point,P.X,P.Y,P.Z,Id,Choice,*Area());
  UE_LOG(LogTemp,Display,TEXT("WEST %d %.2f %.2f %.2f failed=%d"),Point,P.X,P.Y,P.Z,int(Failed));
  if(Point==12)SetNight(true);
  ++Point;RunClock=0;return;
 }
 FRotator Rot=To.Rotation();
 Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Rot,D,5.7f));
 auto Local=FRotator(0,-Controller->GetControlRotation().Yaw,0).RotateVector(To.GetSafeNormal());
 Stick=FVector2D(Local.X,Local.Y)*FMath::Min(1.,To.Size()*1.26);
}
