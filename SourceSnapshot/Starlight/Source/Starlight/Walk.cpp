#include "AstralMode.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "CoreGlobals.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/PointLightComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

// FLOW_STEP_VIEW_V1. PlayerCameraManager calls this after character movement.
// The capsule, the camera component, aim, FOV and world-space use tests stay authoritative.
void AAstralWalker::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
 Super::CalcCamera(DeltaTime,OutResult);
 if(FlowLegacy&&!bFlowStepStats)return;
 const UCharacterMovementComponent* Locomotion=GetCharacterMovement();
 const FVector RawPOV=OutResult.Location;
 // Explicit viewpoints, hoists and unsupported states have their own camera paths.
 // In particular, do not smooth the telescopic view, camera surveys or airborne motion.
 if(!Campus||!Locomotion||!Locomotion->IsMovingOnGround()||Moving||UnderTravel||
    InLesson||Telescope||FieldViews||Shots||Checks||!GetWorld()){
  bFlowHasView=false;
  return;
 }
 if(bFlowHasView&&FlowViewFrame==GFrameCounter&&RawPOV.Equals(FlowRawEye,.001)){
  if(!FlowLegacy)OutResult.Location.Z+=FlowEyeOffset;
  return;
 }
 const double DZ=RawPOV.Z-FlowRawEye.Z;
 const double DSq=FVector::DistSquared2D(RawPOV,FlowRawEye);
 const bool Continuous=bFlowHasView&&FlowViewFrame+1==GFrameCounter&&
    DeltaTime>0.f&&DeltaTime<=.09f&&DSq<75.*75.&&FMath::Abs(DZ)<=31.5;
 FlowRawEye=RawPOV;
 FlowViewFrame=GFrameCounter;
 bFlowHasView=true;
 if(!Continuous){
  FlowFastOffset=FlowEyeOffset=0.;
  return;
 }
 const double PreviousOffset=FlowEyeOffset;
 const bool Riser=DSq>.01*.01&&FMath::Abs(DZ)>.8;
 if(!FlowLegacy&&(Riser||FlowEyeOffset!=0.||FlowFastOffset!=0.)){
  // Exact zero-order-hold solution of two identical first-order filters.
  // Apply the new step as a displacement relative to the unfiltered eye.
  // Shorten the time constant on the run to follow more closely spaced steps.
  const double RunBlend=FMath::Clamp((GetVelocity().Size2D()-255.)/235.,0.,1.);
  const double K=double(DeltaTime)/(.033-.010*RunBlend);
  const double Decay=FMath::Exp(-K);
  const double First=FlowFastOffset-DZ;
  FlowFastOffset=Decay*First;
  FlowEyeOffset=FMath::Clamp(Decay*(PreviousOffset-DZ+K*First),-24.,24.);
  if(FMath::Abs(FlowFastOffset)<.025&&FMath::Abs(FlowEyeOffset)<.025){
   FlowFastOffset=FlowEyeOffset=0.;
  }
  // The upward view offset on descent may extend above the capsule.
  // Sweep the eye's near plane envelope, never move or sweep the character.
  if(FlowEyeOffset>.25){
   FHitResult CeilingHit;
   const FCollisionQueryParams EyeParams(SCENE_QUERY_STAT(FlowEyeClearance),false,this);
   const FVector EyeEnd=RawPOV+FVector(0.,0.,FlowEyeOffset);
   if(bFlowStepStats)++FlowCeilingQueries;
   if(GetWorld()->SweepSingleByChannel(CeilingHit,RawPOV,EyeEnd,FQuat::Identity,
         ECC_Camera,FCollisionShape::MakeSphere(16.5f),EyeParams)){
    if(bFlowStepStats)++FlowCeilingStops;
    FlowEyeOffset=CeilingHit.bStartPenetrating?0.:FMath::Max(0.,double(CeilingHit.Distance)-.25);
    FlowFastOffset=FMath::Min(FlowFastOffset,FlowEyeOffset);
   }
  }
  OutResult.Location.Z+=FlowEyeOffset;
 }
 if(bFlowStepStats){
  // Include the settling frames. Counting only the instant of each step
  // would incorrectly hide the motion carried over to subsequent frames.
  const double PresentedDZ=DZ+(FlowEyeOffset-PreviousOffset);
  ++FlowSamples;
  if(Riser)++FlowStepChanges;
  FlowRawPeak=FMath::Max(FlowRawPeak,FMath::Abs(DZ));
  FlowViewPeak=FMath::Max(FlowViewPeak,FMath::Abs(PresentedDZ));
  FlowOffsetPeak=FMath::Max(FlowOffsetPeak,FMath::Abs(FlowEyeOffset));
  FlowRawPower+=DZ*DZ;
  FlowViewPower+=PresentedDZ*PresentedDZ;
 }
}

void AAstralWalker::Tick(float D)
{
 Super::Tick(D);
 auto PC=Cast<APlayerController>(Controller);
 if(!PC||!Campus)return;
 if(!TripOptions||TestKeys)Elapsed+=D;
 auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
 auto Down=[PC](FKey K){return PC->IsInputKeyDown(K)?1.f:0.f;};
 // Keep the exit choice separate from dismissing an overlay or a conversation.
 if(TripOptions){
  if(Press(EKeys::Escape))TripOptions=false;
  else if(Press(EKeys::Enter)){
   UE_LOG(LogTemp,Display,TEXT("SPIRE trip exit requested saved=%08x"),SavedMarks);
   WriteVisitBook(true);
   PC->ConsoleCommand(TEXT("quit"));
   return;
  }else{
   const int Stage=(Press(EKeys::Right)?1:0)-(Press(EKeys::Left)?1:0);
   LookPercent=FMath::Clamp(LookPercent+Stage*5,40,180);
   if(Press(EKeys::I))FlipY=!FlipY;
   if(Press(EKeys::Home)){FlipY=false;LookPercent=100;}
  }
  WriteVisitBook(false);
  if(TestKeys)TestViewport(D);
  return;
 }
 if(Press(EKeys::Escape)){
  if(OpenAtlas)OpenAtlas=false;
  else if(Guide)Guide=Journal=false;
  else if(DragonScope)DragonScope=false;
  else if(Dialogue>=0)EndConversation();
  else if(Practicum>=0){Practicum=-1;Say(TEXT("收起器具  ·  可在操作台重新开始"));}
  else if(InLesson)StopLamp(false);
  else if(Telescope)Telescope=false;
  else{
   TripOptions=true;
   GetCharacterMovement()->StopMovementImmediately();
   WriteVisitBook(false);
  }
  return;
 }
 if(Press(EKeys::H)||Press(EKeys::Tab)){Guide=!Guide||Journal;Journal=false;OpenAtlas=false;HiddenUI=false;}
 if(Press(EKeys::J)&&!Moving&&!InLesson&&!Telescope){Guide=!(Guide&&Journal);Journal=Guide;JournalMore=false;OpenAtlas=false;HiddenUI=false;}
 if(Journal&&Guide&&(Press(EKeys::E)||Press(EKeys::Left)||Press(EKeys::Right)))JournalMore=!JournalMore;
 if(Press(EKeys::M)&&!Moving&&!InLesson&&!Telescope){
  OpenAtlas=!OpenAtlas;Guide=false;Journal=false;DetailedPlan=true;AtlasPage=FloorPlan();
 }
 if(OpenAtlas){
  if(Press(EKeys::E))DetailedPlan=!DetailedPlan;
  static constexpr int Prev[]={12,0,8,2,1,4,5,6,7,3,9,10,11},NextPage[]={1,4,3,9,5,6,7,8,2,10,11,12,0};
  if(Press(EKeys::Left))AtlasPage=Prev[AtlasPage];
  if(Press(EKeys::Right))AtlasPage=NextPage[AtlasPage];
  if(Press(EKeys::SpaceBar))AtlasPage=FloorPlan();
 }
 if(Press(EKeys::F2)){HiddenUI=!HiddenUI;OpenAtlas=Guide=false;}
 if(Press(EKeys::F6)&&GEngine){
  float Last=GEngine->GetMaxFPS();
  float Next=Last<1.f?90.f:Last>70.f?60.f:0.f;
  GEngine->SetMaxFPS(Next);
  Say(Next==90.f?TEXT("帧率上限  ·  90 FPS"):Next==60.f?TEXT("帧率上限  ·  60 FPS"):TEXT("帧率上限已解除"));
 }
 if(Press(EKeys::F9))FScreenshotRequest::RequestScreenshot(false);
 if(Press(EKeys::N)){if(Festival){WinterMode(false);SetNight(false);}else SetNight(!Night);}
 if(Press(EKeys::B)&&!Moving&&!OpenAtlas&&!Guide&&!Telescope&&!InLesson)WinterMode(!Festival);
 if(Festival)SnowClock+=D*((Favourite==2&&Elapsed-LastTaste<6.f)?.29f:1.f);
 SnowTick();
 if(Press(EKeys::R)&&!Moving&&!UnderTravel){
  OpenAtlas=false;StopLamp(false);Calling=false;Telescope=false;Warp(-1,0,0,0);Guide=false;Top=false;
  Downstairs=false;TravelTime=0;UnderTick(0);
  Dock=Destination=0;CallingCar=false;Practicum=-1;RefreshGates();TurnWheels(0);
  Car->SetWorldLocation(FVector(-320,247,1100));LiftFloor->SetWorldLocation(FVector(-320,247,1088));
 }
 MoveLift(D);UnderTick(D);ArcTick(D);CourtTick(D);CycleSites(D);
 FVector P=GetActorLocation()*.01;
 if(Envelope&&Posted&&(FlowLegacy||Envelope->IsVisible())){
  float U=FMath::Clamp((Elapsed-Delivery)/1.34f,0.f,1.f);
  float A=U*U*(3.f-2.f*U);
  Envelope->SetWorldLocation(FVector(-24*A,-142*A,35*FMath::Sin(PI*U)-33*FMath::Pow(U,8.f)));
  Envelope->SetVisibility(U<1);
 }
 if(Bell&&Elapsed-Flash<.77f){
  float T=Elapsed-Flash;
  Bell->SetWorldLocation(FVector(0,0,-1.4f*FMath::Exp(-6*T)*FMath::Sin(39*T)));
 }
 if(Press(EKeys::P))TogglePrivacy();
 for(int i=0;i<3;i++)
 if(Press(i==0?EKeys::One:i==1?EKeys::Two:EKeys::Three)){
  ToggleShift(i);
 }
 for(int i=0;i<6;i++)
 {
  bool b=i<3?Status[i]:(i==5?Elapsed-Flash<1.22:PrivateRoom);
  Beacons[i]->SetIntensity(b?(i<3?155+(Elapsed-Flash<1.2?235:0):105):0);
  Crystals[i]->SetVisibility(b);
  if(i==5)Crystals[i]->SetWorldLocation(FVector(2500,-1050,146+FMath::Clamp(Elapsed-Flash,0.f,1.3f)*32));
 }
 FacultyTick(D);
 Choice=FindAction();
 if(!OpenAtlas&&!Guide){
  if(Choice==9&&Press(EKeys::F)&&Dock<6)Ride(Dock+1);
  else if(Choice==9&&Press(EKeys::G)&&Dock>0)Ride(Dock-1);
  else if(Press(EKeys::E)||(Press(EKeys::F)&&Choice!=9))Handle(Choice);
 }
 if(TokenCard){
  const bool Show=Posted&&Rang&&Status[0]&&!Invited;
  TokenCard->SetVisibility(Show);
  if(Show){
   const float Rise=FMath::SmoothStep(0.f,.69f,Elapsed-InviteTime);
   TokenCard->SetWorldLocationAndRotation(FVector(2400,-1072,121+32*Rise+1.25*FMath::Sin(Elapsed*2.34)),
      FRotator(1.6f*FMath::Cos(Elapsed*1.27),6*FMath::Sin(Elapsed*1.32),-12));
  }
 }
 UpdateWeather(D);WindowDust(D);
 Ripple(D);
 FireTick(D);
 RingBells();CafeTick(D);UpdateCompanions(D);WardTick(D);
 LessonTick(D,FMath::Clamp(Down(EKeys::W)+Down(EKeys::Up)-Down(EKeys::S)-Down(EKeys::Down),-1.f,1.f));
 if(FieldViews){FieldSurvey(D);UpdateDoors(D);return;}
 if(Shots){Inspect(D);UpdateDoors(D);return;}
 const bool Focus=!Moving&&!Guide&&!OpenAtlas&&!InLesson&&!Telescope&&Down(EKeys::RightMouseButton);
 FVector2D Stick(Down(EKeys::W)-Down(EKeys::S),Down(EKeys::D)-Down(EKeys::A));
 if(Checks){RunChecks();UpdateDoors(D);return;}
 if(FieldWalk)FieldTest(D,Stick);
 else if(WestTest)InspectDining(D,Stick);
 else if(GardenTest)InspectGarden(D,Stick);
 else if(UpperTest)UpperAudit(D,Stick);
 else if(Tour)RecordRoute(D,Stick);
 else if(Audit)WalkAudit(D,Stick);
 else if(!InLesson&&!OpenAtlas&&!Guide)
 {
  float DX=0,DY=0;PC->GetInputMouseDelta(DX,DY);
  auto View=PC->GetControlRotation().GetNormalized();
  // Scale sensitivity continuously with the lens as it travels. No delayed mouse samples.
  const float HalfAngle=FMath::DegreesToRadians(Zoom*.5f);
  const float Normal=FMath::Tan(FMath::DegreesToRadians(42.5f));
  const float Focused=FMath::Tan(FMath::DegreesToRadians(19.5f));
  const float Gain=FMath::Lerp(.041f,.118f,FMath::Clamp((FMath::Tan(HalfAngle)-Focused)/(Normal-Focused),0.f,1.f));
  const float KeysScale=FMath::Clamp(Gain/.118f,.52f,1.f);
  const float MouseGain=Gain*(LookPercent*.01f);
  View.Yaw+=DX*MouseGain+D*85*KeysScale*(Down(EKeys::Right)-Down(EKeys::Left));
  View.Pitch=FMath::Clamp(View.Pitch+DY*MouseGain*(FlipY?-1.f:1.f)+D*68*KeysScale*(Down(EKeys::Up)-Down(EKeys::Down)),-84.f,84.f);
  PC->SetControlRotation(View);
 }
 ObserveWinter(D,FieldWalk&&Telescope?1.f:Down(EKeys::W)-Down(EKeys::S),Press(EKeys::SpaceBar));
 float Lens=DragonScope?42.f:Telescope?Field:Focus?((P.Z>11&&P.Z<13&&(P.X>5.95||P.X< -6.35))?23.f:39.f):85.f;
 if(InLesson){
  const double Dist=FVector2D::Distance(FVector2D(P.X,P.Y),FVector2D(-10.6,.61));
  Lens=FMath::Clamp(float(FMath::RadiansToDegrees(2.*FMath::Atan(.98/FMath::Max(.2,Dist)))),49.f,85.f);
 }
 Zoom=FMath::Lerp(Zoom,Lens,1.f-FMath::Exp(-6.26f*D));if(FMath::Abs(Zoom-Lens)<.006f)Zoom=Lens;Camera->SetFieldOfView(Zoom);
 if(Telescope)Camera->SetWorldLocation(FVector(655,-385,3966));
 else Camera->SetRelativeLocation(FVector(0,0,75));
 if(OpenAtlas||Telescope||Guide||Moving||UnderTravel||InLesson)Stick=FVector2D::ZeroVector;
 // The dedicated QA sprint has exactly the player's Shift limit. Keep the
 // existing cinematic and traversal profiles on every other route.
 GetCharacterMovement()->MaxWalkSpeed=(FieldWalk&&FieldRoute==32)?490:FieldReel?349:FieldWalk?465:WestTest?328:WestFilm?286:GardenTest?475:GardenFilm?407:UpperTest?335:AscentFilm?379:PawFilm?389:Audit?438:(Down(EKeys::LeftShift)||Down(EKeys::RightShift))?490:255;
 auto Fwd=FRotator(0,PC->GetControlRotation().Yaw,0);
 auto Move=Stick.GetClampedToMaxSize(1);
 AddMovementInput(Fwd.RotateVector(FVector(Move.X,Move.Y,0)),1.0);
 UpdateDoors(D);SoundTick(D);
 if(P.Z< -3&&!InsideWell(P)&&!(PawPermit&&GateReady&&P.Z> -12.46&&P.X> -14.5&&P.X<7&&P.Y> -9&&P.Y<9.3)){if(FieldWalk)Failed=true;else Warp(-1,0,0,0);}
 WriteVisitBook(false);
 if(TestKeys)TestViewport(D);
 if(Task==4&&P.X<6){Task=5;Say(TEXT("已返回大厅  ·  留言已送达。可从正门前往广场。"));}
}
void AAstralWalker::UpdateWeather(float D)
{
 if((!FlowColourQueue.IsEmpty() || !FlowRebuildQueue.IsEmpty()) && FlowLightFrame!=GFrameCounter)
  StepFlowLights();
 if(Night){
  if(Stars)Stars->SetWorldLocation(Camera->GetComponentLocation());
  if(Firmament)Firmament->SetWorldLocation(Camera->GetComponentLocation());
 }
 const FVector P=GetActorLocation()*.01;
 const float Weight=FMath::Max(FMath::SmoothStep(4.5f,9.4f,float(P.Y)),FMath::SmoothStep(33.2f,36.4f,float(P.Z)));
 const float EV=Night?(-.76f+.032f*Weight):(-.81f-.29f*Weight);
 auto& Bias=Camera->PostProcessSettings.AutoExposureBias;
 Bias=Shots?EV:FMath::FInterpTo(Bias,EV,D,4.1f);
}
void AAstralHUD::DrawHUD()
{
 Super::DrawHUD();
 auto W=Cast<AAstralWalker>(GetOwningPawn());
 if(!W||!Canvas)return;
 if(W->OpenAtlas){DrawPlan(W);return;}
 if(W->HiddenUI&&!W->TripOptions&&!(W->InLesson&&W->AscentFilm))return;
 float Width=Canvas->SizeX,H=Canvas->SizeY,K=FMath::Clamp(H/950.f,.72f,1.92f);
 const FLinearColor Gold(1,.72,.33),Pale(1,.93,.79),Dark(.008,.018,.034,.83);
 auto Label=[&](const FString& S,float X,float Y,float Sc,FLinearColor Col,bool Mid=false)
 {
  UFont* Font=GEngine->GetMediumFont();
  float TW=0,TH=0;if(Mid||W->FlowLegacy)GetTextSize(S,TW,TH,Font,K*Sc);
  float L=Mid?X-TW/2:X;
  DrawText(S,FLinearColor(0,0,0,.98),L+1,Y+2,Font,K*Sc);
  DrawText(S,Col,L,Y,Font,K*Sc);
 };
 auto Line=[&](float X,float Y,float Len){DrawRect(Gold,X,Y,Len,1.4*K);};
 float M=Width/2;
 if(W->TripOptions){
  K=FMath::Min(K,Width/816.f);
  const float Top=H*.5f-195*K,L=M-321*K;
  const FLinearColor Ink(.009f,.021f,.036f,.967f),Mint(.424f,.87f,.771f),Dim(.674f,.742f,.80f);
  DrawRect(FLinearColor(.001f,.004f,.012f,.37f),0,0,Width,H);
  DrawRect(Ink,L,Top,642*K,390*K);Line(L,Top,642*K);Line(L,Top+389*K,642*K);
  Label(TEXT("星 辉 魔 法 学 院     /     此 次 来 访"),M,Top+29*K,1.71f,Gold,true);
  Label(TEXT("鼠标转向速度"),L+47*K,Top+95*K,1.38f,Pale);
  Label(FString::Printf(TEXT("←     %d %%     →"),W->LookPercent),L+493*K,Top+95*K,1.4f,Mint,true);
  DrawRect(FLinearColor(.152f,.202f,.243f),L+49*K,Top+134*K,544*K,3*K);
  DrawRect(Mint,L+49*K,Top+134*K,544*K*(W->LookPercent-40)/140.f,3*K);
  Label(TEXT("垂直视角"),L+47*K,Top+159*K,1.38f,Pale);
  Label(W->FlipY?TEXT("I    已反转"):TEXT("I    正常"),L+493*K,Top+159*K,1.38f,Mint,true);
  Label(TEXT("Home    恢复默认        视角设置仅本次有效"),M,Top+204*K,1.12f,Dim,true);
  DrawRect(FLinearColor(.45f,.333f,.185f,.6f),L+49*K,Top+245*K,544*K,K);
  Label(W->BookFailed?TEXT("集印写入失败，请先继续游览再试。"):TEXT("只保留集印。下次从大厅出发，通行许可须重新申请。"),M,Top+267*K,1.28f,W->BookFailed?Gold:Dim,true);
  Label(TEXT("Esc    继续游览"),L+173*K,Top+326*K,1.47f,Mint,true);
  Label(TEXT("Enter    退出游戏"),L+469*K,Top+326*K,1.47f,Pale,true);
  return;
 }
 if(W->Dialogue>=0&&!W->Guide){
  const float Span=FMath::Min(854.f*K,Width-72*K),Left=M-Span*.5f,Top=H-207*K;
  const FLinearColor Pigments[]={FLinearColor(1,.362,.134),FLinearColor(.682,.572,1.),FLinearColor(.74,.81,1.),FLinearColor(.446,.918,.668)};
  const auto Ink=Pigments[W->Dialogue];
  DrawRect(FLinearColor(.008,.014,.029,.916),Left,Top,Span,142*K);
  DrawRect(Ink,Left,Top,3*K,142*K);
  DrawRect(FLinearColor(.72,.55,.29,.37),Left+26*K,Top+49*K,Span-52*K,1*K);
  Label(W->Speaker,Left+26*K,Top+12*K,1.43,Ink);
  Label(W->SpeechPage?TEXT("02   /   02"):TEXT("01   /   02"),Left+Span-108*K,Top+16*K,1.02,Gold);
  float TW=0,TH=0;GetTextSize(W->Sentence,TW,TH,GEngine->GetMediumFont(),1.0);
  Label(W->Sentence,Left+26*K,Top+62*K,FMath::Min(1.55f,(Span-60*K)/(K*FMath::Max(1.f,TW))),Pale);
  Label(W->SpeechPage?TEXT("E   道别       Esc   离开"):TEXT("E   继续       Esc   离开"),Left+Span-224*K,Top+106*K,1.09,Gold);
  return;
 }
 if(W->Guide)
 {
  if(W->Journal){
   const FLinearColor Mint(.39f,.944f,.82f),Dim(.764f,.812f,.863f);
   const TCHAR* Titles[]={TEXT("主楼与天台"),TEXT("炽焰学院"),TEXT("符术学院"),TEXT("影时学院"),TEXT("灵愈学院")};
   const TCHAR* Items[]={
    TEXT("七层校对星图"),TEXT("拨动浑天仪"),TEXT("查看西翼餐单"),TEXT("核对定位符"),
    TEXT("取誓印台火光"),TEXT("引燃祭坛火盆"),TEXT("辨认火种"),TEXT("调节宿舍暖炉"),
    TEXT("接通脚步感应"),TEXT("比较三种载体"),TEXT("接回断笔"),TEXT("点亮符阵书签"),
    TEXT("追读残影"),TEXT("唤醒时间镜"),TEXT("唤出宿舍镜影"),TEXT("在钟塔放砂"),
    TEXT("喷泉投币"),TEXT("回应幼苗"),TEXT("倾听并读养护册"),TEXT("给窗台新苗浇水")};
   const bool More=W->JournalMore;
   const TCHAR* Chapters[]={TEXT("四席之约"),TEXT("灵宠与后厨"),TEXT("炉火与星纹")};
   const TCHAR* Extra[]={TEXT("听完姚尔的指点"),TEXT("听完刘玄希的指点"),TEXT("听完马舒羽的指点"),TEXT("听完沈惟的指点"),
    TEXT("轻抚伊丽 · 喵白"),TEXT("与闹闹打个招呼"),TEXT("与六七打个招呼"),TEXT("查过三处厨具并尝新面包"),
    TEXT("查看回火炉里的铜样"),TEXT("举镜观龙"),TEXT("查验塔内四处器具与告示"),TEXT("在两座书柜间接好星纹")};
   constexpr int Positions[]={20,21,22,23,24,25,26,31,27,28,29,30};
   const uint32 Current=W->CurrentMarks();
   const uint32 Recorded=Current|W->SavedMarks;
   const int Number=More?12:20;
   auto Done=[&](int Id){return (Recorded&(1u<<(More?Positions[Id]:Id)))!=0;};
   int Total=0;for(int i=0;i<Number;++i)if(Done(i))++Total;
   auto X=[&](float V){return M+V*K;};
   auto Y=[&](float V){return H*.5f+V*K;};
   DrawRect(Dark,X(-563),Y(-261),1126*K,522*K);
   Line(X(-563),Y(-261),1126*K);Line(X(-563),Y(259),1126*K);
   Label(More?TEXT("星 辉    /    邂 逅 与 见 闻     ·     贰"):TEXT("星 辉    /    访 校 集 印 册     ·     壹"),X(-514),Y(-221),1.63,Gold);
   Label(FString::Printf(TEXT("累计印记     %02d   /   %02d"),Total,Number),X(293),Y(-221),1.44,Mint);
   for(int i=0;i<Number/4;i++){
    float Left=-512+i*(More?357:210);
    Label(More?Chapters[i]:Titles[i],X(Left),Y(-141),1.35,Gold);
    Line(X(Left),Y(-97),(More?299:169)*K);
    for(int j=0;j<4;j++){
     int u=i*4+j;
     float Top=-65+j*54;
     Label(FString::Printf(TEXT("%02d"),u+1+(More?20:0)),X(Left),Y(Top),1.05,Done(u)?Mint:Gold);
     Label(More?Extra[u]:Items[u],X(Left+35),Y(Top),1.05,Done(u)?Mint:Dim);
     if(Done(u))DrawRect(Mint,X(Left),Y(Top+24),22*K,2*K);
    }
   }
   Label(W->BookFailed?TEXT("写入失败，印记暂留本次参访。"):W->BookRecovered?TEXT("已跳过损坏记录。权限仍须当次办理。"):
         (Current&~W->SavedMarks)?TEXT("正在收录新印记。校内许可须当次办理。"):TEXT("印记保存在本机。位置和许可每次入校重置。"),X(-514),Y(188),1.08,Pale);
   Label(TEXT("E  翻页      H  手记      M  地图      J  收起"),X(160),Y(188),1.07,Gold);return;
  }
  DrawRect(Dark,M-313*K,H*.5f-224*K,626*K,456*K);
  Line(M-313*K,H/2-224*K,626*K);
  Label(TEXT("星 辉 魔 法 学 院     /     来 访 手 记"),M,H/2-196*K,1.62,Gold,true);
  TArray<FString> A={TEXT("沿金爪印左转，进接待厅后右侧按铃，左侧投信。"),TEXT("右门通往晴窗陪伴室，出侧门左转可到医疗部。"),TEXT("大厅西墙领取许可，向北上四段楼梯到图书馆。"),TEXT("升降台上 F 逐层上行，G 下行，E 直达天台或回馆。"),TEXT("WASD 行走   Shift 跑步   E 交互   N 昼夜   R 返回"),TEXT("1 / 2 / 3 值班灯   P 私谈   F2 隐藏界面   F9 截图"),TEXT("M 地图   J 集印册   右键细看   F6 帧率   Esc 选项")};
  A.Insert(TEXT("喵白当值时，在前台正中取来访签，走左门。"),1);
  A.Insert(TEXT("四院沿桥可达。星图落墨后到广场中央按 B 看节庆。"),5);
  A.Insert(TEXT("大厅西墙许可台右侧开门，循麦穗去餐厅和壁炉。"),6);
  A.Insert(TEXT("进图书馆向右，从西门进公共教室，去黑板前点灯。"),4);
  int i=0;for(auto& T:A){Label(T,M,H/2+(-151+i*32)*K,1.16,i<8?Pale:Gold,true);i++;}
  return;
 }
 if(W->Telescope){DrawLens(W);return;}
 if(W->InLesson){
  const FLinearColor Sea(.41f,.96f,.78f);
  const bool OK=W->Steady(),Aligned=FMath::Abs(W->Heat)<.105f;
  const float Y=H*.829f;
  DrawRect(Dark,M-286*K,Y-K*6,572*K,129*K);
  Line(M-286*K,Y-6*K,572*K);
  Label(TEXT("元素感知与控火基础     /     风中的灯"),M,33*K,1.48f,Gold,true);
  const TCHAR* Help=OK?TEXT("听到铃声了。按 E 熄灭灯火。"):
     W->Heat<-.105f?TEXT("火苗太低    ·    轻按 W 添火"):
     W->Heat>.105f?TEXT("火苗太高    ·    轻按 S 收火"):TEXT("焰尖在金针之间    ·    保持高度");
  Label(Help,M,Y+7*K,1.48f,OK||Aligned?Sea:Gold,true);
  for(int i=0;i<5;i++){
   float Left=M+(-139+56*i)*K;
   DrawRect(FLinearColor(.17,.15,.14,.95),Left,Y+48*K,51*K,6*K);
   DrawRect(Sea,Left,Y+48*K,51*K*FMath::Clamp(W->StableTime-i,0.f,1.f),6*K);
  }
  Label(OK?TEXT("稳焰完成"):FString::Printf(TEXT("稳焰  %.1f / 5 秒    ·    趁风起落，添火和收火各一次"),FMath::Min(5.f,W->StableTime)),M,Y+61*K,1.14f,Pale,true);
  Label(TEXT("W  添火       S  收火       Esc  停止练习"),M,Y+91*K,1.07,Gold,true);
  if(W->NoticeEnd>W->Elapsed)Label(W->Notice,M,H*.742,1.18,Gold,true);
  return;
 }
 for(int i=0;i<30;i++){
  DrawRect(FLinearColor(.003f,.011f,.027f,.54f*(1-i/30.f)),0,H-(i+1)*4*K,Width,4.1f*K);
  DrawRect(FLinearColor(.003f,.011f,.027f,.58f*(1-i/30.f)),0,i*5*K,Width,5.1f*K);
 }
 Label(W->Area(),38*K,32*K,1.42f,Pale);
 Line(38*K,63*K,74*K);
 Label(W->Night?TEXT("夜间   /   M  地图    H  手记"):TEXT("白昼   /   M  地图    H  手记"),38*K,73*K,1.08,Gold);
 DrawRect(Pale,M-1.45*K,H/2-1.45*K,2.9*K,2.9*K);
 if(W->NoticeEnd>W->Elapsed)Label(W->Notice,M,H*.76,1.35,Gold,true);
 if(!W->Prompt.IsEmpty()){
  DrawRect(Dark,M-204*K,H*.844,408*K,51*K);Line(M-190*K,H*.844,380*K);
  Label(TEXT("E     ")+W->Prompt,M,H*.844+12*K,1.43,Pale,true);
 }else if(W->Elapsed<W->Intro){
  Label(TEXT("WASD  行走     Shift  跑步     E  交互     N  昼夜     M  地图     J  集印册     H  手记"),M,H-95*K,1.25,Pale,true);
 }
 const FString FlowDestination=W->DestinationLine();
 if(!FlowDestination.IsEmpty()){
  if(W->FlowLegacy)Label(W->DestinationLine(),M,H-50*K,1.14,Gold,true);
  else Label(FlowDestination,M,H-50*K,1.14,Gold,true);
 }
 else if(W->UnderTravel)Label(TEXT("铜索升降笼   ·   请等到落锁声后再走出"),M,H-50*K,1.21,Gold,true);
 else if(W->Moving)Label(TEXT("升降台运行中  ·  可转动视角"),M,H-50*K,1.21,Gold,true);
 else if(W->GetActorLocation().X< -610&&W->GetActorLocation().Y<500&&W->GetActorLocation().Z<850){
  if(W->GetActorLocation().X< -1930){
   const TCHAR* Hint=W->ServedBun?TEXT("趁热尝尝木盘上的新面包"):
    W->CarryBun?TEXT("到两排长桌间的横道上   /   红毯东侧第一张北排长桌"):
    W->Cooked?TEXT("等阵纹暗下来，端走出炉的面包"):
    W->BreadTaken&&!W->TastedBun?TEXT("沿两排长桌间的横道向西，去铜锅下的传菜台"):
    W->SeenMeals&&!W->BreadTaken?TEXT("取一只圆面包   /   沿红毯向北，到横道右手边第一张长桌"):
    TEXT("门边读菜单   /   北墙壁炉   /   西侧传菜台   /   东南门返回");
   Label(Hint,M,H-50*K,1.18,Gold,true);
  }
  else Label(TEXT("循麦穗纹向西去餐厅   /   从东北侧木门返回大厅"),M,H-50*K,1.18,Gold,true);
 }
 else if(W->GetActorLocation().Y>5300){
  const auto P=W->GetActorLocation()*.01;
  const bool Court=FVector2D::Distance({P.X,P.Y},{92.,96.})<14.;
  Label(Court?(W->WishMade?TEXT("沿石道环行   /   穿过敞开的铁艺门返回广场"):TEXT("靠近池沿许愿   /   轻按 E 投币")):TEXT("东南通往灵愈学院   /   西北返回五芒星广场"),M,H-50*K,1.18,Gold,true);
 }
 else if(W->GetActorLocation().Y>700&&W->GetActorLocation().Z<900)Label(TEXT("东西两桥通炽焰、符术    /    南侧双桥通影时、灵愈    /    M 查看地图"),M,H-50*K,1.18,Gold,true);
 else if(W->GetActorLocation().Z>3600)Label(TEXT("北侧浑天仪和望远镜可操作   /   西南金环升降台返回"),M,H-50*K,1.21,Gold,true);
 else if(W->GetActorLocation().Y< -600&&W->GetActorLocation().X<550)Label(TEXT("沿绛蓝地毯折返上楼   /   二层普通图书馆"),M,H-50*K,1.21,Gold,true);
 else if(W->GetActorLocation().Z>1100&&W->GetActorLocation().X>600)Label(TEXT("西侧石拱门返回图书馆   /   向西南前往升降台"),M,H-50*K,1.21,Gold,true);
 else if(W->GetActorLocation().Z>1100&&W->GetActorLocation().X< -635)Label(W->PracticeDone?TEXT("东侧门返回图书馆    /    靠近讲台可重新练习"):TEXT("去黑板前的讲台点灯    /    按住鼠标右键细看    /    东侧门返回图书馆"),M,H-50*K,1.19,Gold,true);
 else if(W->GetActorLocation().Z>1100)Label(TEXT("西门公共教室练习控火   /   东门猫咖角   /   西南升降台按 F 上三楼"),M,H-50*K,1.21,Gold,true);
 else if(W->Permit&&W->GetActorLocation().X<500)Label(TEXT("西墙星图右侧的石拱门通往北阶"),M,H-50*K,1.21,Gold,true);
 else if(W->GetActorLocation().Y< -300&&W->GetActorLocation().X<1800)
  Label(!W->StampRead?TEXT("在绿椅前的书桌签名"):W->LetterSorted?TEXT("需要查阅权限请回到书桌。沿东门可返回接待厅。"):TEXT("南窗下的公用信架上留有回执"),M,H-50*K,1.21,Gold,true);
 else if(W->Posted&&W->Rang&&W->GetActorLocation().Y< -300&&W->GetActorLocation().X<3000&&!W->LetterSorted)
  Label(W->Invited?TEXT("凭来访签从左门进入教导办公室   /   右门通往晴窗陪伴室"):W->Status[0]?TEXT("前台正中取来访签   /   右门通往晴窗陪伴室"):TEXT("喵白正在巡查，按 1 恢复当值"),M,H-50*K,1.21,Gold,true);
 else if(W->GetActorLocation().X>4200){
  Label(W->Calling?TEXT("东厅南窗下的值班台可确认位置    /    回到符文前可取消"):
    W->MatchedWard?TEXT("北侧床尾留有一张水彩    /    沿西廊可返回大厅"):
    TEXT("西廊北墙可试用定位符文    /    东厅南侧是值班台"),M,H-50*K,1.18,Gold,true);
 }
 else if(W->Task<5){
  const TCHAR* Tips[]={TEXT("循金色爪印前往东翼，左转进入星爪接待厅"),TEXT("走近柜台右侧，按响铃铛"),TEXT("走到柜台左侧，投递密封留言"),TEXT("向右进入晴窗陪伴室，找通往医疗部回廊的侧门"),W->Calling?TEXT("穿过石拱，到右侧值班台按 E 核对位置"):TEXT("东行到医疗部，或沿回廊向西回到大厅")};
  Label(Tips[W->Task],M,H-50*K,1.24,Gold,true);
 }
}
void AAstralWalker::Inspect(float D)
{
 struct FView{const TCHAR* Label;double X,Y,Z;float Yaw,Pitch;};
 static const FView Views[]={
 {TEXT("01_Hall"),-.8,.28,0,-2,9},{TEXT("02_Tracks"),19.2,.34,0,-27,5},
 {TEXT("03_Threshold"),24,-2.17,0,-90,10},{TEXT("04_Desk"),24.25,-9.32,0,-79,-7},
 {TEXT("05_Sunroom"),34.3,-7.49,0,-48,-5},{TEXT("06_Return"),36,-1.06,0,-90,7},
 {TEXT("07_Plaza30m"),0,36,-1.2,-90,24},{TEXT("08_Entrance5m"),.19,11.2,-1.2,-90,18},
 {TEXT("09_Window50cm"),15.07,2.15,0,57,22},{TEXT("10_Vault"),10,.24,0,-10,67},
 {TEXT("11_Reverse"),27,1.53,0,-175,6},{TEXT("12_StarHall"),22.14,-5.21,0,-68,12},
 {TEXT("13_Roof"),0,8,36,-90,8},{TEXT("14_Chart"),6.26,4.85,36,-91,-24},
 {TEXT("15_Skyline"),-6.5,5,36,58,-10},{TEXT("16_Distant100m"),0,106,18,-90,2},
 {TEXT("17_West"),1.42,0,0,180,7},{TEXT("18_Office"),22,-7.6,0,185,8},
 {TEXT("19_Tea"),36.14,-9.6,0,-43,-13},{TEXT("20_Stair"),0,13,-1.2,-90,18},
 {TEXT("21_North"),0,1,0,-90,14},{TEXT("22_Flight"),-1.53,-7.37,0,-88,22},
 {TEXT("23_Transom"),1.77,-14.23,8.25,88,19},{TEXT("24_Library"),.14,-5.38,11,85,15},
 {TEXT("25_Ledger"),1.99,-3.05,11,79,-24},{TEXT("26_Study"),-.34,2.93,11,-39,13},
 {TEXT("27_Lift"),1.88,1.67,11,171,10},{TEXT("28_Crown"),-.27,3.99,36,-137,4},
 {TEXT("29_Travel"),15.28,-.683,0,-100,-31},{TEXT("30_Crest"),24,-8,0,180,33},
 {TEXT("31_Cafe"),6.45,-2.35,11,9,5},{TEXT("32_Coffee"),9.02,-2.26,11,86,-27},
 {TEXT("33_Guard"),2.53,16.42,-1.2,-66,3},{TEXT("34_Facade"),-19.14,23.99,-1.2,-44,23},
 {TEXT("35_Glass"),14.72,-1.54,0,85,15},{TEXT("36_South"),.22,-14.1,8.25,76,1},
 {TEXT("37_Registry"),17.21,-8.16,0,-178,7},{TEXT("38_Visitor"),13.05,-8,0,180,-23},
 {TEXT("39_Mail"),14.99,-5.32,0,90,-18},{TEXT("40_Archive"),14.71,-7.51,0,-129,17},
 {TEXT("41_Portico"),-2.34,8.33,-.45,-72,38},{TEXT("42_ReverseGate"),.39,1.13,0,94,11},
 {TEXT("43_Scope"),2.35,-.52,36,-36,23},{TEXT("44_Starfield"),1.15,3.76,36,-69,32},
 {TEXT("45_SEGate"),16,44.84,-1.2,83,6},{TEXT("46_Bridge"),16.34,57.18,-1.2,27,8},
 {TEXT("47_Niche"),39.24,68.92,-.338,27,12},{TEXT("48_Arcade"),69.76,84.59,.2,27.16,9.5},
 {TEXT("49_Court"),80.04,89.86,.2,27,7},{TEXT("50_Well"),85.1,88.9,.2,46,4},
 {TEXT("51_Spring"),90.56,90.9,.2,74.32,7},{TEXT("52_Water"),87,95.6,.2,4,-23},
 {TEXT("53_Herbs"),94.16,102.21,.2,77,-16},{TEXT("54_Pavilion"),95.61,102.68,.2,119,19},
 {TEXT("55_Return"),85.48,92.55,.2,207,14},{TEXT("56_Home"),47.14,72.98,.12,-148,16},
 {TEXT("57_EntryWest"),-.55,-2.32,0,193,9},{TEXT("58_Wheat"),-7.96,-3.5,0,161,9},
 {TEXT("59_Pantry"),-15.77,-.25,0,59,4},{TEXT("60_Nave"),-20.71,-.39,0,-136,13},
 {TEXT("61_Menu"),-23.16,-.84,0,-84,-23},{TEXT("62_Dinner"),-31.51,-1.24,0,-90,9},
 {TEXT("63_Crown"),-31.48,-6.34,0,-96,58},{TEXT("64_Feast"),-29.10,-8.95,0,-87,-26},
 {TEXT("65_Stove"),-39.53,-8.85,0,188,7},{TEXT("66_Dish"),-41.51,-9.27,0,179,-23},
 {TEXT("67_Oak"),-37.65,-13.23,0,-90,-18},{TEXT("68_Hearth"),-31.54,-15.45,0,-90,18},
 {TEXT("69_Fire"),-31.05,-18.57,0,-102,-15},{TEXT("70_FromNorth"),-32.28,-18.36,0,83,13},
 {TEXT("71_Carillon"),-.75,-6.78,36,-148,10},{TEXT("72_Seals"),-6.68,-6.21,36,-129,49},
 {TEXT("73_Ember"),-9.773,-1.945,36,-157,-7},{TEXT("74_Rune"),8.264,-5.522,36,-23,-5},
 {TEXT("75_Shadow"),-5.522,8.264,36,136,-9},{TEXT("76_Verdure"),5.522,8.264,36,46,-14},
 {TEXT("77_Meowbeth"),9.02,-2.19,11,84,-10},{TEXT("78_Latte"),10.53,-2.35,11,0,-27},
 {TEXT("79_Roastery"),8.52,-2.55,11,4,6},{TEXT("80_Cliffs"),53.656,73.986,.2,-78,0},
 {TEXT("81_WestDoor"),-.27,-3.70,11,180,10},{TEXT("82_Seminar"),-15.85,-3.7,11,43,10},
 {TEXT("83_Teacher"),-11.91,1.49,11,-92,8},{TEXT("84_Board"),-10.6,-3.68,11,90,10},
 {TEXT("85_Flame"),-10.60,-.68,11,90,-9.1},{TEXT("86_Snuffer"),-11.86,-.50,11,47,-14},
 {TEXT("87_Lesson"),-14.31,-.61,11,135,7.1},{TEXT("88_Notebook"),-10.38,-2.56,11,124,-35.6},
 {TEXT("89_Rafters"),-14.46,-3.60,11,47,61},{TEXT("90_Oriel"),-14.39,-3.70,11,-128,9},
 {TEXT("91_Return"),-12.26,-2.65,11,-9,12},{TEXT("92_Ignition"),-10.64,-.49,11,88,-11},
 {TEXT("93_Atrium"),24.51,-5.83,0,-93,25},{TEXT("94_Pietra"),23.62,-4.43,0,-82,-19},
 {TEXT("95_Welcome"),21.15,-8.24,0,-44,-5},{TEXT("96_Chime"),25.11,-9.76,0,-96,-28},
 {TEXT("97_Beds"),23.39,-16.66,0,-82,9},{TEXT("98_Tea"),37.61,-8.88,0,-82,-36},
 {TEXT("99_Lock"),24.48,-1.86,0,-96,-14},
 {TEXT("100_Link"),39.21,-.16,0,1,13},{TEXT("101_Signal"),43.84,-.54,0,-90,-8},
 {TEXT("102_Ward"),46.59,-.29,0,2,11},{TEXT("103_Rose"),51.66,.12,0,0,44},
 {TEXT("104_Beds"),54.34,1.30,0,-89,-4.5},{TEXT("105_Gouache"),52.193,-1.332,0,-89,-31},
 {TEXT("106_Dispensary"),49.46,-.24,0,35,-5},{TEXT("107_Handbook"),53.48,1.02,0,89,-29},
 {TEXT("108_Counter"),56.91,.12,0,95,-3},{TEXT("109_Western"),58.84,-.18,0,179,12}};
 ShotClock-=D;
 if(ShotClock>0)return;
 // Supplementary views are for the art pass only. Public camera numbers,
 // coordinates and zoom settings remain defined by the main survey above.
 static const FView DetailViews[]={
 {TEXT("A01_Hall"),-.8,.28,0,-2,9},{TEXT("A02_Aisle"),9.3,-1.18,0,22,17},
 {TEXT("A03_Threshold"),24,-2.17,0,-90,10},{TEXT("A04_Desk"),24.25,-9.32,0,-79,-7},
 {TEXT("A05_Sunroom"),34.3,-7.49,0,-48,-5},{TEXT("A06_Oblique"),12.68,18.1,-1.2,-76,36},
 {TEXT("A07_Plaza30m"),0,36,-1.2,-90,24},{TEXT("A08_Entrance5m"),.19,11.2,-1.2,-90,18},
 {TEXT("A09_Window50cm"),15.07,2.15,0,57,22},{TEXT("A10_Quatrefoil"),-.21,-1.7,11,84,28},
 {TEXT("A11_Gear"),.54,2.47,11,-179,49},{TEXT("A12_Sphere"),-.81,-3.79,11,110,-10},
 {TEXT("A13_Roof"),0,8,36,-90,8},{TEXT("A14_Cradle"),-.56,-2.06,36,-165,17},
 {TEXT("A15_Summit"),-.5,-5.78,36,-48,6},{TEXT("A16_Distant100m"),0,106,18,-90,2},
 {TEXT("A17_West"),-17.34,21.6,-1.2,-105,37},{TEXT("A18_Cliff"),38.7,27.1,-1.2,-64,17},
 {TEXT("A19_CradleLeg"),-3.03,-1.21,36,-141,35},{TEXT("A20_Deck"),5.517,5.46,36,-130,5},
 {TEXT("A21_Ward"),46.67,-.36,0,3,11},{TEXT("A22_Gallery"),58.84,-.18,0,179,12},
 {TEXT("A23_Bed"),54.34,1.3,0,-89,-4.5},{TEXT("A24_Library"),.14,-5.38,11,85,15},
 {TEXT("A25_Journal"),1.99,-3.05,11,79,-24},{TEXT("A26_Catalogue"),3.10,1.187,11,2,7},
 {TEXT("A27_Roost"),3.79,3.21,11,129,33},{TEXT("A28_Brass"),2.35,-.52,36,-36,23},
 {TEXT("A29_Walkway"),31.51,1.7,0,-176,4},{TEXT("A30_Cliffs"),-6.5,5,36,58,-10},
 {TEXT("A31_Turrets"),-19.14,23.99,-1.2,-44,23},{TEXT("A32_Valley"),7.66,3.81,36,13,-9},
 {TEXT("A33_South"),-.5,-1.88,0,90,13},{TEXT("A34_Trophy"),-2.97,9.88,-.76,-53,56},
 {TEXT("A35_Study"),-.004,2.01,11,-115,3},{TEXT("A36_Midnight"),1.15,3.76,36,-69,32},
 {TEXT("A37_North"),-1.15,-7.82,11,-75,50},{TEXT("A38_Pendant"),1.82,-11.38,9.53,-154,70},
 {TEXT("A39_Sunrise"),1.15,2.34,0,76,46},{TEXT("A40_Moon"),-1.22,3.58,0,113,61},
 {TEXT("A41_Hood"),-3.54,2.56,0,42,38},{TEXT("A42_Crossing"),1.84,-9.42,10.64,-85,25}};
 const bool Detail=FParse::Param(FCommandLine::Get(),TEXT("DetailPass"));
 const auto* Stations=Detail?DetailViews:Views;
 int Count=Detail?UE_ARRAY_COUNT(DetailViews):UE_ARRAY_COUNT(Views);
 if(Shot>=0 && Shot%2==0){
  auto V=Stations[(Shot/2)%Count];
  FString Name=FString(V.Label)+(Night?TEXT("_Night"):TEXT("_Day"));
  FScreenshotRequest::RequestScreenshot(ShotFolder/(Name+TEXT(".png")),false,false);
  Shot++;ShotClock=.28;return;
 }
 Shot++;
 if(FParse::Param(FCommandLine::Get(),TEXT("WestOnly"))&&(Shot==0||Shot==Count*2)){
  if(Shot==Count*2)SetNight(true);
  Shot+=112;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("GardenOnly"))&&(Shot==0||Shot==Count*2)){
  if(Shot==Count*2)SetNight(true);
  Shot+=88;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("ArtCheck"))){
  // Review only changed sightlines. The release survey uses all cameras.
  while(Shot<4*Count){
   int Id=(Shot/2)%Count+1;
   if(Shot==2*Count)SetNight(true);
   if(Id==1||Id==4||(Id>=7&&Id<=13)||Id==16||Id==24||Id==34||Id==43||Id==44||Id==50||
       Id==57||Id==58||Id==60||Id==62||Id==64||Id==65||Id==66||Id==68||Id==69||Id==70)break;
   Shot+=2;
  }
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("GlassCheck"))){
  while(Shot<4*Count){
   int Id=(Shot/2)%Count+1;
   if(Shot==2*Count)SetNight(true);
   if(Id==7||Id==16||Id==24||Id==25||Id==26||Id==27||Id==34||Id==41||Id==101||Id==102||Id==104||Id==107||Id==109)break;
   Shot+=2;
  }
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("WardCheck"))){
  while(Shot<4*Count){
   int Id=(Shot/2)%Count+1;
   if(Shot==2*Count)SetNight(true);
   if(Id==7||Id==16||Id==5||Id==11||Id==13||Id==80||Id>=100)break;
   Shot+=2;
  }
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("EastCheck"))){
  while(Shot<4*Count){
   int Id=(Shot/2)%Count+1;
   if(Shot==2*Count)SetNight(true);
   if(Id<=13||Id==16||Id==21||Id==24||Id==27||Id==28||Id==30||Id==35||Id==37||Id==43||Id==44||Id==47||Id==52||Id==62||Id==74||Id==80||Id==90||Id>=93)break;
   Shot+=2;
  }
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("CrownCheck"))){
  while(Shot<4*Count){
   int Id=(Shot/2)%Count+1;
   if(Shot==2*Count)SetNight(true);
   if(Id==1||Id==10||Id==11||Id==21||Id==22||Id==23||Id==24||Id==27||Id==35||Id==3||Id==4||Id==12||Id==31||Id==32||Id==46||Id==47||Id==7||Id==9||Id==13||Id==15||Id==16||Id==28||Id==43||Id==44||Id==62||Id==69||Id>=71)break;
   Shot+=2;
  }
 }
 if(Shot>=Count*4){FGenericPlatformMisc::RequestExit(false);return;}
 auto V=Stations[(Shot/2)%Count];
 if(Shot==Count*2)SetNight(true);
 Doors[5].Open=(Shot/2)%Count>=56;
 Doors[4].Open=(Shot/2)%Count>=36&&(Shot/2)%Count<=39;
 Top=V.Z>35;Car->SetWorldLocation(FVector(-320,247,Top?3546:1100));LiftFloor->SetWorldLocation(FVector(-320,247,Top?3534:1088));
 int ViewId=(Shot/2)%Count+1;
 Doors[0].Open=ViewId!=99;
 if(WardReceipt)WardReceipt->SetVisibility(ViewId==107);
 Calling=ViewId==101;
 if(ViewId==78){Poured=true;BrewAt=Elapsed-3.5f;}else Poured=false;
 ShowBurner=ViewId==85||ViewId==84||ViewId==92;
 if(Detail)Camera->SetFieldOfView((ViewId==26)?68.f:(ViewId==12)?63.f:(ViewId==11||ViewId==10)?51.f:85.f);
 else Camera->SetFieldOfView(ViewId==77||ViewId==78?23.f:ViewId==85?76.f:ViewId==87?58.f:ViewId==88?60.f:ViewId==90?57.f:ViewId==92?37.f:ViewId==96?44.f:ViewId==98?54.f:ViewId==99?53.f:ViewId==105?49.f:ViewId==107?54.f:85.f);
 Warp(V.X,V.Y,V.Z,V.Yaw,V.Pitch);
 GetCharacterMovement()->SetMovementMode(MOVE_Flying);
 ShotClock=Shot% (2*Count)==0?3.f:1.02f;
}
void AAstralWalker::WalkAudit(float D,FVector2D& Stick)
{
 // Each leg is completed by the character movement component, including doors and stairs.
 Stick=FVector2D::ZeroVector;
 if(Elapsed<3)return;
 if(Targets.IsEmpty()){
  auto Add=[&](double X,double Y,int Action=-1){ Targets.Add(FVector4(X,Y,Action,0));};
  if(RegistryVisit){
   Add(23.95,0);Add(24,-1.32,0);Add(24,-6.1);Add(25.15,-9.45,5);Add(22.83,-9.45,6);
   Add(24.,-9.53,18);Add(23.25,-8);Add(20.02,-8,4);Add(16.08,-8);
   Add(13.05,-8,16);Add(14.99,-5.32,17);Add(15.76,-8);Add(21,-8);Add(24,-8);
   Add(24,0);Add(0,0);
  }else{
 for(int i=0;i<3;i++){
   Add(23.95,0);Add(24,-1.32,0);Add(24,-6.1);Add(25,-9.47,5);Add(23,-9.45,6);
   Add(24,-8);Add(28.15,-8,1);Add(32,-8);Add(36,-7.75);Add(36,-4.85,2);Add(36,0);
   if(i==0){
    Add(43.84,0);Add(43.84,-.96,34);Add(47.88,0);
    Add(52.25,-1.11,36);Add(53.5,1.13,35);Add(58.57,0);
    Add(48.73,.02);Add(41.2,0);
    if(!WardNeedle)Failed=true;
   }
   Add(0,0);
   Add(36,0);Add(36,-8);Add(24,-8);Add(24,0);Add(0,0);
  }
  Add(0,3.81,3);Add(0,14);Add(0,29);Add(0,1);Add(-1,0);
  }
  LastFrame=FPlatformTime::Seconds();
 }
 double Now=FPlatformTime::Seconds();if(Now>LastFrame){Times.Add((Now-LastFrame)*1000);FrameAreas.Add(Area());}LastFrame=Now;
 if(ShotClock>0){ShotClock-=D;return;}
 if(Point>=Targets.Num()||Failed){
  if(RegistryVisit){
   const bool Good=!Failed&&Invited&&StampRead&&LetterSorted&&Point==Targets.Num();
   const FIntPoint Size=GEngine->GameViewport->Viewport->GetSizeXY();
   Report+=FString::Printf(TEXT("night=%d frames=%d size=%dx%d\n"),int(Night),Times.Num(),Size.X,Size.Y);
   FString Timing=TEXT("dt_ms,area\n");
   for(int i=0;i<Times.Num();++i)Timing+=FString::Printf(TEXT("%.4f,%s\n"),Times[i],*FrameAreas[i]);
   FFileHelper::SaveStringToFile(Timing,*(ShotFolder/TEXT("visitframes.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
   Report+=FString::Printf(TEXT("result=%s reached=%d/%d invitation=%d signed=%d receipt=%d\n"),Good?TEXT("PASS"):TEXT("BLOCKED"),Point,Targets.Num(),Invited,StampRead,LetterSorted);
   FFileHelper::SaveStringToFile(Report,*(ShotFolder/TEXT("visit.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
   FGenericPlatformMisc::RequestExit(false);return;
  }
  Report+=FString::Printf(TEXT("ward matched=%d sketch=%d active=%d\n"),int(MatchedWard),int(ViewedSketch),int(Calling));
  if(!MatchedWard||!ViewedSketch||Calling)Failed=true;
  Report+=FString::Printf(TEXT("result=%s, reached=%d/%d, mail=%d, frames=%d, size=%dx%d\n"),Failed?TEXT("BLOCKED"):TEXT("PASS"),Point,Targets.Num(),int(Posted),Times.Num(),GEngine->GameViewport->Viewport->GetSizeXY().X,GEngine->GameViewport->Viewport->GetSizeXY().Y);
  FFileHelper::SaveStringToFile(Report,*(ShotFolder/TEXT("walk.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  FString Csv=TEXT("dt_ms,area\n");
  for(int i=0;i<Times.Num();++i)Csv+=FString::Printf(TEXT("%.4f,%s\n"),Times[i],*FrameAreas[i]);
  FFileHelper::SaveStringToFile(Csv,*(ShotFolder/TEXT("frames.csv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
  FGenericPlatformMisc::RequestExit(false);return;
 }
 const auto T=Targets[Point];const auto P=GetActorLocation()*.01;
 FVector To(T.X-P.X,T.Y-P.Y,0);
 RunClock+=D;
 if(RunClock>To.Size()/2+22){Failed=true;Report+=FString::Printf(TEXT("blocked at %.2f %.2f %.2f toward %.2f %.2f\n"),P.X,P.Y,P.Z,T.X,T.Y);return;}
 if(To.Size()<.34){
  int Id=int(T.Z);
  if(Id>=0 && (Id>=5||!Doors[Id].Open)){
   if(Id!=Choice)Failed=true;else Handle(Id);
   ShotClock=.82f;
  }
  Report+=FString::Printf(TEXT("%d arrived %.2f %.2f %.2f action %d actual %d %s\n"),Point,P.X,P.Y,P.Z,Id,Choice,*Area());
  Point++;RunClock=0;return;
 }
 FRotator Rot=To.Rotation();
 Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Rot,D,6));
 auto Local=FRotator(0,-Controller->GetControlRotation().Yaw,0).RotateVector(To.GetSafeNormal());
 Stick=FVector2D(Local.X,Local.Y)*FMath::Min(1.,To.Size()*1.16);
}

