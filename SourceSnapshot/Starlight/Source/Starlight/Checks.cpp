#include "AstralMode.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"

void AAstralWalker::TogglePrivacy()
{
 FVector P=GetActorLocation()*.01;
 if(P.Y<-3&&P.X>30&&P.X<42.16&&P.Z<10){Say(TEXT("请先离开晴窗陪伴室，再开始单独谈话。"));return;}
 if((P-Doors[1].Center*.01).Size2D()<2.32||(P-Doors[2].Center*.01).Size2D()<2.32){Say(TEXT("请先离开门口"));return;}
 PrivateRoom=!PrivateRoom;
 if(PrivateRoom)Doors[1].Open=Doors[2].Open=false;
 Say(PrivateRoom?TEXT("私谈中  ·  两扇门外的星灯已亮起"):TEXT("谈话结束  ·  晴窗陪伴室已开放"));
}
void AAstralWalker::ToggleShift(int Slot)
{
 Status[Slot]=!Status[Slot];Sfx(TEXT("star"),Beacons[Slot]->GetComponentLocation());
 Say(FString(Slot==0?TEXT("喵白"):Slot==1?TEXT("闹闹"):TEXT("六七"))+(Status[Slot]?TEXT("  ·  正在当值"):TEXT("  ·  外出巡查")));
}
void AAstralWalker::RunChecks()
{
 if(Elapsed<2||ShotClock>Elapsed||Moving)return;
 auto Test=[this](bool Good,const TCHAR* Name){
  Report+=FString(Good?TEXT("PASS "):TEXT("FAIL "))+Name+TEXT("\n");
  if(!Good)Failed=true;
 };
 auto Solid=[this](double X,double Y,double H=0){
  FCollisionQueryParams Q(SCENE_QUERY_STAT(CampusQA),false,this);
  return GetWorld()->OverlapBlockingTestByChannel(FVector(X*100,Y*100,H*100+90),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(29,87),Q);
 };
 auto ShotNow=[this](const TCHAR* Name){
  FScreenshotRequest::RequestScreenshot(ShotFolder/(FString(Name)+TEXT(".png")),false,false);
 };
 // Capture a settled HUD before the next scripted action can move the camera.
 if(RunClock==0&&(Shot==-1||Shot==5||Shot==12||Shot==17)){
  ShotNow(Shot==-1?TEXT("Guide_Start"):Shot==5?TEXT("Letter"):Shot==17?TEXT("Invitation"):TEXT("Journal"));
  ShotClock=Elapsed+.28f;RunClock=1;return;
 }
 RunClock=0;
 ShotClock=Elapsed+.92;
 switch(++Shot)
 {
  case 0:
   Test(Solid(4.268,12.464,-1.2)&&Solid(-4.268,12.464,-1.2)&&!Solid(0,12.464,-1.2),TEXT("both gate sculptures with clear stair axis"));
   Test(Sunbeam&&Sunbeam->IsVisible()&&Sunbeam->GetInstanceCount()>0,TEXT("window dust under daylight"));
   Test(!Glints.IsEmpty()&&Glints[0]->IsVisible(),TEXT("daylight stained glass projection"));
   Test(!Solid(0,0)&&!Solid(24,0)&&!Solid(36,-8),TEXT("hall, turn and companion path free"));
   Test(Solid(24,-3)&&Solid(36,-3)&&Solid(30,-8)&&Solid(0,6),TEXT("closed doors have physical collision"));
   Test(Solid(18,-8)&&Solid(20.82,-11)&&Solid(25,-10.5)&&Solid(28,-11.8),TEXT("office, pet stairs, desk and staff barrier"));
   Test(Solid(15,3)&&Solid(11.98,-2.58)&&Solid(36.8,-13.12)&&Solid(37.68,-10.34),TEXT("glazing, pillar, sofa and tea table"));
   Test(!Solid(16,53,-1.2)&&Solid(12,53,-1.2)&&Solid(20,53,-1.2),TEXT("south-east gate center and guarded edges"));
   Test(!Solid(60.49,79.83,.2)&&Solid(59.19,82.36,.2)&&Solid(61.79,77.29,.2),TEXT("both bridge rails and clear return path"));
   Test(Solid(92,96,.2)&&Solid(95.58,96,.2)&&!Solid(97.83,96,.2),TEXT("fountain basin and open mosaic"));
   Test(Solid(94.62,104.87,.2)&&!Solid(95.46,107.72,.2),TEXT("herbarium bed and outside ambulatory"));
   Test(Solid(-6,-3.5)&&!Solid(-10,-2)&&!Solid(-19.5,0),TEXT("closed refectory door and clean turns"));
   Test(Solid(-31.5,-20.5)&&Solid(-42.7,-9.29)&&!Solid(-31.5,-9),TEXT("hearth and serving counter guarded, nave clear"));
   Test(Solid(-23.07,-1.94)&&Solid(-37.65,-15.14)&&!Solid(-29.05,-8.98),TEXT("dinner tables and cross aisle"));
   Test(Solid(24.8,25,-1.2)&&Solid(-24.8,25,-1.2)&&Solid(-16,53.54,-1.2)&&Solid(0,53,-1.2)&&!Solid(0,13,-1.2),TEXT("plaza boundary with stair approach"));
   Handle(4);Test(!Doors[4].Open,TEXT("office rejects ordinary student"));
   TogglePrivacy();Handle(1);Handle(2);break;
  case 1:
   Test(PrivateRoom&&!Doors[1].Open&&!Doors[2].Open&&Crystals[3]->IsVisible()&&Crystals[4]->IsVisible(),TEXT("two locks with both privacy stars"));
   TogglePrivacy();Handle(1);Handle(2);Handle(0);
   Warp(24,-6,0,-90,5);ToggleShift(0);break;
  case 2:
   Test(!Solid(30,-8)&&!Solid(36,-3)&&!Solid(24,-3),TEXT("open geometry clears all three doorways"));
   Test(!Crystals[0]->IsVisible()&&Crystals[1]->IsVisible()&&Crystals[2]->IsVisible(),TEXT("first lantern patrol"));
   ShotNow(TEXT("Patrol"));ToggleShift(0);ToggleShift(1);break;
  case 3:
   Test(!Crystals[1]->IsVisible()&&Crystals[0]->IsVisible(),TEXT("second lantern patrol"));ToggleShift(1);ToggleShift(2);break;
  case 4:
   Test(!Crystals[2]->IsVisible()&&Crystals[1]->IsVisible(),TEXT("third lantern patrol"));ToggleShift(2);
   Warp(23,-9.47,0,-90,-18);break;
  case 5:
   Test(Choice==6,TEXT("letter in reach"));Handle(Choice);Handle(Choice);
   Test(Posted&&Notice.Contains(TEXT("重复")),TEXT("only one letter per visit"));break;
  case 6:
   Warp(34,-7.45,0,-48,0);TogglePrivacy();
   Test(!PrivateRoom&&Doors[1].Open&&Doors[2].Open,TEXT("no locking player in companion room"));break;
  case 7:
   Warp(24,-3,0,90);Handle(0);Test(Doors[0].Open,TEXT("cannot shut door on player"));
   Warp(-4.11,0,0,180);break;
  case 8:
   Test(Choice==8&&Roof,TEXT("permit desk enabled"));Handle(Choice);
   Test(Permit&&GetActorLocation().Z<105,TEXT("permit granted without teleport"));
   Warp(-3.2,2.47,11,90);break;
  case 9:
   Test(Choice==9&&Car&&LiftFloor,TEXT("boarding point"));SetNight(true);Handle(Choice);break;
  case 10:
   Test(Sunbeam&&!Sunbeam->IsVisible(),TEXT("window dust hidden at night"));
   Test(!Glints.IsEmpty()&&!Glints[0]->IsVisible(),TEXT("no solar pattern at night"));
   Test(Train.Num()==6&&Train[0]&&Train[1]&&Train[2]&&Train[3]&&Train[4]&&Train[5]&&Train[3]->GetComponentQuat().AngularDistance(FQuat::Identity)>.87,TEXT("six winding wheels and travelled shaft rotation"));
   Test(GetActorLocation().Z>3600&&Top&&Choice==9,TEXT("roof landing and return"));
   Test(Solid(-.84,1.037,36)&&Solid(-.84,3.903,36)&&!Solid(-.81,2.47,36),TEXT("both landing finials and central exit"));
   Test(Solid(-1.82,-8.88,11)&&Solid(1.82,-8.88,0)&&Solid(0,-15.69,8.25),TEXT("stair drop guards and north window"));
   Test(Solid(9.02,-1.06,11)&&!Solid(6.03,-2.35,11)&&!Solid(8.93,-2.14,11),TEXT("cafe table, threshold and aisle"));
   Test(Solid(4.45,-1.95,36)&&Solid(6.35,3.42,36)&&Solid(-4.65,-3.05,36),TEXT("instrument and chart collision"));
   SetNight(false);SetNight(true);
   Test(NextPeal>Elapsed&&Chimes.Num()==3&&Chimes[0]&&Chimes[1]&&Chimes[2],TEXT("dusk bell sequence at roof"));
   Warp(2.32,-.04,36,-42,22);break;
  case 11:
   Test(Chimes[1]&&!Chimes[1]->GetComponentQuat().Equals(FQuat::Identity,.002),TEXT("hanging bronze bell swings"));
   Test(Choice==10,TEXT("telescope in reach"));Handle(10);Test(Telescope,TEXT("telescope on"));Handle(10);
   Warp(6.24,4.47,36,-94,-32);break;
  case 12:
   Test(Choice==11,TEXT("journal in reach"));Handle(Choice);break;
  case 13:
   Warp(-3.2,2.47,35.46,0);break;
  case 14:
   Test(Choice==9,TEXT("car available upstairs"));Handle(9);break;
  case 15:
   Test(FMath::Abs(GetActorLocation().Z-1190)<10&&!Top,TEXT("returned to library"));
   SetNight(false);Warp(24,-9.5,0,-90,-7);break;
  case 16:
   Test(Choice==5&&Posted&&!Invited,TEXT("mail alone does not grant entry"));
   Handle(5);ToggleShift(0);break;
  case 17:
   Test(!Status[0]&&Choice!=18&&!Invited,TEXT("no new pass while on patrol"));
   ToggleShift(0);break;
  case 18:
   Test(Choice==18&&TokenCard&&TokenCard->IsVisible(),TEXT("duty lamp and signed invitation visible"));
   Handle(Choice);Warp(19.98,-8,0,180);break;
  case 19:
   Test(Choice==4&&Invited,TEXT("guest pass unlocks left office door"));Handle(Choice);break;
  case 20:
   Test(Doors[4].Open&&!Solid(18.,-8),TEXT("visitor door clears its jamb"));
   Test(Solid(11.75,-8)&&!Solid(13.05,-8)&&!Solid(14.99,-5.32),TEXT("desk and pigeonhole approach"));
   Warp(18,-8,0,180);Handle(4);Test(Doors[4].Open,TEXT("visitor door cannot close through guest"));
   Warp(14.99,-5.32,0,90,-19);break;
  case 21:
   Test(Choice==17,TEXT("shared tray reachable"));Handle(Choice);
   Test(!LetterSorted,TEXT("sign in before retrieving receipt"));Warp(13.05,-8,0,180,-19);break;
  case 22:
   Test(Choice==16,TEXT("visitor ledger reachable"));Handle(Choice);Warp(14.99,-5.32,0,90,-19);break;
  case 23:
   Handle(Choice);Test(StampRead&&LetterSorted&&Receipt&&!Receipt->IsVisible(),TEXT("collect one receipt"));
   Warp(15.74,-8,0,0);break;
  case 24:
   Handle(4);Test(!Doors[4].Open,TEXT("close office from inside"));break;
  case 25:
   Test(Solid(18,-8),TEXT("office closed collision restored"));Handle(4);break;
  case 26:
   Test(Doors[4].Open&&!Solid(18.,-8),TEXT("leave office from inside"));
   Warp(-29.05,-8.98,0,-90,-31);break;
  case 27:
   Test(Choice==23&&Loaf&&Loaf->IsVisible(),TEXT("round loaf on board"));Handle(Choice);
   Test(BreadTaken&&Loaf&&!Loaf->IsVisible(),TEXT("taste roll once and empty plate"));
   Warp(-41.16,-9.3,0,180,-22);break;
  case 28:
   Test(Choice==26&&Brioche&&!Brioche->IsVisible(),TEXT("stove idle"));Handle(Choice);break;
  case 29:
   Test(Cooked&&Choice<0&&Brioche&&Brioche->IsVisible()&&Brioche->GetComponentLocation().Z>10,TEXT("rising loaf locked until done"));
   ShotClock=Elapsed+2.92f;break;
  case 30:
   Test(Choice==27&&Brioche&&Brioche->GetComponentLocation().Z<1.,TEXT("baking finishes"));Handle(Choice);break;
  case 31:
   Test(Choice<0&&CarryBun&&Brioche&&!Brioche->IsVisible(),TEXT("no duplicate dinner in hand"));
   Warp(-29.05,-8.98,0,-90,-31);break;
  case 32:
   Test(Choice==28,TEXT("carry roll back to empty board"));Handle(Choice);break;
  case 33:
   Test(Choice==29&&Loaf&&Loaf->IsVisible()&&!CarryBun&&ServedBun,TEXT("new roll seated on board"));Handle(Choice);break;
  case 34:
   Test(Choice<0&&TastedBun&&Loaf&&!Loaf->IsVisible()&&!ServedBun,TEXT("taste new roll once"));
   Status[0]=true;FoundCup=false;Warp(9.02,-2.19,11,84,-10);break;
  case 35:
   Test(Choice==15&&PetVisible(0),TEXT("basket and cat present"));Handle(Choice);break;
  case 36:
   Test(Choice==30&&FoundCup,TEXT("read note before stroking"));Handle(Choice);break;
  case 37:
   Test(Touches==1&&Choice<0,TEXT("first stroke and cooldown"));ShotClock=Elapsed+.63f;break;
  case 38:
   Test(Choice==30,TEXT("second stroke available"));Handle(Choice);ShotClock=Elapsed+1.43f;break;
  case 39:
   Test(Choice==30&&Touches==2,TEXT("third stroke available"));Handle(Choice);ShotClock=Elapsed+1.43f;break;
  case 40:
   Test(Choice==30&&Touches==3,TEXT("warning before fourth stroke"));Handle(Choice);break;
  case 41:
   Test(Choice<0&&Touches==4&&CatAz<-15,TEXT("fourth stroke rebuffed"));ToggleShift(0);break;
  case 42:
   Test(Choice==15&&!PetVisible(0),TEXT("basket empty while on patrol"));
   ToggleShift(0);Warp(10.53,-2.35,11,0,-25);break;
  case 43:
   Test(Choice==31&&Flow&&Crema&&!Poured,TEXT("brass machine accessible"));Handle(Choice);break;
  case 44:
   Test(Choice<0&&Poured&&Flow&&Flow->IsVisible()&&BrewLever&&FMath::Abs(BrewLever->GetComponentRotation().Roll)>25&&Crema&&Crema->IsVisible(),TEXT("brewing and stream"));
   ShotClock=Elapsed+2.69f;break;
  case 45:
   Test(Choice==32&&Poured&&Flow&&!Flow->IsVisible()&&BrewLever&&FMath::Abs(BrewLever->GetComponentRotation().Roll)<3&&Crema&&Crema->IsVisible(),TEXT("crema ready"));Handle(Choice);break;
  case 46:
   Test(Choice==31&&!Poured&&Crema&&!Crema->IsVisible(),TEXT("cup empty after tasting"));
   Test(!Solid(-5.93,-3.7,11)&&!Solid(-7.11,-3.7,11),TEXT("open west library threshold"));
   Test(Solid(-11.011,-2.493,11)&&Solid(-11.011,-1.71,11),TEXT("chair and desk collision"));
   Test(Solid(-10.6,.61,11)&&!Solid(-10.6,-.51,11),TEXT("lectern and clear aisle"));
   Test(Solid(-10.6,2.39,11)&&!Solid(-10.6,1.64,11),TEXT("chalkboard and teacher passage"));
   Warp(-10.6,-.5,11,90,-10);break;
  case 47:
   Test(Choice==33&&LessonRotor&&LessonDial&&LessonCap&&Pilot&&LessonGlow,TEXT("apparatus and prompt"));Handle(Choice);break;
  case 48:
   Test(InLesson&&Pilot&&Pilot->IsVisible()&&Pilot->GetInstanceCount()==12&&LessonGlow&&LessonGlow->Intensity>1,TEXT("lit wick and spill light"));
   Test(LessonCap&&LessonCap->GetComponentLocation().Z>48&&LessonDial&&FMath::Abs(LessonDial->GetComponentRotation().Pitch)>15,TEXT("snuffer lifts and gauge responds"));
   ShotNow(TEXT("Study"));break;
  case 49:
   Handle(Choice);Test(InLesson&&!PracticeDone,TEXT("early snuff refused"));StopLamp(false);break;
  case 50:
   Test(!InLesson&&Pilot&&!Pilot->IsVisible()&&LessonCap&&LessonCap->GetComponentLocation().Z<1&&LessonGlow&&LessonGlow->Intensity<.1,TEXT("cancel clears flame light and lowers cap"));
   Test(Choice==33,TEXT("retry prompt returns"));
   OpenAtlas=true;AtlasPage=FloorPlan();break;
  case 51:Test(AtlasPage==1,TEXT("second floor plan"));ShotNow(TEXT("MapStudy"));break;
  case 52:Warp(-1,0,0,0);AtlasPage=0;break;
  case 53:Test(FloorPlan()==0,TEXT("ground plan"));ShotNow(TEXT("MapHall"));break;
  case 54:Warp(.2,-.55,36,-90);AtlasPage=2;break;
  case 55:Test(FloorPlan()==2,TEXT("roof plan"));ShotNow(TEXT("MapRoof"));break;
  case 56:Warp(53.65,76,.2,27);AtlasPage=3;break;
  case 57:Test(FloorPlan()==3,TEXT("bridge plan"));ShotNow(TEXT("MapGarden"));break;
  case 58:
   OpenAtlas=false;
   Test(!Solid(42,0)&&!Solid(44,0)&&!Solid(46,0)&&!Solid(58.55,0),TEXT("east threshold, covered passage and ward central aisle clear"));
   Test(Solid(43.84,-2.37)&&Solid(43.84,2.39)&&Solid(60,0),TEXT("rune, opposite wall and ward rose blocked"));
   Test(Solid(52.25,-3.3)&&Solid(53.5,2.17)&&!Solid(54.35,-1.6),TEXT("bed, desk and bedside passage"));
   Warp(43.84,-1.05,0,-90,-8);break;
  case 59:
   Test(Choice==34&&WardNeedle&&WardLamp&&DeskLamp&&!Calling&&WardReceipt&&!WardReceipt->IsVisible(),TEXT("locator, indicator and paired lights"));Handle(Choice);break;
  case 60:
   Test(Calling&&WardLevel>.8&&WardLamp&&WardLamp->Intensity>3&&DeskLamp&&DeskLamp->Intensity>3&&WardSpin>1,TEXT("exercise lights and moving vane"));
   Handle(Choice);break;
  case 61:
   Test(!Calling&&!MatchedWard&&WardLevel<.02f,TEXT("cancellation before desk resets lights without completion"));
   Handle(Choice);Warp(53.5,1.03,0,90,-29);break;
  case 62:
   Test(Calling&&Choice==35&&Area().Contains(TEXT("医疗部")),TEXT("ward desk in reach and correctly labelled"));Handle(Choice);break;
  case 63:
   Test(!Calling&&MatchedWard&&WardLevel<.02f&&WardReceipt&&WardReceipt->IsVisible(),TEXT("location matched, ink seal placed and signal ended"));
   Warp(52.193,-1.28,0,-89,-31);break;
  case 64:
   Test(Choice==36&&!ViewedSketch,TEXT("unfinished watercolour within reach"));Handle(Choice);break;
  case 65:
   Test(ViewedSketch&&MatchedWard&&!Calling,TEXT("watercolour viewed, desk state retained"));break;
  default:OpenAtlas=false;
   Report+=Failed?TEXT("FAIL\n"):TEXT("PASS\n");
   FFileHelper::SaveStringToFile(Report,*(ShotFolder/TEXT("checks.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
   FGenericPlatformMisc::RequestExit(false);break;
 }
}
