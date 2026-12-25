#include "AstralMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace {
 const FVector Wick(-1060.,61.,1226.);
 const FVector Vane(-990.3,61.,1244.1),Gauge(-1129.7,61.,1244.1);
 void RollFace(UStaticMeshComponent* Face, const FVector& Axis, double Angle)
 {
  if(!Face)return;
  FQuat Turn(FVector::YAxisVector,FMath::DegreesToRadians(Angle));
  Face->SetWorldLocationAndRotation(Axis-Turn.RotateVector(Axis),Turn);
 }
}

void AAstralWalker::WorkLamp()
{
 if(InLesson){
  if(Steady())StopLamp(true);
  else Say(TEXT("还不能熄灯。随风调节，让焰尖留在两枚金针之间。"));
  return;
 }
 if(!Pilot||!LessonRotor||!LessonDial||!LessonGlow||!LessonCap){Say(TEXT("灯具暂不可用。"));return;}
 GetCharacterMovement()->StopMovementImmediately();
 InLesson=true;Raised=Lowered=false;
 Air=0;Heat=PowerIn=-.26f;StableTime=LessonTime=0;
 Guide=false;NoticeEnd=0;
 Sfx(TEXT("kindle"),Wick,.57f);
 UE_LOG(LogTemp,Display,TEXT("LESSON ignited"));
}
void AAstralWalker::StopLamp(bool Complete)
{
 if(!InLesson)return;
 InLesson=false;SnuffedAt=Elapsed;
 if(Complete)PracticeDone=true;
 if(Pilot)Pilot->SetVisibility(false);
 if(LessonGlow)LessonGlow->SetIntensity(0);
 Sfx(TEXT("snuff"),Wick,.61f);
 Say(Complete?TEXT("元素感知与控火基础  ·  练习完成。焰高稳定，已依令熄灯。"):TEXT("火已熄灭。可在灯前按 E 重新开始。"));
 UE_LOG(LogTemp,Display,TEXT("LESSON snuffed complete=%d t=%.2f stable=%.2f up=%d down=%d"),int(Complete),LessonTime,StableTime,int(Raised),int(Lowered));
}
void AAstralWalker::AutoPractice()
{
 if(!InLesson)return;
 if(Steady()&&StableTime>6.34f){Handle(33);ShotClock=1.25f;}
 else if(LessonTime>20.f){Failed=true;StopLamp(false);}
}
void AAstralWalker::LessonTick(float D,float Command)
{
 if(!Pilot||!LessonGlow)return;
 const float Since=Elapsed-SnuffedAt;
 if(!InLesson&&!ShowBurner&&Since>2.6f&&!Pilot->IsVisible())return;
 if(InLesson){
  const auto Aim=(Wick+FVector(0,0,17.)-(GetActorLocation()+FVector(0,0,75))).Rotation();
  Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Aim,D,6.4f));
  if(!Guide){
   LessonTime+=D;
   const float Wind=.189f*FMath::Sin(1.14f*LessonTime+.22f)+.056f*FMath::Sin(2.13f*LessonTime);
   Air=FMath::FInterpTo(Air,Wind,D,5.f);
   // Only the two review routes have a test driver. Per-frame actions are always -1,0,1.
   if(UpperTest||AscentFilm){
    float Error=PowerIn-Air;
    Command=LessonTime<.95f?0.f:Error<-.061f?1.f:Error>.061f?-1.f:0.f;
   }
   if(Command>0&&Heat<-.019f)Raised=true;
   if(Command<0&&Heat>.019f)Lowered=true;
   PowerIn=FMath::Clamp(PowerIn+.49f*Command*D,-.56f,.56f);
   Heat=FMath::FInterpTo(Heat,FMath::Clamp(PowerIn-Air,-.76f,.76f),D,9.2f);
   bool Ready=Steady();
   if(Ready||FMath::Abs(Heat)<.105f)StableTime+=D;
   if(!Ready&&Steady()){
    Sfx(TEXT("bell"),Wick,.36f);
    UE_LOG(LogTemp,Display,TEXT("LESSON steady"));
   }
  }
 }
 if(ShowBurner&&!InLesson){Heat=0;Air=.128f;}
 if(!InLesson&&!ShowBurner){
  Air=0;Heat=FMath::FInterpTo(Heat,-.73f,D,6.f);
 }
 const bool Lit=InLesson||ShowBurner;
 const float Vent=Lit?FMath::SmoothStep(0.f,.51f,ShowBurner?1.f:LessonTime):1.f-FMath::SmoothStep(0.f,.66f,Since);
 Blade=FMath::Fmod(Blade+D*Vent*(202.f+568.f*Air),360.f);
 RollFace(LessonRotor,Vane,Blade);
 RollFace(LessonDial,Gauge,(-Heat*116.f)*(1.f-FMath::SmoothStep(1.f,2.32f,Since)*(Lit?0.f:1.f)));
 if(LessonCap){
  const double Up=Lit?(ShowBurner?1.:FMath::SmoothStep(0.,.4,double(LessonTime))):1.-FMath::SmoothStep(0.,.32,double(Since));
  LessonCap->SetWorldLocation(FVector(0,11.*Up,52.*Up));
 }
 Pilot->SetVisibility(Lit);
 if(!Lit){LessonGlow->SetIntensity(0);return;}
 const double T=Elapsed;
 SmallFire.Reset(12);
 const double Length=FMath::Max(.042,.278+Heat*.418)*FMath::Max(.03f,Vent);
 for(int i=0;i<12;++i){
  const double A=i*2.39996;
  const double R=FMath::Sqrt((i+.09)/12.);
  const double Rise=Length*(1.027-.32*R*R+.061*FMath::Sin(T*11.+2*i));
  FRotator Rot(-Air*29.+3.25*FMath::Sin(T*5.6+i),0,3.2*FMath::Sin(T*7.3+i));
  SmallFire.Emplace(Rot.Quaternion(),FVector(2.05*R*FMath::Cos(A),2.05*R*FMath::Sin(A),0),FVector(.137,.131,Rise));
 }
 if(!Pilot->GetInstanceCount())Pilot->AddInstances(SmallFire,false,false,false);
 else Pilot->BatchUpdateInstancesTransforms(0,SmallFire,false,FlowLegacy,true);
 LessonGlow->SetIntensity(59.f*float(Length)*(.94f+.095f*FMath::Cos(7.44f*Elapsed)));
}
