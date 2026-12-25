#include "AstralMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "Components/StaticMeshComponent.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"

// Synthetic events stay inside this game viewport. No desktop focus changes or OS input.
void AAstralWalker::TestViewport(float D)
{
 if(Elapsed<2 || Elapsed<ShotClock)return;
 auto V=GEngine->GameViewport;
 auto Key=[V](const FKey& K,bool b=true){
  V->InputKey(FInputKeyEventArgs(V->Viewport,FInputDeviceId::CreateFromInternalId(0),K,b?IE_Pressed:IE_Released,b?1.f:0.f,false,FPlatformTime::Cycles64()));
 };
 auto Test=[this](bool b,const TCHAR* Title){
  if(!b)Failed=true;
  Report+=FString::Printf(TEXT("%s %s\n"),b?TEXT("PASS"):TEXT("FAIL"),Title);
 };
 const FVector P=GetActorLocation();
 ShotClock=Elapsed+.36f;
 switch(++Shot){
  case 0:Key(EKeys::W);break;
  case 1:Test(P.X>-52&&GetVelocity().X>200,TEXT("W forward"));Key(EKeys::LeftShift);break;
  case 2:Test(GetVelocity().X>420,TEXT("Shift run"));Key(EKeys::W,false);Key(EKeys::LeftShift,false);Key(EKeys::D);break;
  case 3:Test(GetVelocity().Y>160,TEXT("D strafe"));Key(EKeys::D,false);Key(EKeys::A);break;
  case 4:Test(GetVelocity().Y< -160,TEXT("A strafe"));Key(EKeys::A,false);Key(EKeys::S);break;
  case 5:Test(GetVelocity().X< -160,TEXT("S back"));Key(EKeys::S,false);Key(EKeys::N);Key(EKeys::H);break;
  case 6:Test(Night&&Guide,TEXT("N and H"));Key(EKeys::N,false);Key(EKeys::H,false);Key(EKeys::R);break;
  case 7:
   Test(!Guide&&FMath::Abs(P.X+100)<8&&FMath::Abs(P.Y)<8,TEXT("R reset"));
   Key(EKeys::R,false);
   for(auto Axis:{EKeys::MouseX,EKeys::MouseY})V->InputAxis(FInputKeyEventArgs(V->Viewport,FInputDeviceId::CreateFromInternalId(0),Axis,108.f,D,1,FPlatformTime::Cycles64()));
   break;
  case 8:{
   auto Rot=Controller->GetControlRotation().GetNormalized();
   Report+=FString::Printf(TEXT("mouse yaw %.2f pitch %.2f\n"),Rot.Yaw,Rot.Pitch);
   Test(FMath::Abs(Rot.Yaw)>.1&&FMath::Abs(Rot.Pitch)>.1,TEXT("Mouse X Y"));
   Warp(24,-1.49,0,-90,0);break;}
  case 9:Key(EKeys::E);break;
  case 10:Test(Doors[0].Open,TEXT("E opens door"));Key(EKeys::E,false);Key(EKeys::Two);Key(EKeys::P);break;
  case 11:
   Test(!Status[1]&&PrivateRoom,TEXT("2 and P"));
   Test(GEngine->GetMaxFPS()==90.f,TEXT("default cap 90"));Key(EKeys::F6);break;
  case 12:Test(GEngine->GetMaxFPS()==60.f,TEXT("cap 60"));Key(EKeys::F6,false);break;
  case 13:Key(EKeys::F6);break;
  case 14:Test(GEngine->GetMaxFPS()==0.f,TEXT("uncapped"));Key(EKeys::F6,false);break;
  case 15:Key(EKeys::F6);break;
  case 16:
   Test(GEngine->GetMaxFPS()==90.f,TEXT("F6 cycle"));Key(EKeys::F6,false);
   Warp(9.02,-2.19,11,84,-10);Key(EKeys::RightMouseButton);break;
  case 17:
   Test(Zoom<34,TEXT("Right button focuses at cafe"));Key(EKeys::RightMouseButton,false);Key(EKeys::E);break;
  case 18:
   Test(Zoom>73&&FoundCup,TEXT("Release returns to 85 and E reads note"));Key(EKeys::E,false);break;
  case 19:Key(EKeys::E);break;
  case 20:
   Test(Touches==1,TEXT("E strokes cat after note"));Key(EKeys::E,false);
   Warp(-10.60,-.5,11,90,-9);break;
  case 21:Key(EKeys::E);break;
  case 22:Test(InLesson&&Heat<0,TEXT("E lights the wick"));Key(EKeys::E,false);Key(EKeys::W);break;
  case 23:Test(Raised&&PowerIn>-.19f&&FMath::Abs(P.Y+50)<5,TEXT("W raises without movement"));Key(EKeys::W,false);Key(EKeys::S);break;
  case 24:Test(PowerIn<-.16f&&FMath::Abs(P.Y+50)<5,TEXT("S lowers without movement"));Key(EKeys::S,false);Key(EKeys::Escape);break;
  case 25:Test(!InLesson&&!PracticeDone,TEXT("Escape cancels"));Key(EKeys::Escape,false);Key(EKeys::E);break;
  case 26:Test(InLesson,TEXT("E retries"));Key(EKeys::E,false);Key(EKeys::R);break;
  case 27:
   Test(!InLesson&&FMath::Abs(P.X+100)<8,TEXT("Reset safely extinguishes"));Key(EKeys::R,false);Key(EKeys::M);break;
  case 28:Test(OpenAtlas&&AtlasPage==0,TEXT("M opens map at current floor"));Key(EKeys::M,false);Key(EKeys::Right);break;
  case 29:Test(AtlasPage==1,TEXT("Right turns page"));Key(EKeys::Right,false);Key(EKeys::SpaceBar);break;
  case 30:Test(AtlasPage==0,TEXT("Space returns to location"));Key(EKeys::SpaceBar,false);Key(EKeys::Left);break;
  case 31:Test(AtlasPage==12,TEXT("Left wraps to garden district"));Key(EKeys::Left,false);Key(EKeys::Escape);break;
  case 32:Test(!OpenAtlas,TEXT("Escape closes map"));Key(EKeys::Escape,false);
   Warp(2.32,-.04,36,-41.88,21);Top=true;SetNight(false);break;
  case 33:Key(EKeys::E);break;
  case 34:
   Test(Telescope&&Zoom<33&&FieldStars&&!FieldStars->IsVisible(),TEXT("Enter eyepiece, sky points hidden by day"));
   Key(EKeys::E,false);Key(EKeys::W);ShotClock=Elapsed+.84f;break;
  case 35:
   Key(EKeys::W,false);
   Test(Zoom<14.6f&&HeldField==0&&!SeenMarks,TEXT("Daylight blocks observation even at high magnification"));
   Test(FMath::Abs(P.X-232)<4&&FMath::Abs(P.Y+4)<4,TEXT("No walking under magnification"));
   Key(EKeys::S);break;
  case 36:
   Test(Field>17.8f,TEXT("S widens the field"));Key(EKeys::S,false);Key(EKeys::N);
   Controller->SetControlRotation(FRotator(27,-49,0));Key(EKeys::W);break;
  case 37:
   Test(HeldField==0&&Night&&FieldStars&&FieldStars->IsVisible(),TEXT("Out of alignment, night points visible"));
   Key(EKeys::N,false);Key(EKeys::W,false);Key(EKeys::SpaceBar);ShotClock=Elapsed+1.035f;break;
  case 38:
   Test(FMath::Abs(ShiftX)<.03&&FMath::Abs(ShiftY)<.03&&HeldField>0,TEXT("Space centres the scope"));
   Key(EKeys::SpaceBar,false);
   FScreenshotRequest::RequestScreenshot(ShotFolder/TEXT("Eyepiece.png"),false,false);
   ShotClock=Elapsed+1.39f;break;
  case 39:
   Test(SeenMarks&&!CopiedMarks&&ChartInk&&!ChartInk->IsVisible(),TEXT("Sighted stars, chart still blank"));
   Key(EKeys::Escape);break;
  case 40:
   Key(EKeys::Escape,false);Test(!Telescope&&Zoom>71,TEXT("Esc restores walking field"));
   Warp(6.19,4.593,36,-91,-29);break;
  case 41:Key(EKeys::E);break;
  case 42:
   Key(EKeys::E,false);
   Test(CopiedMarks&&ChartInk&&ChartInk->IsVisible(),TEXT("E writes six ink marks on the physical sheet"));
   FScreenshotRequest::RequestScreenshot(ShotFolder/TEXT("Ink.png"),false,false);break;
  case 43:Key(EKeys::E);break;
  case 44:
   Key(EKeys::E,false);
   Test(CopiedMarks&&Notice.Contains(TEXT("六枚墨点"))&&ChartInk&&ChartInk->IsVisible(),TEXT("Re-reading keeps the six original marks"));
   Key(EKeys::R);break;
  case 45:
   Key(EKeys::R,false);Warp(43.84,-.71,0,-90,-8);Key(EKeys::RightMouseButton);break;
  case 46:
   Test(Zoom<48.f&&Zoom>=38.9f&&Choice==34,TEXT("Right mouse inspects the locator at ground level"));
   Key(EKeys::RightMouseButton,false);Key(EKeys::E);break;
  case 47:
   Test(Zoom>76.f&&Calling&&WardReceipt&&!WardReceipt->IsVisible(),TEXT("E starts the exercise without marking the register"));Key(EKeys::E,false);Key(EKeys::R);break;
  case 48:
   Test(!Calling&&!MatchedWard&&FMath::Abs(P.X+100)<8,TEXT("R returns and cancels pending location check"));
   Key(EKeys::R,false);Warp(43.84,-.59,0,-90,-8);break;
  case 49:Key(EKeys::E);break;
  case 50:Key(EKeys::E,false);Warp(53.48,1.02,0,89,-29);break;
  case 51:Key(EKeys::E);break;
  case 52:
   Test(MatchedWard&&!Calling&&WardReceipt&&WardReceipt->IsVisible(),TEXT("E acknowledges the locator and adds the green ink seal"));
   Key(EKeys::E,false);Warp(52.193,-1.29,0,-89,-31);break;
  case 53:Key(EKeys::E);break;
  case 54:
   Key(EKeys::E,false);Test(ViewedSketch&&MatchedWard,TEXT("E reads the bedside drawing, acknowledgement preserved"));
   Key(EKeys::R);break;
  case 55:Key(EKeys::R,false);Warp(-3.2,2.47,11,0,0);break;
  case 56:Test(Dock==0&&Choice==9,TEXT("On the library lift"));Key(EKeys::F);break;
  case 57:Test(Moving&&Destination==1,TEXT("F starts lift to L3"));Key(EKeys::F,false);ShotClock=Elapsed+4.01f;break;
  case 58:Test(!Moving&&Dock==1&&FMath::Abs(P.Z-2124)<5,TEXT("L3 stop and eye height"));Key(EKeys::G);break;
  case 59:Test(Moving&&Destination==0,TEXT("G descends"));Key(EKeys::G,false);ShotClock=Elapsed+4.01f;break;
  case 60:Test(!Moving&&Dock==0&&FMath::Abs(P.Z-1190)<5,TEXT("Back to library"));Warp(-23.42,24,-1.2,180);break;
  case 61:Test(Choice==60&&!GatePass[0],TEXT("Unregistered bridge"));Key(EKeys::W);ShotClock=Elapsed+1.32f;break;
  case 62:Test(P.X>-2480&&P.X<-2350,TEXT("Closed bridge blocks W"));Key(EKeys::W,false);Key(EKeys::E);break;
  case 63:Test(GatePass[0],TEXT("E registers visitor"));Key(EKeys::E,false);Key(EKeys::W);ShotClock=Elapsed+1.31f;break;
  case 64:Test(P.X<-2570,TEXT("Open bridge permits W"));Key(EKeys::W,false);Warp(0,33,-1.2,0);break;
  case 65:Key(EKeys::B);break;
  case 66:Test(Festival&&Night,TEXT("B opens festival after chart"));Key(EKeys::B,false);break;
  case 67:Key(EKeys::B);break;
  case 68:
   Test(!Festival,TEXT("B closes festival"));Key(EKeys::B,false);
   Key(EKeys::J);break;
  case 69:Test(Guide&&Journal,TEXT("J opens field journal"));Key(EKeys::J,false);
   FScreenshotRequest::RequestScreenshot(ShotFolder/TEXT("Journal.png"),true,false);break;
  case 70:Key(EKeys::E);break;
  case 71:Test(Guide&&Journal&&JournalMore,TEXT("E turns to faculty and instruments"));Key(EKeys::E,false);
   FScreenshotRequest::RequestScreenshot(ShotFolder/TEXT("VisitBook.png"),true,false);break;
  case 72:Key(EKeys::Left);break;
  case 73:Test(Guide&&Journal&&!JournalMore,TEXT("Left returns to original stamps"));Key(EKeys::Left,false);break;
  case 74:Key(EKeys::J);break;
  case 75:
   Test(!Guide&&!Journal,TEXT("J closes field journal"));Key(EKeys::J,false);Key(EKeys::Escape);break;
  case 76:
   Test(TripOptions&&LookPercent==100&&!FlipY,TEXT("Escape opens options"));
   Key(EKeys::Escape,false);Key(EKeys::Right);Key(EKeys::I);Key(EKeys::W);break;
  case 77:
   Test(TripOptions&&LookPercent==105&&FlipY&&GetVelocity().Size2D()<1,TEXT("Adjust sensitivity, invert and block W"));
   FScreenshotRequest::RequestScreenshot(ShotFolder/TEXT("TripOptions.png"),true,false);
   Key(EKeys::Right,false);Key(EKeys::I,false);Key(EKeys::W,false);Key(EKeys::Home);break;
  case 78:
   Test(TripOptions&&LookPercent==100&&!FlipY,TEXT("Home restores controls"));Key(EKeys::Home,false);Key(EKeys::Escape);break;
  case 79:Test(!TripOptions,TEXT("Escape resumes"));Key(EKeys::Escape,false);Key(EKeys::W);break;
  case 80:Test(GetVelocity().Size2D()>120,TEXT("Walking resumes after closing options"));Key(EKeys::W,false);Key(EKeys::Escape);break;
  default:
   Test(TripOptions,TEXT("Options reopen before exit"));Key(EKeys::Escape,false);Key(EKeys::J,false);
   Report+=Failed?TEXT("FAIL\n"):TEXT("PASS\n");
   FFileHelper::SaveStringToFile(Report,*(ShotFolder/TEXT("keys.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
   if(TripOptions&&!Failed){Key(EKeys::Enter);ShotClock=Elapsed+4.0f;}
   else FGenericPlatformMisc::RequestExit(false);
 }
}
