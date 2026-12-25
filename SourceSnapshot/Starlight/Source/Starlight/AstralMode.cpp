#include "AstralMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"

#include "GameFramework/PlayerStart.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Async/Async.h"
#include "Misc/ScopeExit.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformFileManager.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"

static FVector Met(double X,double Y,double Z){return FVector(X*100,Y*100,Z*100);}
static FString DataPath(const FString& S){return FPaths::ProjectContentDir()/TEXT("WalkData")/S;}
static TArray<FString> Lines(const FString& S)
{
 TArray<FString> L;
 FFileHelper::LoadFileToStringArray(L,*DataPath(S+TEXT(".txt")));
 return L;
}
static UStaticMesh* ReadMesh(const FString& Name)
{
 auto M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Academy/SM_%s.SM_%s"),*Name,*Name));
 if(!M) UE_LOG(LogTemp,Error,TEXT("Missing asset %s"),*Name);
 return M;
}
AAstralMode::AAstralMode()
{
 DefaultPawnClass=AAstralWalker::StaticClass();HUDClass=AAstralHUD::StaticClass();
}
AActor* AAstralMode::ChoosePlayerStart_Implementation(AController* Player)
{
 return GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(),Met(-1,0,1),FRotator::ZeroRotator);
}
void AAstralMode::StartPlay()
{
 Super::StartPlay();
}
AAstralWalker::AAstralWalker()
{
 PrimaryActorTick.bCanEverTick=true;
 GetCapsuleComponent()->InitCapsuleSize(29,88);
 GetCharacterMovement()->MaxStepHeight=29;
 GetCharacterMovement()->MaxWalkSpeed=255;
 GetCharacterMovement()->MaxAcceleration=1600;
 GetCharacterMovement()->BrakingDecelerationWalking=1600;
 GetCharacterMovement()->bCanWalkOffLedges=false;
 Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
 Camera->SetupAttachment(GetCapsuleComponent());Camera->SetRelativeLocation(FVector(0,0,75));
 Camera->bUsePawnControlRotation=true;Camera->SetFieldOfView(85);
 bUseControllerRotationYaw=true;
 auto& PP=Camera->PostProcessSettings;
 PP.bOverride_AutoExposureMethod=true;PP.AutoExposureMethod=AEM_Manual;
 PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;PP.AutoExposureApplyPhysicalCameraExposure=false;
 PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias=-.9f;
 PP.bOverride_BloomIntensity=true;PP.BloomIntensity=.265;
 PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.23;
 PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=0;
}
UStaticMeshComponent* AAstralWalker::AddMesh(UStaticMesh* M,FVector P,bool Movable)
{
 auto C=NewObject<UStaticMeshComponent>(Campus);
 C->SetMobility(Movable?EComponentMobility::Movable:EComponentMobility::Static);
 C->SetWorldLocation(P);C->SetStaticMesh(M);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 C->RegisterComponent();return C;
}
UBoxComponent* AAstralWalker::AddBox(FVector P,FVector Full,bool Movable)
{
 auto C=NewObject<UBoxComponent>(Campus);
 C->SetMobility(Movable?EComponentMobility::Movable:EComponentMobility::Static);
 C->SetWorldLocation(P);C->SetBoxExtent(Full*.5);
 C->SetCollisionProfileName(TEXT("BlockAll"));
 C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
 C->SetGenerateOverlapEvents(false);C->RegisterComponent();return C;
}
UPointLightComponent* AAstralWalker::Lamp(FVector P,float Power,float Radius,float Temp)
{
 auto C=NewObject<UPointLightComponent>(Campus);
 C->SetMobility(EComponentMobility::Movable);C->SetWorldLocation(P);
 C->SetUseTemperature(true);C->SetTemperature(Temp);
 C->SetVolumetricScatteringIntensity(.075f);C->SetAttenuationRadius(Radius*100);C->SetSourceRadius(9);C->SetCastShadows(false);
 C->SetIntensityUnits(ELightUnits::Lumens);C->SetIntensity(Power);C->RegisterComponent();return C;
}
void AAstralWalker::CreateCampus()
{
 Campus=GetWorld()->SpawnActor<AActor>();
 TArray<AActor*> Placed;
 UGameplayStatics::GetAllActorsWithTag(GetWorld(),TEXT("GalleryAssembly"),Placed);
 Train.SetNum(6);
 Instruments.SetNum(4);
 Demonstrations.SetNum(15);
 InkGlyphs.SetNum(3);
 RoseLight=Lamp(Met(84.962,73.453,2.047),0,1.858,3700);
 RoseLight->SetLightColor(FLinearColor(1,.29f,.43f));
 for(int k=-1;k<=1;k++){
  auto* Beam=Lamp(Met(134.542+.258*k,-49.709+.353*k,32.932),0,.511,7300);
  Beam->SetSourceRadius(10);Beam->SetSpecularScale(.06f);
  Beam->SetLightColor(FLinearColor(.33f,.86f,1));
  InkLights.Add(Beam);
 }
 Chimes.SetNum(3);Director.SetNum(6);
 for(auto& Name:Lines(TEXT("parts")))
 {
  if(LoadExhibit(Name))continue;
  const int Medium=Name.StartsWith(TEXT("InkPaper"))?0:Name.StartsWith(TEXT("InkSlate"))?1:Name.StartsWith(TEXT("InkMetal"))?2:-1;
  if(Medium>=0){
   auto* Mark=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);
   Mark->SetVisibility(false);Mark->SetCastShadow(false);
   InkGlyphs[Medium]=Mark;continue;
  }
  if(Name.StartsWith(TEXT("Noel"))){
   UStaticMesh* Part=ReadMesh(Name);
   if(Name.StartsWith(TEXT("NoelFlurry"))){
    for(int Index=0;Index<5;Index++){
     auto Flake=AddMesh(Part,FVector::ZeroVector,true);
     Snow.Add(Flake);Flake->SetVisibility(false);Flake->SetCastShadow(false);
    }
   }else if(Name.StartsWith(TEXT("NoelSky"))){
    Constellation=AddMesh(Part,FVector::ZeroVector,true);
    Constellation->SetCastShadow(false);Constellation->SetVisibility(false);
   }else{
    auto Kiosk=AddMesh(Part,FVector::ZeroVector,true);
    Kiosk->SetVisibility(false);Stalls.Add(Kiosk);
   }
   continue;
  }
  if(Name.StartsWith(TEXT("PortSeal_"))||Name.StartsWith(TEXT("Portcullis_")))continue;
  if(Name.StartsWith(TEXT("Kinetic"))){
   const int Index=int(Name[7]-'0');
   if(Index>=0&&Index<4){
    auto* Mover=ReadMesh(Name);
    Instruments[Index]=AddMesh(Mover,FVector::ZeroVector,true);
    if(Index==0)SecondFire=AddMesh(Mover,FVector::ZeroVector,true);
   }
   continue;
  }
  if(Name.StartsWith(TEXT("LessonDial_"))){LessonDial=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);continue;}
  if(Name.StartsWith(TEXT("LessonRotor_"))){LessonRotor=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);continue;}
  if(Name.StartsWith(TEXT("LessonCap_"))){LessonCap=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);continue;}
  if(Name.StartsWith(TEXT("Meow"))){
   static const TCHAR* Pieces[]={TEXT("MeowHead_"),TEXT("MeowIris_"),TEXT("MeowSleep_"),
     TEXT("MeowBrush_"),TEXT("MeowMantle_"),TEXT("MeowCollar_")};
   for(int i=0;i<6;i++)if(Name.StartsWith(Pieces[i])){
    Director[i]=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);
    Director[i]->SetVisibility(i!=2);
   }
   continue;
  }
  if(Name.StartsWith(TEXT("BrewLever_"))){
   BrewLever=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);continue;
  }
  if(Name.StartsWith(TEXT("BrewCup_"))||Name.StartsWith(TEXT("BrewStream_"))){
   auto* BrewPiece=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);
   BrewPiece->SetVisibility(false);
   if(Name.StartsWith(TEXT("BrewCup_")))Crema=BrewPiece;else Flow=BrewPiece;
   continue;
  }
  if(Name.StartsWith(TEXT("Chime"))){
   const int Index=FCString::Atoi(*Name.Mid(5,1));
   if(Chimes.IsValidIndex(Index))Chimes[Index]=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);
   continue;
  }
  if(Name.StartsWith(TEXT("GuestPass_"))){
   TokenCard=AddMesh(ReadMesh(Name),Met(24,-10.79,1.54),true);
   TokenCard->SetVisibility(false);continue;
  }
  if(Name.StartsWith(TEXT("FireTip_"))){
   Tongues=NewObject<UInstancedStaticMeshComponent>(Campus);
   Tongues->SetMobility(EComponentMobility::Movable);
   Tongues->SetStaticMesh(ReadMesh(Name));
   Tongues->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Tongues->SetCanEverAffectNavigation(false);
   Tongues->SetCastShadow(false);
   Tongues->SetWorldLocation(Met(-31.5,-20.50,.53));
   Tongues->RegisterComponent();
   Pilot=NewObject<UInstancedStaticMeshComponent>(Campus);
   Pilot->SetMobility(EComponentMobility::Movable);
   Pilot->SetStaticMesh(Tongues->GetStaticMesh());
   Pilot->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Pilot->SetCanEverAffectNavigation(false);
   Pilot->SetCastShadow(false);
   Pilot->SetWorldLocation(Met(-10.6,.61,12.26));
   Pilot->SetVisibility(false);
   Pilot->RegisterComponent();
   LessonGlow=Lamp(Met(-10.6,.56,12.41),0,2.4,1930);
   Ember=Lamp(Met(-31.5,-19.93,1.426),402,6.75,1985);
   Stove=Lamp(Met(-42.66,-9.3,1.79),0,3.25,2850);
   continue;
  }
  if(Name.StartsWith(TEXT("Loaf_"))){Loaf=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);continue;}
  if(Name.StartsWith(TEXT("Brioche_"))){Brioche=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);Brioche->SetVisibility(false);continue;}
  if(Name.StartsWith(TEXT("SpringDroplet_"))){
   Mist=NewObject<UInstancedStaticMeshComponent>(Campus);
   Mist->SetMobility(EComponentMobility::Movable);
   Mist->SetStaticMesh(ReadMesh(Name));
   Mist->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Mist->SetCanEverAffectNavigation(false);
   Mist->SetCastShadow(false);
   Mist->SetWorldLocation(Met(92,96,.837));
   Mist->RegisterComponent();
   continue;
  }
  if(Name.StartsWith(TEXT("Offering_"))){
   Offering=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);
   Offering->SetVisibility(false);continue;
  }
  if(Name.StartsWith(TEXT("Ripples_"))){
   Ripples=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);
   Ripples->SetCastShadow(false);Ripples->SetVisibility(false);
   Response=Lamp(Met(92,96,1.06),0,3.08,6380);
   Response->SetLightColor(FLinearColor(.23f,.89f,.78f));continue;
  }
  if(Name.StartsWith(TEXT("Receipt_"))){
   Receipt=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);continue;
  }
  if(Name.StartsWith(TEXT("Firmament_"))){
   Firmament=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);
   Firmament->SetCastShadow(false);Firmament->SetTranslucentSortPriority(-200);
   continue;
  }
  if(Name.StartsWith(TEXT("SunbeamMote_"))){
   Sunbeam=NewObject<UInstancedStaticMeshComponent>(Campus);
   Sunbeam->SetMobility(EComponentMobility::Movable);Sunbeam->SetStaticMesh(ReadMesh(Name));
   Sunbeam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Sunbeam->SetCastShadow(false);Sunbeam->SetCanEverAffectNavigation(false);
   Sunbeam->RegisterComponent();continue;
  }
  if(Name.StartsWith(TEXT("Escapement"))){
   int Slot=FCString::Atoi(*Name.Mid(10));
   if(Train.IsValidIndex(Slot))Train[Slot]=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);
   continue;
  }
  if(Name.StartsWith(TEXT("WardReceipt_"))){
   WardReceipt=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);WardReceipt->SetCastShadow(false);WardReceipt->SetVisibility(false);continue;
  }
  if(Name.StartsWith(TEXT("WardNeedle_"))){
   WardNeedle=AddMesh(ReadMesh(Name),Met(43.84,-2.006,1.445),true);WardNeedle->SetCastShadow(false);
   WardLamp=Lamp(Met(43.84,-1.739,1.445),0,2.39,5900);WardLamp->SetLightColor(FLinearColor(.27f,1,.79f));
   DeskLamp=Lamp(Met(53.5,2.046,1.499),0,1.538,6100);DeskLamp->SetLightColor(FLinearColor(.33f,1,.821f));
   continue;
  }
  if(Name.StartsWith(TEXT("FieldStars_"))){
   FieldStars=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);FieldStars->SetCastShadow(false);continue;
  }
  if(Name.StartsWith(TEXT("ChartInk_"))){
   ChartInk=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);ChartInk->SetCastShadow(false);
   ChartInk->SetVisibility(false);continue;
  }
  if(Name.StartsWith(TEXT("Noon_"))){
   auto C=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);C->SetCastShadow(false);
   Glints.Add(C);continue;
  }
  if(Name.StartsWith(TEXT("Lift_"))){
   Car=AddMesh(ReadMesh(Name),Met(-3.2,2.47,11),true);
   LiftFloor=AddBox(Met(-3.2,2.47,10.88),FVector(300,300,24),true); continue;
  }
  if(Name.StartsWith(TEXT("Zodiac_"))){Sphere=AddMesh(ReadMesh(Name),Met(-4.65,-3.05,40.24),true);continue;}
  if(Name.StartsWith(TEXT("Seal_"))){Envelope=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);continue;}
  if(Name.StartsWith(TEXT("Bell_"))){Bell=AddMesh(ReadMesh(Name),FVector::ZeroVector,true);continue;}
  if(Placed.Num()>0 && !Name.StartsWith(TEXT("Stars_")) && !Name.StartsWith(TEXT("Orb_")) && !Name.StartsWith(TEXT("Door_"))){
   if(Name.Contains(TEXT("Terrace")))Roof=true;
   continue;
  }
  UStaticMesh* M=ReadMesh(Name);
  if(Name.StartsWith(TEXT("Door_"))){DoorPanel=M;continue;}
  if(Name.StartsWith(TEXT("Orb_"))){Orb=M;continue;}
  if(Name.StartsWith(TEXT("Stars_"))){Stars=AddMesh(M,FVector::ZeroVector,true);Stars->SetCastShadow(false);continue;}
  if(Name.Contains(TEXT("Terrace"))||Name.Contains(TEXT("Observ")))Roof=true;
  auto C=AddMesh(M,FVector::ZeroVector);
  if(Name.Contains(TEXT("Pane")))C->SetCastShadow(false);
 }
 InstallExhibits();
 for(auto Kind:{TEXT("blocks"),TEXT("lights")})
 for(auto& Line:Lines(Kind))
 {
  TArray<FString> Cols;
  if(Line.ParseIntoArrayWS(Cols)!=6)continue;
  double V[6];for(int i=0;i<6;i++)V[i]=FCString::Atod(*Cols[i]);
  auto P=Met(V[0],V[1],V[2]);
  if(Kind[0]=='b')AddBox(P,Met(V[3],V[4],V[5]));
  else {
   const bool Gallery=V[0]>5&&V[0]<42&&fabs(V[1])<=3.1;
   const bool Altar=V[0]>18&&V[0]<30&&V[1]<-3&&V[1]>-16;
   float Scale=Gallery?(.314f+.118f*FMath::Sin(float(V[0])*.764f)):(Altar?.404f:.47f);
   if(V[1]>53.)Scale=.61f;
   if(V[2]>35)Scale=.493f;
   if(V[2]>10.95&&V[2]<16&&V[0]>6&&V[0]<12.2&&V[1]<.2&&V[1]>-5.)Scale*=1.42f;
   if(Altar&&V[5]>4060)Scale*=.83f;
   if(V[0]>30&&V[1]< -3&&V[5]>4060)Scale*=.7f;
   const bool Infirmary=V[0]>45.67&&V[0]<60.4&&FMath::Abs(V[1])<5.2&&V[2]<11.;
   if(Infirmary)Scale*=V[5]>4100?.562f:(V[2]>3.3?.76f:1.084f);
   // The two practicals beside the hoist use a virtual diffuse source
   // displaced into the room. This keeps their bounce clear of the drum.
   const bool Reading=FMath::Abs(V[0])<5.72&&FMath::Abs(V[1])<5.68&&V[2]>13.86&&V[2]<18.1;
   const bool LiftReturn=Reading&&V[0]<-1.4&&FMath::IsNearlyEqual(V[3],483.,.01);
   if(LiftReturn){
    P+=V[1]>0.?Met(1.06,-.365,.32):Met(.43,-.95,.32);
    Scale*=.72f;
   }
   // Separate the soot-dark stair flights and recesses from window light.
   const bool Furnace=V[0]<-117.5&&V[0]>-136&&V[1]<-17.&&V[1]>-45.&&V[2]>3.7;
   const bool Bindery=V[0]>105.&&V[0]<125.&&V[1]<-2.&&V[1]>-34.6&&V[2]>5.5;
   const bool Greenway=V[0]>118.&&V[0]<138.&&V[1]>68.&&V[1]<90.5;
   const bool Music=V[0]<-112.&&V[0]>-129.&&V[1]>89.7&&V[1]<108;
   const bool LoftWell=V[0]>17.8&&V[0]<30.&&V[1]<-15&&V[1]>-23.1;
   const bool Below=V[2]<-4.&&FMath::Abs(V[0])<16.&&FMath::Abs(V[1])<15.;
   if(LoftWell&&V[2]>5.1)Scale*=.675f;
   if(Greenway)Scale*=V[5]>4450?.757f:.693f;
   if(Bindery)Scale*=.793f;
   if(Furnace&&V[5]<3200&&V[3]>552)Scale*=.863f;
   if(Below&&V[2]<-18)Scale*=.612f;
   // HearthwingsCinderWalk pendants at bridge stations 5.210 and 11.114.
   // The original 3.96 m cutoff missed the 4.59 m diagonal to mid-bay.
   const bool BridgePendants=!FlowLegacy && V[3]==321. && V[5]==2950.
       && FMath::Abs(V[2]-7.265)<.002 &&
       ((FMath::Abs(V[0]+114.375126)<.002 && FMath::Abs(V[1]+18.659429)<.002) ||
        (FMath::Abs(V[0]+119.639008)<.002 && FMath::Abs(V[1]+21.333147)<.002));
   // Photometric equivalence along the axis of each overhead reflector.
   if(!ArcOriginalLight&&Altar&&V[0]==24.&&(V[3]==1820.||V[3]==1520.)){
    const bool Desk=V[3]==1520.;
    // The high teal vault and the desk pendant previously each threw a shadow in
    // the same direction. Treat the upper sky patch as broad reflected light and
    // keep both the suspended desk reflector and the carved north window as keys.
    if(!Desk&&!TwinVault){
     auto* VaultPatch=Lamp(P+FVector(0.,0.,-17.),V[3]*Scale*.986,8.176,V[5]);
     VaultPatch->SetSourceRadius(107.f);VaultPatch->SetSpecularScale(.252f);
     Clerestory.Emplace(VaultPatch,V[3]*Scale*.986);
     auto* Caisson=Lamp(P+FVector(0.,0.,66.),V[3]*Scale*.457,4.12,V[5]);
     Caisson->SetSourceRadius(109.f);Caisson->SetSpecularScale(.09f);
     Clerestory.Emplace(Caisson,V[3]*Scale*.457);
     continue;
    }
    auto* Pool=NewObject<USpotLightComponent>(Campus);
    Pool->SetMobility(EComponentMobility::Movable);Pool->SetWorldLocation(P);
    Pool->SetWorldRotation((Met(24.,Desk?-7.72:-8.1,.40)-P).Rotation());
    Pool->SetUseTemperature(true);Pool->SetTemperature(V[5]);
    Pool->SetAttenuationRadius(V[4]*100.f);
    Pool->SetOuterConeAngle(Desk?81.f:74.f);Pool->SetInnerConeAngle(Desk?60.f:55.f);
    Pool->SetSourceRadius(32);Pool->SetVolumetricScatteringIntensity(.075f);Pool->SetCastShadows(true);
    Pool->SetIntensityUnits(ELightUnits::Candelas);Pool->SetIntensity(V[3]*Scale/(4.f*PI));
    Pool->RegisterComponent();Clerestory.Emplace(Pool,V[3]*Scale/(4.f*PI));
    auto* Bounce=Lamp(P+FVector(0.,0.,Desk?93.:66.),V[3]*Scale*.59,Desk?5.55:4.42,V[5]);
    Bounce->SetSourceRadius(95);Bounce->SetSpecularScale(.13f);
    Clerestory.Emplace(Bounce,V[3]*Scale*.59);
    continue;
   }
   // The rite is indoors above the main observatory. Altitude alone is not a daylight rule.
   // Keep the three pendants in their own room, and carry cool daylight from the leaded windows.
   const bool Rite=V[2]>39.92&&V[2]<46.&&FMath::Square(V[0]+104.)+FMath::Square(V[1]+44.)<24.;
   if(Rite){
    const bool UpperRing=V[3]==1572.;
    const bool SunGlass=V[5]>3600.;
    const float Power=V[3]*(UpperRing?.925f:SunGlass?1.19f:.697f);
    auto* High=Lamp(P,Power,UpperRing?8.54:V[4]+.48,SunGlass?4660:V[5]);
    High->SetSourceRadius(SunGlass?107.f:UpperRing?72.f:25.f);
    High->SetSpecularScale(SunGlass?.11f:.325f);
    if(SunGlass)Clerestory.Emplace(High,Power);
    if(UpperRing)High->SetCastShadows(true);
    continue;
   }
   // Keep hot glass from bleaching the nearest sandstone and glazed loaves.
   const bool EntryLight=FMath::Abs(FMath::Abs(V[0])-2.98)<.09&&FMath::Abs(V[1]-6.93)<.09&&FMath::Abs(V[2]-3.27)<.12;
   const bool CandleShade=FMath::Abs(V[5]-2850.)<2.&&FMath::Abs(V[2]-2.51)<.11&&FMath::Abs(V[1])<2.13;
   const bool BreadOven=V[0]< -53.71&&V[0]> -54.&&FMath::Abs(V[1]+11.25)<.24&&V[2]<2.&&V[5]<2400.;
   if(EntryLight)Scale*=.663f;
   if(CandleShade)Scale*=.517f;
   if(BreadOven)Scale*=.674f;
   auto* L=Lamp(P,V[3]*Scale,BridgePendants?5.94:V[4],V[5]);
   if(EntryLight||CandleShade||BreadOven){L->SetSourceRadius(21.f);L->SetSpecularScale(.28f);}
   if(BridgePendants){
    L->SetSourceRadius(21.f);
    L->SetSpecularScale(.34f);
    ExteriorLamps.Emplace(L,float(V[3]*Scale)/.35f);
    continue;
   }
   if(Below){
    L->SetSourceRadius(V[2]<-17.?92.f:26.f);L->SetSpecularScale(V[2]<-17.?.12f:.32f);
    if((V[3]==1211&&FMath::Abs(V[0]+7.7)<.1&&V[1]>-3.)||V[3]==7483.||V[3]==814.)L->SetCastShadows(true);
    continue;
   }
   if(Furnace||Bindery||Greenway||Music||LoftWell){
    L->SetSourceRadius(V[5]>4700?59.f:20.f);L->SetSpecularScale(V[5]>4700?.14f:.34f);
    if((Furnace&&V[3]==823.&&V[1]>-32.)||(Greenway&&V[3]>1300&&V[0]<124.)||(Music&&V[3]==1311.)||
       (Bindery&&V[3]==709.&&V[0]>114.5)||(LoftWell&&V[3]==581.&&V[0]<24.))L->SetCastShadows(true);
    if(Furnace||Bindery||Music||Greenway){
     if(V[5]>4520.)WindowLights.Emplace(L,V[3]*Scale);
     else if(V[5]>=3790.)Clerestory.Emplace(L,V[3]*Scale*.93f);
     continue;
    }
   }
   if((V[0]>76&&V[1]<-15)||(V[0]>100&&V[1]>62&&V[1]<96.4)){
    L->SetSourceRadius(26.f);L->SetSpecularScale(.37f);
   }
   if(V[1]>5.7&&V[2]>12.&&V[2]<20.&&FMath::Abs(V[0])<27.){
    L->SetSourceRadius(167.f);
    L->SetSpecularScale(.12f);
   }
   // Broad bounce from reading lamps, so the walnut and gear dial do not
   // mirror a tiny white point over the tracery in oblique views.
   if(Reading){
    L->SetSourceRadius(LiftReturn?47.f:20.f);
    L->SetSpecularScale(LiftReturn?.035f:.26f);
   }
   if(Infirmary&&V[5]>4900&&V[0]>57.9){L->SetCastShadows(true);L->SetSourceRadius(62.f);}
   const bool Upper=V[2]>20.3&&V[2]<35.29&&FMath::Abs(V[0])<19. && V[1]>-16.&&V[1]<6.1;
   const bool Dormitory=(V[0]>104.&&V[1]>62.&&V[1]<96.4)||(V[0]<-113.&&V[1]>78.&&V[1]<94.);
   if(Dormitory&&V[5]>=4700)WindowLights.Emplace(L,V[3]*Scale*.86f);
   else if(Dormitory)Clerestory.Emplace(L,V[3]*Scale*1.02f);
   else if(Upper&&V[5]>=4000)WindowLights.Emplace(L,V[3]*Scale*1.39f);
   else if(Upper&&V[5]<3600)ExteriorLamps.Emplace(L,V[3]*Scale*1.157f);
   else if((V[1]>5.7&&V[2]<10.9)||V[2]>35.)ExteriorLamps.Emplace(L,V[3]*Scale);
   else if(V[5]>4060)Clerestory.Emplace(L,V[3]*Scale);
   if(V[3]>1000&&V[2]>2.5&&V[2]<6.4&&V[1]< -4.0&&V[0]>15){
    L->SetCastShadows(true);L->SetSourceRadius(32.f);
   }
  }
 }
  // Spilled light under hovering housings, over doors, and against the cloister roof.
  // All fixtures remain on the remote side of the water and fade completely at dawn.
  auto Spill=[this](FVector Pos,float Power,float Range,float Kelvin,FLinearColor Tint){
   auto* S=Lamp(Pos,Power,Range,Kelvin);
   S->SetLightColor(Tint);S->SetSourceRadius(133.f);
   NightLamps.Emplace(S,Power);
  };
  const FLinearColor Ice(.54f,.735f,1.f),Torch(1.f,.68f,.42f),Moon(.867f,.67f,1.f);
  // Light catches a few open shutters and book spines after dark. These
  // positions are aligned with the three mantles in clerestory.bay_lights.
  auto WindowPool=[this](FVector Mantle,float Lumens,float Range){
   auto* S=Lamp(Mantle,Lumens,Range,2980.f);
   S->SetSourceRadius(49.f);S->SetSpecularScale(.11f);
   NightLamps.Emplace(S,Lumens);
  };
  // A weak return from the two pendants grazes the brass at night.
  WindowPool(Met(-2.71,4.36,5.54),49.f,2.66f);
  WindowPool(Met(2.71,4.36,5.54),46.f,2.66f);
  WindowPool(Met(-13.082,3.804,10.63),167.f,2.34f);
  WindowPool(Met(17.352,3.813,17.186),246.f,2.51f);
  WindowPool(Met(35.395,3.697,18.946),83.f,1.49f);
  Spill(Met(3.78,.66,38.27),62,4.35,3550,Torch);
  Spill(Met(5.32,-3.17,40.94),105,4.65,6480,Ice);
  Spill(Met(90.91,-32.57,13.9),27000,22,6710,Ice);
  Spill(Met(91.33,-31.18,35.68),20880,29,8200,Ice);
  Spill(Met(77.14,-47.4,35.12),20910,23,7460,Ice);
  Spill(Met(78.17,-46.63,12.31),18700,25,3490,Torch);
  Spill(Met(-82.67,78.12,27.35),17800,28,6230,Moon);
  if(FlowLegacy){
  Spill(Met(109.15,-22.42,24.83),25300,24,5210,Ice);
  Spill(Met(121.73,-17.7,12.71),21200,21,3760,Torch);
  }else{
   // Keep the tower rim cool. A short warm pool catches the outer
   // masonry without washing out the two inhabited floors behind it.
   Spill(Met(109.15,-22.42,24.83),9600,15.5f,5210,Ice);
   NightLamps.Last().Key->SetSpecularScale(.21f);
   Spill(Met(121.73,-17.7,12.71),330,8.8f,3760,Torch);
   NightLamps.Last().Key->SetSpecularScale(.14f);
   // Return from the fireclay arch. Soft, bounded and below the lintel.
   Spill(Met(-124.12,-24.25,6.22),211,4.6f,3340,FLinearColor(1.f,.85f,.68f));
   NightLamps.Last().Key->SetSpecularScale(.13f);
  }
  Spill(Met(79.13,-28.17,9.2),7110,13,3320,Torch);
  Spill(Met(-87.06,-33.93,18.17),17700,28,2900,Torch);
  Spill(Met(-72.85,-24.93,9.55),16050,19,3750,Torch);
  Spill(Met(-79.04,-48.15,17.6),21400,22,2710,Torch);
  Spill(Met(-90.18,-34.35,34.27),21560,26,3080,Torch);
  Spill(Met(-88.9,86.3,22.8),33900,25,5950,Moon);
  Spill(Met(-76.52,82.14,11.75),18200,19,3430,Torch);
  Spill(Met(-107.78,79.5,10.06),13500,18,6250,Moon);
  Spill(Met(-87.53,110.14,16.22),24000,24,5980,Moon);
 // The final finials project beyond the rectangular stair stringers.
 for(int S:{-1,1})AddBox(Met(-.84,2.47+S*1.433,36.677),Met(.31,.31,1.354));
 auto Portal=[&](double X,double Y,float Yaw,float W)
 {
  auto& D=Doors.AddDefaulted_GetRef();D.Center=Met(X,Y,0);D.Yaw=Yaw;D.Width=W;
  for(int j=0;j<2;++j){
   D.Panels[j]=AddMesh(DoorPanel,D.Center,true);
   D.Panels[j]->SetWorldScale3D(FVector(W/137,1,1));
   D.Leaves[j]=AddBox(D.Center,FVector(W,21,330),true);
  }
 };
 Portal(24,-3,0,137);Portal(30,-8,90,137);Portal(36,-3,0,137);Portal(0,6,0,200);Portal(18,-8,90,137);Portal(-6,-3.5,-90,137);
 UpdateDoors(0);
 for(auto P:{Met(22.5,-11,2.85),Met(24,-11,2.85),Met(25.5,-11,2.85),Met(29.52,-8,3.64),Met(36,-2.52,3.64),Met(25,-10.5,1.46)})
 {
  Beacons.Add(Lamp(P,0,2.45,2800));Crystals.Add(AddMesh(Orb,P,true));Crystals.Last()->SetCastShadow(false);
 }
 auto Atmosphere=NewObject<USkyAtmosphereComponent>(Campus);
 Atmosphere->RegisterComponent();
 Weather=NewObject<UVolumetricCloudComponent>(Campus);
 Weather->SetMobility(EComponentMobility::Movable);
 Weather->SetLayerBottomAltitude(2.9f);Weather->SetLayerHeight(6.4f);
 Weather->SetViewSampleCountScale(.74f);Weather->SetReflectionViewSampleCountScale(.33f);
 Weather->SetShadowViewSampleCountScale(.52f);Weather->SetShadowTracingDistance(9.f);
 auto* Vapor=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"));
 if(Vapor)Weather->SetMaterial(Vapor);
 Weather->RegisterComponent();
 Sun=NewObject<UDirectionalLightComponent>(Campus);
 Sun->SetMobility(EComponentMobility::Movable);
 Sun->SetAtmosphereSunLight(true);Sun->SetLightSourceAngle(1.15f);
 Sun->SetDynamicShadowDistanceMovableLight(22000);
 Sun->RegisterComponent();
 Sky=NewObject<USkyLightComponent>(Campus);
 Sky->SetMobility(EComponentMobility::Movable);
 Sky->SetRealTimeCapture(true);Sky->RegisterComponent();
 Fog=NewObject<UExponentialHeightFogComponent>(Campus);
 Fog->SetMobility(EComponentMobility::Movable);
 Fog->SetWorldLocation(Met(0,0,-6));Fog->SetStartDistance(850);
 Fog->SetVolumetricFog(true);Fog->SetVolumetricFogDistance(2890);
 Fog->SetVolumetricFogScatteringDistribution(.36f);Fog->SetVolumetricFogExtinctionScale(.67f);
 Fog->SetVolumetricFogStartDistance(46);Fog->SetVolumetricFogNearFadeInDistance(90);
 Fog->RegisterComponent();
 // Light from the east arcade, north light well and reading room reaches through
 // real window bars. These represent strong directional reflections from the pale
 // facing walls. The sun itself remains fixed in the southeast.
 auto SpillThrough=[this](FVector Where,FVector Target,float LuxAtOneMetre,float Outer,float Radius,float Kelvin,float FogStrength,float Specularity=.58f)
 {
  auto* C=NewObject<USpotLightComponent>(Campus);
  C->SetMobility(EComponentMobility::Movable);
  C->SetWorldLocation(Where);
  C->SetWorldRotation((Target-Where).Rotation());
  C->SetUseTemperature(true); C->SetTemperature(Kelvin);
  C->SetIntensityUnits(ELightUnits::Candelas);
  C->SetIntensity(LuxAtOneMetre);
  C->SetOuterConeAngle(Outer); C->SetInnerConeAngle(Outer*.54f);
  C->SetSourceRadius(14); C->SetAttenuationRadius(Radius*100);
  C->SetSpecularScale(Specularity); C->SetCastShadows(true);
  C->SetCastVolumetricShadow(true); C->SetVolumetricScatteringIntensity(FogStrength);
  C->RegisterComponent(); WindowLights.Emplace(C,LuxAtOneMetre);
 };
 SpillThrough(Met(47.8,-7.26,6.36),Met(36.37,-12.8,.63),1570,25,18,4750,5.2);
 if(TwinWindow){
  SpillThrough(Met(26.15,-26.63,8.5),Met(22.34,-7.8,.14),2370,17,26,6530,3.8);
  SpillThrough(Met(26.22,-17.17,6.6),Met(23.36,-7.34,.21),716,25,15.4,5050,4.5);
 }else{
  // A single virtual sky source projects through the same punched opening.
  // Place it between the two original axes. The photometric fit matches the
  // combined illumination at desk height with a broader penumbra at the jambs.
  SpillThrough(Met(26.05,-20.47,7.27),Met(22.929,-7.533,.182),1627,21.2f,19.91f,5830.f,4.07f);
 }
 SpillThrough(Met(-2.09,13.45,19.75),Met(1.78,-1.75,11.881),1580,11.92f,22.6f,5810,9.6f,.18f);
 SpillThrough(Met(64.86,.33,7.42),Met(52.741,-1.09,1.034),1520,21,19,5310,4.87f);
 SpillThrough(Met(11.12,-20.52,7.31),Met(14.66,-7.07,.36),1190,22,20,5200,3.7);
 for(double X:{-13.,13.})for(double Y:{30.,41.}){
  const double Side=X<0.?-1.:1.;
  auto Fence=AddBox(Met(X-Side*.17,Y,.07),FVector(213,417,260),true);
  Fence->SetCollisionEnabled(ECollisionEnabled::NoCollision);Stands.Add(Fence);
  Votives.Add(Lamp(Met(X-1.41*Side,Y,.75),0,5.12,3020));
  Votives.Add(Lamp(Met(X-.78*Side,Y,1.03),0,2.63,4220));
 }
 for(auto& Item:Lines(TEXT("mechanism"))){
  if(Item.IsEmpty())continue;
  auto* Shape=AddMesh(ReadMesh(Item),FVector::ZeroVector,true);
  if(Item.Contains(TEXT("Cabin"))){
   ArchiveCar.Add(Shape);
   // The geometry is in the lift's local space. The shaft already has collision at the upper stop.
   Shape->SetWorldLocation(Met(-7.7,5.5,23.43));
  }
  else if(Item.Contains(TEXT("Approval"))){PawCards.Add(Shape);Shape->SetVisibility(false);}
  else StoneDoors.Add(Shape);
 }
 PawBarrier=AddBox(Met(0,4.49,24.81),Met(3.48,.66,2.76),true);
 BrassFloor=AddBox(Met(-7.7,5.5,23.31),Met(2.54,2.52,.24),true);
 UnderLight=Lamp(Met(-7.7,5.5,25.53),267,3.67f,3350);
 PawSign=Lamp(Met(12.15,-7.97,1.49),0,.89f,3950);
 for(auto& Item:Lines(TEXT("lodges"))){
  TArray<FString> Col;Item.ParseIntoArray(Col,TEXT("|"),false);
  if(Col.Num()!=7)continue;
  int Id=FCString::Atoi(*Col[0]);
  Workpoints.Add(Id,FVector(FCString::Atod(*Col[1]),FCString::Atod(*Col[2]),FCString::Atod(*Col[3])));
  ShelfPrompts.Add(Id,Col[4]);ShelfTexts.Add(Id,Col[5]);ShelfNames.Add(Id,Col[6]);
 }
 UE_LOG(LogTemp,Display,TEXT("ASTER mechanisms gate=%d car=%d seal=%d work=%d"),StoneDoors.Num(),ArchiveCar.Num(),PawCards.Num(),Workpoints.Num());
 ReadingTrays.SetNumZeroed(6);
 for(const auto& Item:Lines(TEXT("arcprops"))){
  if(Item.IsEmpty())continue;
  UStaticMesh* Object=ReadMesh(Item);
  if(!Object)continue;
  auto* Part=AddMesh(Object,FVector::ZeroVector,true);
  if(Item.StartsWith(TEXT("UnderMotionWheel")))ReadingWheel=Part;
  if(Item.StartsWith(TEXT("UnderMotionShelf"))){int32 Index=FCString::Atoi(*Item.RightChop(16));if(ReadingTrays.IsValidIndex(Index))ReadingTrays[Index]=Part;}
  if(Item.StartsWith(TEXT("UnderMotionQuill"))){Trainer=Part;Trainer->SetWorldLocation(Met(112.67,-72.42,27.37));}
  if(Item.StartsWith(TEXT("UnderMotionShade")))SafetyLight=Part;
  if(Item.StartsWith(TEXT("UnderMotionWard")))Shutter=Part;
  if(Item.StartsWith(TEXT("UnderMotionConcord")))Concord=Part;
  if(Item.StartsWith(TEXT("UnderMotionSapling")))Sapling=Part;
  if(Item.StartsWith(TEXT("UnderMotionEmber")))DieHead=Part;
 }
 if(SafetyLight)LampTrail=Lamp(Met(-117.94808,110.46937,4.47),224,4.4,4740);
 ConcordStop=AddBox(Met(1.82,-8.98,1.217),Met(2.39,.292,2.456),true);
 const FLinearColor Tints[]={FLinearColor(1,.177f,.052f),FLinearColor(.69f,.49f,1.f),FLinearColor(.14f,.58f,1.f),FLinearColor(.213f,1.f,.593f)};
 for(int j=0;j<4;j++){
  auto* L=Lamp(Met(1.82+(j-1.5)*.489,-8.36,2.604),0,.448,5100);
  L->SetLightColor(Tints[j]);ConcordGems.Add(L);
 }
 for(auto Loc:{Met(119.772,109.802,1.78),Met(126.83,110.044,1.52),Met(131.491,103.717,1.5),Met(135.297,105.442,1.61),Met(-75.982,-48.76,7.694),Met(-66.843,-52.104,7.8),Met(-65.40,-38.44,7.4),Met(-74.96704,-42.40174,11.303)}){
  const int32 Slot=ClassLights.Num();
  auto* C=Lamp(Loc,0,Slot==7?3.24:1.13,Slot>=4?3180:4970);
  C->SetLightColor(Tints[Slot<4?3:0]);ClassLights.Add(C);
 }
 UE_LOG(LogTemp,Display,TEXT("CONCORD rig=%d garden=%d forge=%d originalLight=%d"),int(Concord!=nullptr),int(Sapling!=nullptr),int(DieHead!=nullptr),int(ArcOriginalLight));
 TennisBall=AddMesh(ReadMesh(TEXT("PracticeFlight_0")),Met(-95.,45.3,2.35),true);
 if(TennisBall)TennisBall->SetVisibility(false);
 InstallGates(ReadMesh(TEXT("Portcullis_0")),ReadMesh(TEXT("PortSeal_0")));
 FlowLightTrace=FParse::Param(FCommandLine::Get(),TEXT("FlowLightTrace"));
 if(!FlowLegacy)PlanFlowLights();
 SetNight(false);
}
void AAstralWalker::RingBells()
{
 if(NextPeal<=0||Elapsed>NextPeal+1.f)return;
 constexpr double Delays[]={0.,.812,1.61};
 for(int i=0;i<Chimes.Num();++i){
  if(!Chimes[i])continue;
  const double T=Elapsed-NextPeal+7.9-Delays[i];
  if(T<0)continue;
  const double Az=i*UE_DOUBLE_PI*.25;
  const FVector Normal(FMath::Cos(Az),FMath::Sin(Az),0.);
  const FVector Hinge=FVector(-1360.,-1460.,3924.)+429.6*Normal;
  // The casting's section is in global metres. Rotate around the timber axle.
  const double Angle=.285*FMath::Sin(T*(3.49-.216*i))*FMath::Exp(-.56*T)*FMath::Clamp((6.-T)*1.5,0.,1.);
  const FQuat Swing(FVector(-Normal.Y,Normal.X,0.),Angle);
  Chimes[i]->SetWorldLocationAndRotation(Hinge-Swing.RotateVector(Hinge),Swing);
 }
}
// Cache both end states at load, once the static luminaires have been
// placed. Every lamp capable of lighting a surface within 8.5 m of the
// player's eyes is updated on the switch frame. Retain all remote lights.
void AAstralWalker::PlanFlowLights()
{
 const int32 ColourCount=ExteriorLamps.Num()+Clerestory.Num()+WindowLights.Num();
 FlowLamps.Reserve(ColourCount+NightLamps.Num());
 FlowRebuildQueue.Reserve(NightLamps.Num());
 FlowColourQueue.Reserve(ColourCount);
 auto AddGroup=[this](const TArray<TPair<UPointLightComponent*,float>>& FixturesToAdd,float ByDay,float AtDusk){
  for(const auto& Pair:FixturesToAdd){
   const double Range=double(Pair.Key->AttenuationRadius)+850.;
   FlowLamps.Add(FFlowLampSlot{Pair.Key,Pair.Key->GetComponentLocation(),Range*Range,
                                Pair.Value*ByDay,Pair.Value*AtDusk});
  }
 };
 // Queues drain from the back. Visible exterior lanterns get the first batch.
 AddGroup(NightLamps,0.f,1.f);
 AddGroup(Clerestory,1.f,.56f);
 AddGroup(WindowLights,1.f,.056f);
 AddGroup(ExteriorLamps,.35f,1.09f);
}
void AAstralWalker::StepFlowLights()
{
 const double StartedAt=FlowLightTrace?FPlatformTime::Seconds():0.;
 FlowLightFrame=GFrameCounter;
 auto Drain=[this](TArray<int32>& Pending,int32 Limit){
  const int32 Count=FMath::Min(Pending.Num(),Limit);
  for(int32 J=0;J<Count;++J){
   const FFlowLampSlot& Slot=FlowLamps[Pending.Pop(EAllowShrinking::No)];
   Slot.Source->SetIntensity(Night?Slot.DuskPower:Slot.DayPower);
  }
  return Count;
 };
 // Crossing zero can dirty the render state. Give these updates a
 // separate budget from ordinary nonzero colour/brightness commands.
 const int32 Switched=Drain(FlowRebuildQueue,4);
 const int32 Changed=Drain(FlowColourQueue,80);
 if(FlowLightTrace){
  const double Cost=(FPlatformTime::Seconds()-StartedAt)*1.e6;
  UE_LOG(LogTemp,Display,TEXT("FLOW LIGHT slice frame=%llu night=%d zero_cross=%d gain=%d pending=%d cpu_us=%.1f"),
    (unsigned long long)GFrameCounter,int(Night),Switched,Changed,FlowRebuildQueue.Num()+FlowColourQueue.Num(),Cost);
 }
}
void AAstralWalker::SetNight(bool Value)
{
 if(!FlowLegacy && FlowLightReady && Night==Value)return;
 const double SwitchStartedAt=FlowLightTrace?FPlatformTime::Seconds():0.;
 // The carillon marks dusk from the northwest upper arcade. Other bells
 // (e.g. reception) keep their close range and their own acoustic space.
 if(Value&&!Night&&Elapsed>.25f&&GetActorLocation().Z>3440.f&&Elapsed>NextPeal){
  Sfx(TEXT("carillon"),Met(-13.6,-14.6,38.45),.638f);
  NextPeal=Elapsed+7.9f;
 }
 const double RigStartedAt=FlowLightTrace?FPlatformTime::Seconds():0.;
 Night=Value;
 Sun->SetWorldRotation(Night?FRotator(-27,-128,0):FRotator(-29,-124,0));
 Sun->SetLightColor(Night?FLinearColor(.34f,.54f,1):FLinearColor(1,.897f,.777f));
 Sun->SetIntensity(Night?2.93f:8.65f);
 Sky->SetIntensity(Night?2.16f:1.62f);
 Fog->SetFogDensity(Night?.042f:.052f);
 Fog->SetFogInscatteringColor(Night?FLinearColor(.051f,.093f,.223f):FLinearColor(.49f,.622f,.817f));
 if(Weather)Weather->SetVisibility(!Night);
 if(Firmament)Firmament->SetVisibility(Night);
 const double LampsStartedAt=FlowLightTrace?FPlatformTime::Seconds():0.;
 if(FlowLegacy){
 for(auto& Pair:NightLamps)Pair.Key->SetIntensity(Night?Pair.Value:0.f);
 for(auto& Pair:ExteriorLamps)Pair.Key->SetIntensity(Pair.Value*(Night?1.09f:.35f));
 for(auto& Pair:Clerestory)Pair.Key->SetIntensity(Pair.Value*(Night?.56f:1.f));
 for(auto& Pair:WindowLights)Pair.Key->SetIntensity(Pair.Value*(Night?.056f:1.f));
 }else{
  // Reverse mid-change by discarding both queues, never stale callbacks.
  // Initial daylight and -AtNight are applied in full before play.
  const bool AllNow=!FlowLightReady || Elapsed<=.25f;
  const FVector Eye=GetActorLocation()+FVector(0.,0.,75.);
  FlowLightReady=true;
  FlowLightFrame=GFrameCounter;
  FlowRebuildQueue.Reset();
  FlowColourQueue.Reset();
  for(int32 J=0;J<FlowLamps.Num();++J){
   const FFlowLampSlot& Slot=FlowLamps[J];
   if(AllNow || FVector::DistSquared(Slot.Centre,Eye)<=Slot.NearSquared)
    Slot.Source->SetIntensity(Night?Slot.DuskPower:Slot.DayPower);
   else if(Slot.DayPower==0.f)FlowRebuildQueue.Add(J);
   else FlowColourQueue.Add(J);
  }
 }
 const double LampsFinishedAt=FlowLightTrace?FPlatformTime::Seconds():0.;
 if(FieldStars)FieldStars->SetVisibility(Night);
 if(Stars)Stars->SetVisibility(Night);
 for(auto& C:Glints)C->SetVisibility(!Night);
 if(FlowLightTrace){
  const double FinishedAt=FPlatformTime::Seconds();
  const int32 PendingCount=FlowRebuildQueue.Num()+FlowColourQueue.Num();
  const int32 TotalCount=NightLamps.Num()+ExteriorLamps.Num()+Clerestory.Num()+WindowLights.Num();
  UE_LOG(LogTemp,Display,TEXT("FLOW LIGHT switch frame=%llu legacy=%d night=%d calls=%d pending=%d prior_us=%.1f lamps_us=%.1f rig_us=%.1f"),
   (unsigned long long)GFrameCounter,int(FlowLegacy),int(Night),TotalCount-PendingCount,PendingCount,
   (RigStartedAt-SwitchStartedAt)*1.e6,(LampsFinishedAt-LampsStartedAt)*1.e6,(FinishedAt-RigStartedAt)*1.e6);
 }
}
void AAstralWalker::UpdateDoors(float D)
{
 for(auto& Door:Doors)
 {
  // FLOW_STEP_VIEW_V1. D=0 is also the initial hinge placement.
  if(!FlowLegacy&&D>0.f&&Door.Alpha==(Door.Open?1.f:0.f))continue;
  Door.Alpha=FMath::FInterpConstantTo(Door.Alpha,Door.Open?1.f:0.f,D,1.55f);
  float T=Door.Alpha*Door.Alpha*(3-2*Door.Alpha);
  for(int j=0;j<2;j++)
  {
   FVector Hinge=Door.Center+FRotator(0,Door.Yaw,0).Vector()*Door.Width*(j?1:-1);
   FRotator R(0,Door.Yaw+(j?180:0)+T*(j?93:-93),0);
   Door.Panels[j]->SetWorldLocationAndRotation(Hinge,R);
   Door.Leaves[j]->SetWorldLocationAndRotation(Hinge+R.Vector()*Door.Width*.5+FVector(0,0,165),R);
  }
 }
}
void AAstralWalker::BeginPlay()
{
 Super::BeginPlay();
 bFlowStepStats=FParse::Param(FCommandLine::Get(),TEXT("FlowStepStats"));
 FlowLegacy=FParse::Param(FCommandLine::Get(),TEXT("FlowLegacy"));
 FlowAudioTrace=FParse::Param(FCommandLine::Get(),TEXT("FlowAudioTrace"));
 UE_LOG(LogTemp,Display,TEXT("FLOW 0.14.2 legacy=%d"),int(FlowLegacy));
 Shots=FParse::Param(FCommandLine::Get(),TEXT("Survey"));
 RegistryVisit=FParse::Param(FCommandLine::Get(),TEXT("Visit"));
 GardenTest=FParse::Param(FCommandLine::Get(),TEXT("GardenTest"));
 GardenFilm=FParse::Param(FCommandLine::Get(),TEXT("GardenFilm"));
 Audit=RegistryVisit||FParse::Param(FCommandLine::Get(),TEXT("WalkTest"));
 AscentFilm=FParse::Param(FCommandLine::Get(),TEXT("AscentFilm"));
 ClerkFilm=FParse::Param(FCommandLine::Get(),TEXT("OfficeFilm"));
 WestTest=FParse::Param(FCommandLine::Get(),TEXT("WestTest"));
 WestFilm=FParse::Param(FCommandLine::Get(),TEXT("WestFilm"));
 PawProof=FParse::Param(FCommandLine::Get(),TEXT("PawProof"));
 PawFilm=PawProof||FParse::Param(FCommandLine::Get(),TEXT("PawFilm"));
 Tour=WestFilm||GardenFilm||AscentFilm||ClerkFilm||PawFilm||FParse::Param(FCommandLine::Get(),TEXT("Tour"));
 Checks=FParse::Param(FCommandLine::Get(),TEXT("CheckCampus"));
 TestKeys=FParse::Param(FCommandLine::Get(),TEXT("TestKeys"));
 FieldWalk=FParse::Value(FCommandLine::Get(),TEXT("FieldRoute="),FieldRoute);
 FieldReel=FieldWalk&&FParse::Param(FCommandLine::Get(),TEXT("FieldReel"));
 FieldViews=FParse::Param(FCommandLine::Get(),TEXT("FieldViews"));
 UpperTest=FParse::Param(FCommandLine::Get(),TEXT("Climb"));
 ShotFolder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(ClerkFilm?TEXT("Office"):AscentFilm?TEXT("Ascent"):TEXT("Survey")));
 if(PawFilm)ShotFolder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Paw"));
 if(WestFilm)ShotFolder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("West"));
 if(GardenFilm)ShotFolder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Garden"));
#if WITH_EDITOR
 if(Shots)ShotFolder=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Survey_%d"),FPlatformProcess::GetCurrentProcessId()));
#endif
 IFileManager::Get().MakeDirectory(*ShotFolder,true);
 StartFlowProbe();
 if(!FlowLegacy)WarmRoomEffects();
 if (FlowProbe) WarmFlowProbe(-2);
 ArcOriginalLight=FParse::Param(FCommandLine::Get(),TEXT("ArcOriginalLight"));
 TwinWindow=FParse::Param(FCommandLine::Get(),TEXT("TwinWindow"))||ArcOriginalLight;
 TwinVault=FParse::Param(FCommandLine::Get(),TEXT("TwinVault"))||ArcOriginalLight;
 UE_LOG(LogTemp,Display,TEXT("SPIRE glazing paired=%d reflectors paired=%d"),int(TwinWindow),int(TwinVault));
 CreateCampus();
 if (FlowProbe) WarmFlowProbe(-3);
 if(RegistryVisit||FParse::Param(FCommandLine::Get(),TEXT("AtNight")))SetNight(true);
 if(FieldViews){ShotClock=2.5f;HiddenUI=true;}
 if(FieldReel&&FieldRoute!=56)HiddenUI=true;
 Sfx(TEXT("hearth"),Met(-31.5,-20.15,.89),.001f,true);
 Sfx(TEXT("draft"),Met(-10.6,.61,12.44),.001f,true);
 Sfx(TEXT("waterfall"),Met(92,96,1.47),.001f,true);
 for(auto Id:{TEXT("wind"),TEXT("night"),TEXT("hall")})Sfx(Id,FVector::ZeroVector,0.02f,true);
 if(auto PC=Cast<APlayerController>(Controller)){if(PC->PlayerInput)PC->SetInputMode(FInputModeGameOnly());PC->bShowMouseCursor=false;}
 if(Shots){for(int i=0;i<4;i++)Doors[i].Open=true;HiddenUI=true;ShotClock=3;}
 if(Tour)HiddenUI=true;
 if(!Tour&&GEngine){
  GEngine->SetMaxFPS(FParse::Param(FCommandLine::Get(),TEXT("Uncapped"))?0.f:90.f);
  UE_LOG(LogTemp,Display,TEXT("PLAYER cap=%.1f"),GEngine->GetMaxFPS());
 }
 CreateFaculty();
 OpenVisitBook();
 UE_LOG(LogTemp,Display,TEXT("Starlight | Ready. Assets %d, roof %d, inputs %d"),Lines(TEXT("parts")).Num(),int(Roof),Controller!=nullptr);
}
// Cache native-rate mono clips so a Windows endpoint switch does not have
// to preserve an active fractional-rate converter for every footstep.
static bool LoadMixClip(const FString& Path,TArray<uint8>& Out)
{
 TArray<uint8> Src;
 if(!FFileHelper::LoadFileToArray(Src,*Path)||Src.Num()<48)return false;
 uint32 Hz=0;
 FMemory::Memcpy(&Hz,Src.GetData()+24,4);
 if((Src.Num()%2)!=0||Src[20]!=1||Src[21]||Src[22]!=1||Src[23]||Src[34]!=16||Src[35]||FMemory::Memcmp(Src.GetData()+36,"data",4))return false;
 if(Hz==48000){Out=MoveTemp(Src);return true;}
 if(Hz!=44100)return false;
 const int32 N=(Src.Num()-44)/2;
 const int32 M=(int32)((int64(N)*160+73)/147);
 const int16* Input=reinterpret_cast<const int16*>(Src.GetData()+44);
 Out.SetNumUninitialized(44+M*2);
 FMemory::Memcpy(Out.GetData(),Src.GetData(),44);
 uint32 Rate=48000,ByteRate=96000,Payload=M*2,Chunk=Payload+36;
 FMemory::Memcpy(Out.GetData()+4,&Chunk,4);
 FMemory::Memcpy(Out.GetData()+24,&Rate,4);
 FMemory::Memcpy(Out.GetData()+28,&ByteRate,4);
 FMemory::Memcpy(Out.GetData()+40,&Payload,4);
 int16* Dest=reinterpret_cast<int16*>(Out.GetData()+44);
 for(int32 i=0;i<M;i++)
 {
  const int64 Phase=int64(i)*147;
  const int32 K=int32(Phase/160);
  const float Mix=float(Phase%160)/160.f;
  const float A=Input[FMath::Max(K-1,0)],B=Input[K],C=Input[FMath::Min(K+1,N-1)],D=Input[FMath::Min(K+2,N-1)];
  const float Value=B+.5f*Mix*((C-A)+Mix*((2*A-5*B+4*C-D)+Mix*(3*(B-C)+D-A)));
  Dest[i]=int16(FMath::Clamp(FMath::RoundToInt(Value),-32767,32767));
 }
 return true;
}
// Warm the same room response used by 0.12.0. Only plain PCM memory lives on workers.
// Sound components are always spawned, owned and retired on the game thread.
namespace QuietRoom {
struct FVariant {
 TArray<uint8> Raw;
 TArray<int16> Render[3];
 TAtomic<bool> Published{false};
};
using FClip=TSharedPtr<FVariant,ESPMode::ThreadSafe>;
static constexpr float Zones[]={.09f,.44f,.94f};
static void Render(const FString& Id,const TArray<uint8>& Bytes,float Reverb,bool Loop,TArray<int16>& Sound)
{
 int32 N=(Bytes.Num()-44)/2;
 int32 M=Loop?N:N+34000;

 Sound.Reset();Sound.SetNumZeroed(M);
 FMemory::Memcpy(Sound.GetData(),Bytes.GetData()+44,N*2);
 if(!Loop)
 {
  // Room impulse response with early wall reflections and a diffuse, decaying tail.
  FRandomStream R(830);
  for(int Tap=0;Tap<(Id==TEXT("hoist")?6:43);Tap++)
  {
   int32 Offset=FMath::RoundToInt((Tap*647+R.RandRange(618,1078))*(160.f/147.f));
   float Gain=(Tap%2?1:-1)*Reverb*(Tap<4?.146f:.067f)*FMath::Exp(-Offset/11972.79f);
   for(int i=0;i<N;i++)Sound[i+Offset]=FMath::Clamp<int32>(Sound[i+Offset]+Gain*reinterpret_cast<const int16*>(Bytes.GetData()+44)[i],-32767,32767);
  }
 }
}
}
struct FQuietBank {
 TMap<FString,QuietRoom::FClip> Clips;
 TAtomic<bool> Cancelled{false};
};
void AAstralWalker::WarmRoomEffects()
{
 QuietBank=MakeShared<FQuietBank,ESPMode::ThreadSafe>();
 static const TCHAR* Names[]={TEXT("bell"),TEXT("bronzechain"),TEXT("carillon"),TEXT("clink"),TEXT("coalnotes"),TEXT("coin"),TEXT("door"),TEXT("espresso"),TEXT("hoist"),TEXT("kindle"),TEXT("mail"),TEXT("orbit"),TEXT("pages"),TEXT("purr"),TEXT("quillnotes"),TEXT("rainnotes"),TEXT("rose"),TEXT("ruffle"),TEXT("rug1"),TEXT("rug2"),TEXT("rug3"),TEXT("snuff"),TEXT("splash"),TEXT("star"),TEXT("stone1"),TEXT("stone2"),TEXT("stone3"),TEXT("stringnotes"),TEXT("wood1"),TEXT("wood2"),TEXT("wood3")};
 using FJob=TPair<FString,QuietRoom::FClip>;
 TArray<FJob> Groups[2];int32 Index=0;
 for(const TCHAR* Label:Names){
  auto Clip=MakeShared<QuietRoom::FVariant,ESPMode::ThreadSafe>();
  QuietBank->Clips.Add(Label,Clip);
  Groups[Index++%2].Emplace(FString(Label),Clip);
 }
 const FString Folder=DataPath(TEXT("Audio"));
 for(auto& Group:Groups){
  (void)Async(EAsyncExecution::ThreadPool,[Jobs=MoveTemp(Group),Bank=QuietBank,Folder,Trace=FlowAudioTrace](){
   const double Start=FPlatformTime::Seconds();
   int32 Count=0;int64 Total=0;
   for(const FJob& Job:Jobs){
    if(Bank->Cancelled.Load())break;
    auto& C=*Job.Value;
    if(!LoadMixClip(Folder/(Job.Key+TEXT(".wav")),C.Raw)){
     UE_LOG(LogTemp,Warning,TEXT("FLOW room warmup missing %s"),*Job.Key);
     continue;
    }
    Total+=C.Raw.Num();
    for(int32 k=0;k<3;k++){
     QuietRoom::Render(Job.Key,C.Raw,QuietRoom::Zones[k],false,C.Render[k]);
     Total+=C.Render[k].Num()*2;
    }
    C.Published.Store(true);Count++;
   }
   if(Trace)UE_LOG(LogTemp,Display,TEXT("FLOW bank warm=%d bytes=%lld wallms=%.3f"),Count,(long long)Total,(FPlatformTime::Seconds()-Start)*1.e3);
  });
 }
}
void AAstralWalker::StartQueuedVoice(const FString& Id,FVector Source,float Volume,bool Loop,const uint8* Data,int32 NumBytes)
{
 if(NumBytes<=0||!FlowAudioAlive||!IsValid(Campus))return;
 const int32 M=NumBytes/2;
 auto Wave=NewObject<USoundWaveProcedural>(this);
 Wave->SetSampleRate(48000);Wave->NumChannels=1;
 Wave->Duration=INDEFINITELY_LOOPING_DURATION;
 const int32 Prime=Loop&&!FlowLegacy?FMath::Min(NumBytes,192000):NumBytes;
 Wave->QueueAudio(Data,Prime);
 auto AC=NewObject<UAudioComponent>(Campus);
 AC->SetWorldLocation(Source);AC->SetSound(Wave);AC->SetVolumeMultiplier(Volume);
 if(!Loop||Id==TEXT("draft")||Id==TEXT("waterfall")||Id==TEXT("hearth"))
 {
  AC->bOverrideAttenuation=true;
  AC->AttenuationOverrides.bSpatialize=true;
  AC->AttenuationOverrides.AttenuationShapeExtents.X=Loop?540:150;
  AC->AttenuationOverrides.FalloffDistance=Id==TEXT("carillon")?6600:(Loop?2500:1500);
 }
 // With auto-activation the registration itself would also start a procedural clip.
 if(!FlowLegacy)AC->SetAutoActivate(false);
 AC->RegisterComponent();AC->Play();
 if(FlowAudioTrace)++EmittedVoices;
 Voices.Add({Wave,AC,Id,Loop?-1.f:Elapsed+M/48000.f+.1f});
 if(Loop)Voices.Last().Cursor=Prime%NumBytes;
}

void AAstralWalker::DispatchRoomEffect(const FString& Id,FVector Source,float Volume)
{
 const auto Clip=QuietBank->Clips.FindRef(Id);
 const bool Loaded=Clip.IsValid()&&Clip->Published.Load();
 // Ignore only the residual of FInterpTo at rest (less than one PCM unit per tap).
 if(Loaded)for(int32 k=0;k<3;k++){
  if(FMath::Abs(QuietRoom::Zones[k]-Reverb)>.00001f)continue;
  auto& Samples16=Clip->Render[k];
  StartQueuedVoice(Id,Source,Volume,false,reinterpret_cast<const uint8*>(Samples16.GetData()),Samples16.Num()*2);
  return;
 }
 // Transitions use the unquantized response. Never wait for the worker.
 const auto RequestTime=FPlatformTime::Seconds();
 const auto Weak=TWeakObjectPtr<AAstralWalker>(this);
 const FString Path=Loaded?FString():DataPath(TEXT("Audio")/(Id+TEXT(".wav")));
 (void)Async(EAsyncExecution::ThreadPool,[Weak,Clip,Id,Path,Loaded,Source,Volume,Gain=Reverb,RequestTime,Bank=QuietBank](){
  if(Bank->Cancelled.Load())return;
  TArray<uint8> Boot;
  if(!Loaded&&!LoadMixClip(Path,Boot))return;
  TArray<int16> Mixed;
  QuietRoom::Render(Id,Loaded?Clip->Raw:Boot,Gain,false,Mixed);
  if(Bank->Cancelled.Load())return;
  AsyncTask(ENamedThreads::GameThread,[Weak,Id,Source,Volume,Mixed=MoveTemp(Mixed),RequestTime](){
   auto* W=Weak.Get();if(!W||!W->FlowAudioAlive)return;
   W->StartQueuedVoice(Id,Source,Volume,false,reinterpret_cast<const uint8*>(Mixed.GetData()),Mixed.Num()*2);
   if(W->FlowAudioTrace)UE_LOG(LogTemp,Display,TEXT("FLOW effect deferred=%s readyms=%.4f frame=%llu"),*Id,(FPlatformTime::Seconds()-RequestTime)*1000.,(unsigned long long)GFrameCounter);
  });
 });
}
void AAstralWalker::Sfx(const FString& Id,FVector Source,float Volume,bool Loop)
{
 const double Request=FlowAudioTrace?FPlatformTime::Seconds():0.;
 bool RequiredIO=false;
 ON_SCOPE_EXIT {
  if(FlowAudioTrace)UE_LOG(LogTemp,Display,TEXT("FLOW effect id=%s ms=%.5f io=%d frame=%llu leg=%d loop=%d"),*Id,(FPlatformTime::Seconds()-Request)*1.e3,int(RequiredIO),(unsigned long long)GFrameCounter,Point,int(Loop));
 };
 if(!Loop&&!FlowLegacy&&QuietBank){DispatchRoomEffect(Id,Source,Volume);return;}
 TArray<uint8>& Bytes=Samples.FindOrAdd(Id);
 RequiredIO=Bytes.IsEmpty();
 if(RequiredIO&&!LoadMixClip(DataPath(TEXT("Audio")/(Id+TEXT(".wav"))),Bytes))return;
 if(Bytes.Num()<46)return;
 if(Loop&&!FlowLegacy){
  StartQueuedVoice(Id,Source,Volume,true,Bytes.GetData()+44,Bytes.Num()-44);return;
 }
 TArray<int16> Sound;
 QuietRoom::Render(Id,Bytes,Reverb,Loop,Sound);
 StartQueuedVoice(Id,Source,Volume,Loop,reinterpret_cast<const uint8*>(Sound.GetData()),Sound.Num()*2);
}
void AAstralWalker::EndPlay(const EEndPlayReason::Type Reason)
{
 if(bFlowStepStats){
  UE_LOG(LogTemp,Display,TEXT("FLOW STEP legacy=%d samples=%d risers=%d rawMaxCm=%.4f viewMaxCm=%.4f rawSqCm=%.4f viewSqCm=%.4f offsetMaxCm=%.4f sweeps=%d clipped=%d"),
   int(FlowLegacy),FlowSamples,FlowStepChanges,FlowRawPeak,FlowViewPeak,FlowRawPower,
   FlowViewPower,FlowOffsetPeak,FlowCeilingQueries,FlowCeilingStops);
 }
 if(FlowAudioTrace){
  UE_LOG(LogTemp,Display,TEXT("FLOW MIX legacy=%d voices=%d volume_sent=%d volume_unchanged_skipped=%d"),
      int(FlowLegacy),EmittedVoices,GainSent,GainIgnored);
 }
 WriteVisitBook(true);
 FlowAudioAlive=false;
 if(QuietBank)QuietBank->Cancelled.Store(true);
 EndFlowProbe(false);
 Super::EndPlay(Reason);
}
void AAstralWalker::SoundTick(float D)
{
 auto P=GetActorLocation()*.01;
 bool Office=P.Z<9.&&P.Y< -3.&&P.X>6.&&P.X<18.;
 bool Outside=P.Y>6||P.Z>36,Room=P.X>45.9||(P.Y< -3&&(P.X>18||Office));
 if(Region()>=0){
  bool Inner=FVector::Dist2D(P,FVector(-86,-31,4))<12.5||FVector::Dist2D(P,FVector(-99,96,2.))<16.||FVector::Dist2D(P,FVector(110,122,2))<11.6;
  if(Region()==1)Inner=(P.X>76.&&P.X<117.)||P.X>128.;
  Outside=!Inner;Room=Inner&&Region()!=2;
 }else if(Deck()>0&&Deck()<6)Room=P.Y>-6.;
 const int Interior=HouseInterior();
 if(Interior>=0){Room=true;Outside=false;}
 if(P.Z< -3.||UnderTravel){Outside=false;Room=false;}
 Reverb=FMath::FInterpTo(Reverb,Outside?.09f:(Room?.44f:.94f),D,3.4f);
 for(int i=Voices.Num()-1;i>=0;i--)
 {
  auto& V=Voices[i];
   if(V.Id==TEXT("hoist"))V.Audio->SetWorldLocation(GetActorLocation()-FVector(0,0,80));
   if(V.Until<0)
  {
    if(V.Wave->GetAvailableAudioByteCount()<96000){
    auto& Bytes=Samples[V.Id];
    const int32 Length=Bytes.Num()-44;
    const int32 Chunk=FlowLegacy?Length:FMath::Min(Length-V.Cursor,96000);
    V.Wave->QueueAudio(Bytes.GetData()+44+V.Cursor,Chunk);
    V.Cursor=(V.Cursor+Chunk)%Length;
   }
   bool Hall=V.Id==TEXT("hall");
   float Target=Hall?(Outside?.06:.8):((V.Id==TEXT("night"))==Night?(Outside?.68:(Doors[3].Open?.23:.115)):.001);
   if(V.Id==TEXT("draft"))Target=InLesson?.29f+.365f*Air:0.f;
   if(V.Id==TEXT("hearth")){
    const double R=FVector::Distance(P,FVector(-31.5,-20.15,.89));
    Target=.001f+.739f*(1.-FMath::SmoothStep(2.3,21.5,R));
   }
   if(V.Id==TEXT("waterfall")){
    const float R=float(FVector2D::Distance(FVector2D(P.X,P.Y),FVector2D(92,96)));
    Target=.001f+.69f*(1.f-FMath::SmoothStep(3.f,24.6f,R));
    if(FlowLegacy)V.Audio->SetWorldLocation(Met(92,96,1.47));
   }
   const float NextGain=FMath::FInterpTo(V.Audio->VolumeMultiplier,Target,D,2);
   if(FlowLegacy||V.Audio->VolumeMultiplier!=NextGain){
    V.Audio->SetVolumeMultiplier(NextGain);
    if(FlowAudioTrace)++GainSent;
   }else if(FlowAudioTrace)++GainIgnored;
  }
  else if(V.Until<Elapsed){V.Audio->Stop();V.Audio->DestroyComponent();Voices.RemoveAtSwap(i);}
 }
 if(GetCharacterMovement()->IsMovingOnGround())
 {
  Step+=GetVelocity().Size2D()*D;
  if(Step> (GetVelocity().Size2D()>310?156:117))
  {
   Step=0;
   const FVector2D Loc(P.X,P.Y);
   const bool Gallery=P.Z>11&&P.Z<14&&P.Y>-6;
   const bool Dining=P.X< -19.47&&P.Y<3.&&P.Z<9.;
   const bool Rug=(Dining&&FMath::Abs(P.X+31.5)<1.2&&P.Y> -18.6&&P.Y<-.36)||(Office&&FMath::Abs(P.X-14.603)<1.776&&FMath::Abs(P.Y+8.39)<2.304)
    ||(Gallery&&FVector2D::Distance(Loc,FVector2D(1.75,1.728))<1.704)
    ||(P.Y< -8.82&&P.Y> -13.45&&FMath::Abs(FMath::Abs(P.X)-1.82)<.8)
    ||FVector2D::Distance(Loc,FVector2D(37.44,-10.47))<3.32;
   FString Kind=Rug?TEXT("rug"):((P.Y< -3&&P.X>30&&P.X<42.2)||Gallery||Office||Dining?TEXT("wood"):TEXT("stone"));
   if(Interior>=0)Kind=(Interior==2||Interior==3)?TEXT("wood"):TEXT("stone");
   if(P.Z< -3)Kind=TEXT("stone");
   Sfx(Kind+FString::FromInt(1+StepN++%3),GetActorLocation(),.67f);
  }
 }
}
void AAstralWalker::Warp(double X,double Y,double Z,float Yaw,float Pitch)
{
 bFlowHasView=false;
 GetCharacterMovement()->StopMovementImmediately();
 SetActorLocation(Met(X,Y,Z+.91),false,nullptr,ETeleportType::TeleportPhysics);
 Controller->SetControlRotation(FRotator(Pitch,Yaw,0));
}
void AAstralWalker::Say(const FString& Text)
{
 Notice=Text;NoticeEnd=Elapsed+3.8;
 UE_LOG(LogTemp,Display,TEXT("Interaction %s"),*Text);
}
FString AAstralWalker::Area() const
{
 const auto P=GetActorLocation()*.01;
 if(P.X< -43.63&&P.X> -54.59&&P.Y< -5.73&&P.Y> -16.79&&P.Z<2.)return TEXT("主楼西翼  ·  魔法厨房");
 if(P.X< -87.7&&P.Y< -28.&&P.Z>6.21&&FVector::DistSquared2D(P,FVector(-104,-44,0))<16.91*16.91){
  if(P.Z>38.16)return TEXT("炽星塔  ·  净火试炼厅");
  if(P.Z>29.84)return TEXT("炽星塔  ·  结界观测环");
  if(P.Z>22.12)return TEXT("炽星塔  ·  控火量室");
  if(P.Z>14.83)return TEXT("炽星塔  ·  护具整备室");
  return TEXT("炽星塔  ·  西梯与休息台");
 }
 if(OnMoonWalk(P)){
  if(P.X< -83.85&&P.Y<52.05)return TEXT("影时  ·  网球场");
  if(FVector::Dist2D(P,FVector(-75.,46.,0.))<7.04)return TEXT("影时  ·  影月露台");
  return TEXT("影时  ·  露台南廊");
 }
 if(P.Z>8.72&&P.Y < -19.72&&P.Y > -47.3&&P.X > -60.7&&P.X < -20.){
  if(P.Z>16.8&&P.X> -38.5)return TEXT("炽焰  ·  观龙台");
  if(P.Z>15.2)return TEXT("炽焰  ·  护炉塔上层");
  return TEXT("炽焰  ·  回火工坊");
 }
 const auto Arc=ArcName(P);if(!Arc.IsEmpty())return Arc;
 const auto Room=UnderName(P);if(!Room.IsEmpty())return Room;
 if(Moving)return TEXT("中央主楼  ·  观星升降台");
 if(Region()>=0||(Deck()>0&&Deck()<6))return RegionName();
 if(P.Z>36)return TEXT("星辰天台  ·  观星台");
 if(P.X< -6&&P.Y<5&&P.Z<9)return P.X< -19.5?TEXT("主楼西翼  ·  餐厅"):TEXT("主楼西翼  ·  餐前廊");
 if(P.Y< -6&&P.X<5)return TEXT("中央主楼  ·  北阶");
 if(P.Z>11&&P.X< -6.35)return TEXT("主楼二层  ·  公共教室");
 if(P.Z>11&&P.X>=6)return TEXT("主楼二层  ·  猫咖角");
 if(P.Z>11&&P.X<6)return TEXT("主楼二层  ·  普通图书馆");
 if(P.Y>53.0)return FVector2D::Distance({P.X,P.Y},{92.,96.})<14.?TEXT("灵愈学院  ·  愈园喷泉"):TEXT("五芒星广场  ·  东南石桥");
 if(P.Y>6)return TEXT("五芒星广场");
 if(P.X<6)return TEXT("中央主楼  ·  一层大厅");
 if(P.X>42.16&&P.Y>=-5.18&&P.Y<=5.18)return P.X<45.91?TEXT("医疗部  ·  西廊定位符"):TEXT("东翼  ·  医疗部");
 if(P.Y< -3&&P.X<18)return TEXT("灵宠中心  ·  教导办公室");
 if(P.Y< -3)return P.X<30?TEXT("灵宠中心  ·  星爪接待厅"):TEXT("灵宠中心  ·  晴窗陪伴室");
 return P.X<31?TEXT("主楼东翼  ·  星辉回廊"):TEXT("东翼  ·  医疗部回廊");
}
int AAstralWalker::FindAction()
{
 const auto P=GetActorLocation()*.01;
 Prompt.Empty();
 if(Moving||UnderTravel)return -1;
 if(int SpeakerId=FacultyAction(P);SpeakerId>=0)return SpeakerId;
 const int Arc=ArcAction(P);if(Arc!=-2)return Arc;
 const int Court=CourtAction(P);if(Court!=-2)return Court;
 int Under=UnderAction(P);if(Under!=-2)return Under;
 const int Site=NearSite();
 if(Site!=-2)return Site;
 if(P.X< -18&&P.Y<4.5&&P.Z<9.)return WestAction(P);
 if(P.Y>53.&&FVector2D::Distance({P.X,P.Y},{92.,96.})<6.44){
  if(CoinClock<2.7f)return -1;
  Prompt=WishMade&&!CheckedSpring?TEXT("查看泉水留下的痕迹"):TEXT("向愈园喷泉投一枚许愿硬币");
  return WishMade&&!CheckedSpring?20:19;
 }
 if(P.X< -2.45&&P.X> -4.46&&fabs(P.Y-2.47)<1.03&&((P.Z>11&&P.Z<13&&!Top)||(P.Z>36&&Top))){
  Prompt=Top?TEXT("乘升降台返回图书馆"):(Permit?TEXT("持许可前往星辰天台"):TEXT("出示导师许可  ·  试玩凭证"));return 9;
 }
 if(P.Z>36)
 {
  if(Telescope||FVector2D::Distance({P.X,P.Y},{2.38,-.05})<1.65){Prompt=Telescope?TEXT("收起望远镜"):TEXT("透过目镜观察星空");return 10;}
  if(FVector2D::Distance({P.X,P.Y},{6.35,3.42})<2.38){Prompt=SeenMarks&&!CopiedMarks?TEXT("补记六枚星点"):TEXT("翻阅冬夜观测记录");return 11;}
  if(FVector2D::Distance({P.X,P.Y},{-4.65,-3.05})<3.32){Prompt=Turning?TEXT("停住星环"):TEXT("拨动浑天仪的星环");return 12;}
  return -1;
 }
 if(P.Z>11&&P.X< -6.35){
  if(InLesson||(P.Y> -1.04&&P.Y<.109&&FMath::Abs(P.X+10.6)<1.02)){
   Prompt=PracticeDone?TEXT("再试一次  ·  风中的灯"):TEXT("点灯  ·  元素感知与控火基础");return 33;
  }
  return -1;
 }
 if(P.Z>11&&P.X>=6)return CafeAction(P);
 if(P.Z>11&&P.X<6){
  if(FVector2D::Distance({P.X,P.Y},{2.16,-1.82})<1.87){Prompt=TEXT("翻阅星辉学院地志");return 13;}
  return -1;
 }
 if(P.Y< -8.35&&P.X>20.4&&P.X<27.6)
 {
  if(Posted&&Rang&&!Invited&&Status[0]&&FMath::Abs(P.X-24.)<.53){Prompt=TEXT("取走喵白的来访签");return 18;}
  if(P.X<24){Prompt=Posted?TEXT("留言已密封投递"):TEXT("投递密封留言");return 6;}
  Prompt=TEXT("按响柜台铃");return 5;
 }
 if(P.X<18.&&P.Y< -3.2&&P.Z<9.){
  if(FVector2D::Distance({P.X,P.Y},{11.94,-8.})<1.91){Prompt=StampRead?TEXT("再看来访登记簿"):TEXT("在来访簿上签名");return 16;}
  if(FVector2D::Distance({P.X,P.Y},{14.99,-4.21})<1.87){Prompt=LetterSorted?TEXT("查看公用信架"):TEXT("查收回执");return 17;}
 }
 const TCHAR* Names[]={TEXT("星爪接待厅"),TEXT("晴窗陪伴室"),TEXT("医疗部回廊侧门"),TEXT("主楼正门"),Invited?TEXT("教导办公室"):TEXT("教导办公室  ·  仅限受邀"),TEXT("西翼餐厅")};
 for(int i=0;i<Doors.Num();i++)
 {
  const auto V=GetActorLocation()-Doors[i].Center;
  if(V.Size2D()<(i==3?315:249))
  {
   Prompt=FString(((i==4&&!Invited)||(PrivateRoom&&(i==1||i==2)))?TEXT(""):(Doors[i].Open?TEXT("关门  ·  "):TEXT("开门  ·  ")))+Names[i];
   return i==5?21:i;
  }
 }
 if(P.X> -5.96&&P.X< -3.5&&FMath::Abs(P.Y)<2&&Roof){Prompt=Permit?TEXT("星图台  ·  查看上楼路线"):TEXT("领取导师许可  ·  观星试玩");return 8;}
 if(P.X>40.3)return WardAction(P);
 return -1;
}
void AAstralWalker::Handle(int Id)
{
 if(Id<0)return;
 if(Id>=186&&Id<=195){UseStation(Id);return;}
 if(Id==184||Id==185){GreetPet(Id);return;}
 if(Id==180){TemperedAt=Elapsed;Say(TEXT("炉火转亮。再等一刻，让赤铜缓慢冷却。"));return;}
 if(Id==181){DragonScope=!DragonScope;FriendsSeen|=64;ScopedAt=Elapsed;return;}
 if(Id>=160&&Id<164){Speak(Id);return;}
 if(Id>=120&&Id<=156){ArcUse(Id);return;}
 if(Id>=110&&Id<=112){CourtUse(Id);return;}
 if(Id>=95||Id==47){UnderUse(Id);return;}
 if(Id>=40){UseSite(Id);return;}
 if(Id>=34&&Id<=36){WardUse(Id);return;}
 if(Id==33){WorkLamp();return;}
 if(Id>=30){CafeUse(Id);return;}
 if(Id>=22){Serve(Id);return;}
 if(Id==19){CastCoin();return;}
 if(Id==20){
  CheckedSpring=true;
  Sfx(TEXT("star"),Impact,.49f);
  Say(TEXT("水色清透，未显出诅咒残留。池底还能看见别人的许愿币。"));
  return;
 }
 if(Id==4&&!Invited){
  Say(!Rang||!Posted?TEXT("请先在前台按铃、投信，等候来访签。"):!Status[0]?TEXT("喵白正在巡查。按 1 恢复当值。"):TEXT("请到前台正中的登记簿上领取来访签。"));return;
 }
 if(Id<=4||Id==21)
 {
  if(PrivateRoom&&(Id==1||Id==2)){Say(TEXT("门外星灯已亮，正在单独谈话。"));return;}
  auto& Door=Doors[Id==21?5:Id];
  auto V=GetActorLocation()-Door.Center;
  if(Door.Open&&(V.Size2D()<Door.Width+51||FMath::Abs(V.Dot(FRotator(0,Door.Yaw+90,0).Vector()))<52)){Say(TEXT("请先离开门扇的开合范围"));return;}
  Door.Open=!Door.Open;Sfx(TEXT("door"),Door.Center+FVector(0,0,130),.75);
  if(Id==0)Task=FMath::Max(Task,1);
  if(Id==2&&Posted)Task=4;
  return;
 }
 if(Id==5){
  Flash=Elapsed;Sfx(TEXT("bell"),Met(25,-10.5,1.25),.8);
  if(!Rang&&Posted)InviteTime=Elapsed;
  Rang=true;
  Say(Posted&&Status[0]&&!Invited?TEXT("登记簿上方浮出一张来访签。"):TEXT("铃声沿着书架传开，星灯回应了你。"));Task=FMath::Max(Task,2);
 }
 if(Id==6){
  if(Posted){Say(TEXT("已收妥这一封留言，无需重复投递。"));return;}
  Sfx(TEXT("mail"),Met(23,-10.5,1.16),.8f);Posted=true;Delivery=Elapsed;Task=3;
  InviteTime=Elapsed;
  Say(Rang&&Status[0]?TEXT("蜡印已封好。来访签在柜台正中的登记簿上。"):TEXT("蜡印已封好  ·  留言投递成功"));
 }
 if(Id==18&&Rang&&Posted&&Status[0]&&!Invited){
  Invited=true;Sfx(TEXT("star"),Met(24,-10.72,1.46),.44f);
  Say(TEXT("喵白邀你进教导办公室。面向柜台，走左边的门。"));
 }
 if(Id==16&&Invited){
  Sfx(TEXT("pages"),Met(11.99,-8,1.09),.55f);
  Say(StampRead?TEXT("巡查表旁压着一副银边眼镜，镜脚拴着一段细绳。"):TEXT("已签名。去南窗下的公用信架取回执，档案柜须保密。"));
  StampRead=true;
 }
 if(Id==17&&Invited){
  if(!StampRead){Say(TEXT("请先在喵白的书桌前登记。"));return;}
  Sfx(TEXT("mail"),Met(14.99,-4.14,1.06),.62f);
  Say(LetterSorted?TEXT("你的格子已经空了。"):TEXT("收妥回执。要查阅地下目录，可回书桌向喵白单独申请。"));
  LetterSorted=true;if(Receipt)Receipt->SetVisibility(false);
 }
 if(Id==7)Say(TEXT("穿过前方石拱，左壁是定位符文。沿走廊向西回大厅。"));
 if(Id==8|| (Id==9&&Dock==0&&!Permit)){
  Permit=true;Sfx(TEXT("star"),GetActorLocation());Say(Id==8?TEXT("获准观星  ·  从大厅北侧上楼，到二层图书馆。"):TEXT("许可已核验  ·  再按 E 启动升降台。"));return;
 }
 if(Id==9&&!Moving){
  Ride(Dock==0?6:0);return;
 }
 if(Id==12){Turning=!Turning;Tuned=true;Sfx(TEXT("orbit"),Met(-4.65,-3.05,38.4));Say(Turning?TEXT("黄道与行星环开始转动。"):TEXT("星环停在此刻。"));}
 if(Id==13){
  ReadBook=true;Sfx(TEXT("pages"),Met(2.16,-1.82,11.94));
  const TCHAR* Pages[]={
   TEXT("地志  ·  壹    四元结界之外，未受指引的人只能看见雾中的荒山。"),
   TEXT("地志  ·  贰    西北是炽星塔，东北能看见符术学院的悬浮研究室。"),
   TEXT("地志  ·  叁    西南的沙漏钟塔正对着东南的愈园。沿东边爪印可去猫咖角。")};
  Say(Pages[Leaf]);Leaf=(Leaf+1)%3;
 }
 if(Id==15){FoundCup=true;Sfx(TEXT("star"),Met(9.02,-1.05,11.8),.21f);Say(Status[0]?TEXT("小笺上写着「喵白女士只许摸三下。」"):TEXT("篮子还是温的，喵白出去巡查了。"));}
 if(Id==10){Telescope=!Telescope;Field=24;HeldField=0;ShiftX=ShiftY=0;if(Telescope)Controller->SetControlRotation(FRotator(22,-41.88,0));}
 if(Id==11)InkStars();
}

bool AAstralWalker::LoadExhibit(const FString& Name){
 static const TCHAR* Parts[]={TEXT("SealSun_"),TEXT("TimePour_"),TEXT("Reprise0_"),TEXT("Reprise1_"),TEXT("Reprise2_"),TEXT("LogicInput_"),TEXT("LogicExecute_"),TEXT("LogicOutput_"),TEXT("CareBlossom_")};
 for(int i=0;i<9;i++)if(Name.StartsWith(Parts[i])){
  auto* M=ReadMesh(Name);
  if(!M){UE_LOG(LogTemp,Error,TEXT("Exhibit missing %s"),*Name);return true;}
  auto* Part=AddMesh(M,FVector::ZeroVector,true);
  Demonstrations[i]=Part;Part->SetVisibility(false);
  if(i!=8)Part->SetCastShadow(false);
  if(i==1)for(int j=9;j<14;j++){
   auto* Grain=AddMesh(M,FVector::ZeroVector,true);Grain->SetCastShadow(false);
   Grain->SetVisibility(false);Demonstrations[j]=Grain;
  }
  return true;
 }
 return false;
}
