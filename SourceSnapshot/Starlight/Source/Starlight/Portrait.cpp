// Runtime faculty, coats and articulated bronze. The editable centimetre mesh sources live under Studio/.
// All articulated objects use the same local-space vertex format. There are no image impostors.
#include "AstralMode.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Math/Float16.h"
#include "Serialization/MemoryReader.h"
#include "GameFramework/PlayerController.h"
namespace Spire
{
struct FRippleChannel { const TCHAR* Name; FVector Centre; };
#include "Enamel.inl"
struct FLecturer
{
 const TCHAR* Model;
 const TCHAR* Name;
 const TCHAR* House;
 FVector Foot;
 float Angle;
 float Eye;
 const TCHAR* Greeting;
 const TCHAR* Advice;
};
// Target, landing height and clear approach by the instrument or its lectern.
struct FDesk { FVector Focus; double Floor,Reach; const TCHAR* Action; };
static const FDesk Devices[]={
 {{-103.038,-42.623,17.62},16.53,2.18,TEXT("护具整备  ·  核对皮带与内衬")},
 {{-102.918,-44.756,25.06},23.73,2.32,TEXT("控火量室  ·  读压缩刻度")},
 {{-102.131,-41.325,32.89},31.65,1.91,TEXT("结界观测  ·  比对两道记录")},
 {{-105.746,-42.780,40.856},39.93,1.64,TEXT("黑曜石祭坛  ·  查看试炼告示")},
 {{98.9871,-49.6587,7.021},4.5,2.18,TEXT("原纹柜  ·  记下缺笔方向")},
 {{106.041,-44.4138,7.021},4.5,2.18,TEXT("校纹柜  ·  推动黄铜拨片")},
 {{-50.30,-11.25,1.078},0.,1.98,TEXT("后厨  ·  检查烹饪魔法阵")},
 {{-53.756,-11.25,1.18},0.,1.56,TEXT("面包炉  ·  查看火候")},
 {{-51.42,-6.526,1.296},0.,1.54,TEXT("调味天平  ·  核对砝码")}
};
// Office slots use Concord's seat index (FB, CS, SW, VH), not the outdoor cast order.
static FVector FilingTray(int32 Index,double Feed)
{
 static const FVector Mouth[]={{9.541,-3.328,21.826},{7.631,3.328,21.826},{12.224,-3.328,21.826},{10.314,3.328,21.826}};
 return Mouth[Index]+FVector((Index&1)?.866025404:-.866025404,0.,-.5)*Feed;
}
static const FLecturer Staff[]={
 {TEXT("Toby"),TEXT("姚尔"),TEXT("炽焰学院"),{-82.33480,-31.27953,3.75},140.f,1.74f,
 TEXT("先把火收住。火焰离开掌心以后，仍要听你的。"),
 TEXT("试过炉台，再去铸造廊。留心铜面上的倒影，你会先看见屋脊的龙。")},
 {TEXT("Larry"),TEXT("刘玄希"),TEXT("符术学院"),{98.75863,-46.81687,4.5},80.f,1.71f,
 TEXT("你也在看这道符？把书侧过来，试试看哪一笔接得上。"),
 TEXT("旧拓片留下的空白也是线索。先记下笔画的方向，别急着补全。")},
 {TEXT("Mona"),TEXT("马舒羽"),TEXT("影时学院"),{-97.47972,91.27972,1.44},90.f,1.61f,
 TEXT("等一等。你听见的第二声脚步，未必来自另一个人。"),
 TEXT("让影子先走，自己留在光里。记住钟针的位置，再试一次。")},
 {TEXT("Stella"),TEXT("沈惟"),TEXT("灵愈学院"),{106.24934,122.37009,.2},-40.f,1.59f,
 TEXT("靠近些。看这片叶子，昨晚它还蜷着，今早已经舒展开了。"),
 TEXT("照看幼苗要给它留一点时间。你也一样，累了就来窗下歇一会儿。")}
};
struct FPerformer
{
 UProceduralMeshComponent* Mesh=nullptr;
 UProceduralMeshComponent* Fringes=nullptr;
 float Phase=0,Turn=0,NextBlink=0,BlinkAge=1,PreviousBreath=0,Shoulders=0,Pitch=0,Glance=0,LidAim=0;
 float PreviousYaw=0.f,ChainDrag=0.f,DistanceFocus=0.f;
 int32 Cycles=0;
};
#pragma pack(push,1)
struct FFigureVertex
{
 float P[3];
 int16 N[3];
 uint8 RGB[4];
 FFloat16 U,V,LX,LY,LZ;
 int16 Pivot;
};
#pragma pack(pop)
static_assert(sizeof(FFigureVertex)==34,"Studio vertex format");
static UProceduralMeshComponent* Load(AActor* Outer,const TCHAR* Key,const FVector& Foot,float Angle, float Limit,UProceduralMeshComponent** Fine=nullptr)
{
 TArray<uint8> Data;
 const FString Path=FPaths::ProjectContentDir()/TEXT("WalkData")/(FString(Key)+TEXT(".figure"));
 if(!FFileHelper::LoadFileToArray(Data,*Path)){UE_LOG(LogTemp,Warning,TEXT("SPIRE absent %s"),Key);return nullptr;}
 FMemoryReader R(Data,true);
 uint32 Magic=0,Ver=0,Count=0,Stride=0; R<<Magic<<Ver<<Count<<Stride;
 if(R.IsError()||Magic!=0x52415453||Ver!=14||!Count||Count>32||Stride!=sizeof(FFigureVertex))return nullptr;
 auto Mesh=NewObject<UProceduralMeshComponent>(Outer);
 Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Mesh->SetGenerateOverlapEvents(false);
 Mesh->SetCanEverAffectNavigation(false);
 Mesh->SetMobility(EComponentMobility::Movable);
 Mesh->SetWorldLocationAndRotation(Foot*100.,FRotator(0.,Angle,0.));
 Mesh->SetBoundsScale(1.16f);Mesh->SetCastShadow(true);
 Mesh->SetCullDistance(Limit);
 Mesh->SetReceivesDecals(false);
 int Total=0;
 for(uint32 k=0;k<Count;++k){
  ANSICHAR Label[17]={};
  R.Serialize(Label,16);
  uint32 Num=0,Idx=0;R<<Num<<Idx;
  if(R.IsError()||Num==0||Idx==0||Num>3300000||Idx>14000000||Idx%3||R.Tell()+int64(Num)*Stride+int64(Idx)*4>Data.Num())return nullptr;
  const FFigureVertex* Stream=reinterpret_cast<const FFigureVertex*>(Data.GetData()+R.Tell());
  R.Seek(R.Tell()+int64(Stride)*Num);
  FProcMeshSection Sec;
  Sec.bEnableCollision=false;Sec.bSectionVisible=true;Sec.SectionLocalBox.Init();
  Sec.ProcVertexBuffer.SetNumUninitialized(Num);
  for(uint32 j=0;j<Num;++j){
   const auto& A=Stream[j];auto& B=Sec.ProcVertexBuffer[j];
   B.Position=FVector(A.P[0],A.P[1],A.P[2]);Sec.SectionLocalBox+=B.Position;
   B.Normal=FVector(A.N[0],A.N[1],A.N[2])/32767.;
   const FVector T=FMath::Abs(B.Normal.Z)<.96?FVector(-B.Normal.Y,B.Normal.X,0.):FVector(B.Normal.Z,0.,-B.Normal.X);
   B.Tangent=FProcMeshTangent(T.GetSafeNormal(),false);
   B.Color=FColor(A.RGB[0],A.RGB[1],A.RGB[2],A.RGB[3]);
   B.UV0=FVector2D(float(A.U),float(A.V));
   B.UV1=FVector2D(float(A.LX),float(A.LY));
   B.UV2=FVector2D(float(A.LZ),A.Pivot/32767.);
   B.UV3=FVector2D(A.P[0],A.P[1]);
  }
  auto& Indices=Sec.ProcIndexBuffer;Indices.SetNumUninitialized(Idx);R.Serialize(Indices.GetData(),int64(Idx)*4);
  for(auto V:Indices)if(uint32(V)>=Num)return nullptr;
  const FString Name=FString::Printf(TEXT("M_Studio_%s"),ANSI_TO_TCHAR(Label));
  auto Surface=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Academy/%s.%s"),*Name,*Name));
  if(!Surface){UE_LOG(LogTemp,Error,TEXT("SPIRE unloaded material %s"),*Name);return nullptr;}
  // Only the fire lecturer supplies a cap. Keep the dense hair mass in the
  // regular shadow pass. Do not quantise individual 70-micron flyaways into
  // opaque centimetre-wide texels. Both groups receive the same scene lighting.
  if(Fine && !*Fine && !FCString::Strcmp(Key,TEXT("Toby")) && Name==TEXT("M_Studio_hair") &&
     !FParse::Param(FCommandLine::Get(),TEXT("TobyFullShadow"))){
   FProcMeshSection Core,Detail;
   Core.bEnableCollision=false;Detail.bEnableCollision=false;
   Core.bSectionVisible=true;Detail.bSectionVisible=true;
   Core.SectionLocalBox.Init();Detail.SectionLocalBox.Init();
   TArray<int32> Dest;Dest.SetNumUninitialized(Num);
   for(uint32 j=0;j<Num;++j){
    const auto& B=Sec.ProcVertexBuffer[j];
    auto& Batch=(B.Color.A==254)?Core:Detail;
    Dest[j]=Batch.ProcVertexBuffer.Add(B);
    Batch.SectionLocalBox+=B.Position;
   }
   if(Core.ProcVertexBuffer.Num() && Detail.ProcVertexBuffer.Num()){
    for(int32 j=0;j<int32(Idx);j+=3){
     const bool Bulk=Sec.ProcVertexBuffer[Indices[j]].Color.A==254;
     auto& Batch=Bulk?Core:Detail;
     for(int Corner=0;Corner<3;Corner++){
      const int32 Src=Indices[j+Corner];
      if((Sec.ProcVertexBuffer[Src].Color.A==254)!=Bulk)return nullptr;
      Batch.ProcIndexBuffer.Add(Dest[Src]);
     }
    }
    auto Strand=NewObject<UProceduralMeshComponent>(Outer);
    Strand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Strand->SetGenerateOverlapEvents(false);Strand->SetCanEverAffectNavigation(false);
    Strand->SetMobility(EComponentMobility::Movable);
    Strand->SetWorldLocationAndRotation(Foot*100.,FRotator(0.,Angle,0.));
    Strand->SetBoundsScale(1.48f);Strand->SetCastShadow(false);
    Strand->SetCullDistance(Limit);Strand->SetReceivesDecals(false);
    Strand->SetProcMeshSection(0,Detail);Strand->SetMaterial(0,Surface);
    Strand->SetCustomPrimitiveDataFloat(11,FMath::Cos(FMath::DegreesToRadians(Angle)));
    Strand->SetCustomPrimitiveDataFloat(12,FMath::Sin(FMath::DegreesToRadians(Angle)));
    Strand->RegisterComponent();*Fine=Strand;
    UE_LOG(LogTemp,Display,TEXT("TOBY coiffure bulk=%d filaments=%d"),Core.ProcIndexBuffer.Num()/3,Detail.ProcIndexBuffer.Num()/3);
    Sec=MoveTemp(Core);
   }
  }
  Mesh->SetProcMeshSection(k,Sec);Mesh->SetMaterial(k,Surface);
  Total+=int(Idx/3);
 }
 if(R.IsError()||R.Tell()!=Data.Num())return nullptr;
 Mesh->SetCustomPrimitiveDataFloat(11,FMath::Cos(FMath::DegreesToRadians(Angle)));
 Mesh->SetCustomPrimitiveDataFloat(12,FMath::Sin(FMath::DegreesToRadians(Angle)));
 Mesh->RegisterComponent();
 UE_LOG(LogTemp,Display,TEXT("SPIRE model=%s sections=%u triangles=%d at=%s"),Key,Count,Total,*Foot.ToString());
 return Mesh;
}
static UPointLightComponent* Fill(AActor* Host,const FVector& At,float Strength,float Radius,const FLinearColor& Hue)
{
 auto L=NewObject<UPointLightComponent>(Host);
 L->SetMobility(EComponentMobility::Movable);L->SetWorldLocation(At*100.);
 L->SetLightColor(Hue);L->SetAttenuationRadius(Radius);L->SetSourceRadius(18.f);
 L->SetCastShadows(false);L->SetIntensityUnits(ELightUnits::Lumens);L->SetIntensity(Strength);
 L->SetIndirectLightingIntensity(0.f);L->RegisterComponent();return L;
}
static void Solid(AActor* Host,const FVector& Base,float Radius,float HalfHeight)
{
 auto Bound=NewObject<UCapsuleComponent>(Host);
 Bound->SetMobility(EComponentMobility::Static);Bound->InitCapsuleSize(Radius,HalfHeight);
 Bound->SetWorldLocation(Base*100.+FVector(0,0,HalfHeight));
 Bound->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Bound->SetCollisionObjectType(ECC_WorldStatic);
 Bound->SetCollisionResponseToAllChannels(ECR_Ignore);Bound->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
 Bound->CanCharacterStepUpOn=ECB_No;Bound->SetGenerateOverlapEvents(false);Bound->RegisterComponent();
}
}
#include "Clockworks.inl"
struct FSpireCompany
{
 Spire::FClockworks Clockworks;
 Spire::FPerformer Faculty[4],Pets[3];
 FVector Bases[3]={};float Yaws[3]={};
 UProceduralMeshComponent* Dragon=nullptr;
 UProceduralMeshComponent* Pointer=nullptr;
 UProceduralMeshComponent* LockSlide=nullptr;
 UProceduralMeshComponent* Dispatch[4]={};
 UProceduralMeshComponent* Bands[UE_ARRAY_COUNT(Spire::Channels)]={};
 TArray<FVector4d> Tone;
 bool WithinRotunda=false;
 uint8 Slipped=0;
 float SlipFeed[4]={-.016f,-.016f,-.016f,-.016f};
 float UnlockTravel=0;
 UProceduralMeshComponent* Halo=nullptr;
 UProceduralMeshComponent* Needle=nullptr;
 float Dial=0.f,Orbit=0.f;
 UPointLightComponent* Flare=nullptr;
 UPointLightComponent* Kiln=nullptr;
 UPointLightComponent* Bellows=nullptr;
 TArray<TPair<UPointLightComponent*,float>> CrownLights;
 int8 Lit=-1;
 bool PoseStudy=false;
};
void AAstralWalker::CreateFaculty()
{
 using namespace Spire;
 if(!Campus||FParse::Param(FCommandLine::Get(),TEXT("NoStudio")))return;
 Company=MakeShared<FSpireCompany>();
 Company->Clockworks.Mount(Campus);
 Sandwork=Company->Clockworks.Equipped;
 LoadCompanions();
 Company->Tone.Init(FVector4d(1.,0.,0.,0.),UE_ARRAY_COUNT(Channels));
 for(int32 I=0;I<int32(UE_ARRAY_COUNT(Channels));++I){
  const auto& Inlay=Channels[I];
  Company->Bands[I]=Load(Campus,Inlay.Name,Inlay.Centre,0.f,2030.f);
  if(Company->Bands[I]){
   Company->Bands[I]->SetCustomPrimitiveDataVector4(4,Company->Tone[I]);
  }
 }
 Company->Halo=Load(Campus,TEXT("CopperHalo"),Devices[6].Focus,0.f,2370.f);
 Company->Needle=Load(Campus,TEXT("CopperNeedle"),Devices[8].Focus,0.f,1370.f);
 for(int32 Slot=0;Slot<4;++Slot){
  auto* Slip=Load(Campus,TEXT("DespatchSlip"),FilingTray(Slot,-.016),Slot&1?0.f:180.f,1530.f);
  if(Slip)Slip->SetVisibility(false);
  Company->Dispatch[Slot]=Slip;
 }
 Company->LockSlide=Load(Campus,TEXT("SpLatch"),FVector(106.082753865,-44.408982109,5.151),0.f,1560.f);
 Company->Pointer=Load(Campus,TEXT("Pointer"),Devices[5].Focus,-83.36749f,2370.f);
 if(!FParse::Param(FCommandLine::Get(),TEXT("NoDrake"))){
  const FVector Base(-46.49279109,-33.33987983,26.60);
  Company->Dragon=Load(Campus,TEXT("Drake"),Base,30.f,0.f);
  if(Company->Dragon){
   const FVector Muzzle=Base+FRotator(0.,30.,0.).RotateVector(FVector(9.02,3.98,6.803));
   Company->Flare=Fill(Campus,Muzzle,1850.f,681.f,FLinearColor(1.f,.211f,.032f));
   // Shielded, off-axis bronze uplights mark the crown and the return across the south sill.
   Fill(Campus,Base+FVector(9.461,2.62,-1.618),1380.f,615.f,FLinearColor(1.f,.484f,.173f));
   Fill(Campus,Base+FVector(2.849,9.279,-1.946),1113.f,564.f,FLinearColor(1.f,.362f,.136f));
   // Shield the inner rooms from the night wash. The five outer lights are limited to the ledges,
   // the cold edge lights sit high on the wings and do not reach the student walk.
   auto Cowl=[&](FVector P,float Power,float Radius,FLinearColor Hue,float Size){
    auto L=Fill(Campus,P,0.f,Radius,Hue);
    L->SetSourceRadius(Size);L->SetSpecularScale(.46f);
    Company->CrownLights.Emplace(L,Power);
   };
   Company->Bellows=Fill(Campus,{-52.083,-26.052,5.273},441.f,484.f,FLinearColor(1.f,.217f,.056f));
   Company->Bellows->SetSourceRadius(58);
   Cowl({-45.29,-24.23,5.27},597,401,{1.f,.268f,.09f},46);
   Cowl({-47.527,-24.136,11.173},814,454,{1.f,.529f,.219f},34);
   Cowl({-53.732,-27.563,11.173},668,412,{1.f,.361f,.138f},33);
   Cowl({-38.00,-29.64,11.17},514,379,{1.f,.423f,.195f},25);
   Cowl({-50.816,-24.746,21.293},834,448,{.372f,.495f,1.f},92);
   Cowl(Base+FVector(-6.43,7.738,6.497),2542,947,{.437f,.547f,1.f},131);
   Cowl(Base+FVector(.457,8.159,2.547),1177,691,{1.f,.435f,.153f},49);
   Company->Kiln=Fill(Campus,FVector(-46.349014,-32.249317,11.73),531.f,433.f,FLinearColor(1.f,.291f,.053f));
  }
 }
 Company->PoseStudy=FieldViews&&FParse::Param(FCommandLine::Get(),TEXT("PoseStudy"));
 for(int i=0;i<4;i++){
  auto& A=Staff[i];auto& N=Company->Faculty[i];
  N.Mesh=Load(Campus,A.Model,A.Foot,A.Angle,6700.f,&N.Fringes);
  if(!N.Mesh)continue;
  N.Mesh->SetCustomPrimitiveDataFloat(4,A.Eye*100.f-3.4f);
  if(N.Fringes)N.Fringes->SetCustomPrimitiveDataFloat(4,A.Eye*100.f-3.4f);
  Solid(Campus,A.Foot,35.f,89.f);
  N.Phase=.81f+1.85f*i;N.NextBlink=1.9f+.41f*i;
  const auto Facing=FRotator(0,A.Angle,0);
  if(FParse::Param(FCommandLine::Get(),TEXT("PortraitFirst"))){
   const FVector Lamp=A.Foot+Facing.RotateVector(FVector(.88,.55,A.Eye+.45));
   Fill(Campus,Lamp,97.f,184.f,FLinearColor(1,.839f,.749f));
  }else{
   // Key is high and offset, leaving the ambient bounce on the far cheek.
   constexpr float Flux[]={52.f,67.f,51.f,73.f};
   const FVector Lamp=A.Foot+Facing.RotateVector(FVector(1.149,.689,A.Eye+.483));
   auto L=Fill(Campus,Lamp,Flux[i],238.f,FLinearColor(1.f,.905f,.824f));
   L->SetSourceRadius(22.f);
   const FVector Back=A.Foot+Facing.RotateVector(FVector(-.62,-.89,A.Eye+.64));
   constexpr float Rim[]={35.f,26.f,23.f,26.f};
   auto Glint=Fill(Campus,Back,Rim[i],164.f,i==1||i==2?FLinearColor(.741f,.782f,1.f):FLinearColor(1.f,.701f,.498f));
   Glint->SetSourceRadius(24.f);
  }
 }
}

void AAstralWalker::FacultyTick(float D)
{
 if(!Company)return;
 Company->Clockworks.Move(Elapsed,SandUntil);
 // Only a real response from the original access controller reveals the wax seal.
 if(Company->Slipped!=SentSeats){
  for(int32 Slot=0;Slot<4;++Slot){
   const uint8 Bit=uint8(1<<Slot);
   if(!(SentSeats&Bit)||(Company->Slipped&Bit))continue;
   auto* Slip=Company->Dispatch[Slot];
   if(!Slip)continue;
   const float Clock=Elapsed-ReplyTime[Slot];
   const bool Approved=(Chiefs&Bit)!=0;
   const float Feed=Approved ? .036f+.112f*FMath::SmoothStep(0.f,.195f,Clock)
                            : -.016f+.052f*FMath::SmoothStep(-.69f,-.42f,Clock);
   if(Feed<=-.016f)continue;
   if(!Slip->IsVisible())Slip->SetVisibility(true);
   if(Feed>Company->SlipFeed[Slot]){
    Slip->SetWorldLocation(Spire::FilingTray(Slot,Feed)*100.);
    Company->SlipFeed[Slot]=Feed;
   }
   if(Approved&&Clock>=.195f){
    Company->Slipped|=Bit;
    UE_LOG(LogTemp,Display,TEXT("SPIRE reply seat=%d signs=%d issued=%d slot=%s"),Slot,Chiefs,int(Company->Slipped),*Slip->GetComponentLocation().ToString());
   }
  }
 }
 const FVector Here=GetActorLocation()*.01;
 const bool Hall=Here.X>88.&&Here.X<114.&&Here.Y> -58.&&Here.Y< -32.&&Here.Z>3.8&&Here.Z<10.3;
 if(Hall||Company->WithinRotunda){
  // Deliberate, fictional player state. No user data, camera or emotion tracking.
  const double Alpha=1.-FMath::Exp(-D*6.87);
  for(int32 I=0;I<int32(UE_ARRAY_COUNT(Spire::Channels));++I){
   auto* Band=Company->Bands[I];
   if(!Band)continue;
   const auto Distance=FVector::Distance(Here+FVector(0.,0.,.61),Spire::Channels[I].Centre);
   const double V=Hall?1.-FMath::SmoothStep(1.84,9.61,Distance):0.;
   const FVector4d Target(double(RuneMood==0),double(RuneMood==1),double(RuneMood==2),V);
   auto& Tone=Company->Tone[I];
   if(Hall&&Tone.Equals(Target,.0017))continue;
   Tone=Hall?Tone+(Target-Tone)*Alpha:Target;
   Band->SetCustomPrimitiveDataVector4(4,Tone);
  }
  Company->WithinRotunda=Hall;
 }
 if(Here.X< -34.&&Here.X> -66.&&Here.Y> -33.&&Here.Z<9.){
  // Warm oven and kitchen use the same bake clock. The balance tips once when the weights are read.
  if(Company->Halo){
   const float Bake=Cooked?FMath::Clamp((3.4f-Elapsed+BakeAt)*1.33f,0.f,1.f):0.f;
   const float Speed=StationLast==192?FMath::Clamp(2.f-Elapsed+StationAt,0.f,1.f):0.f;
   Company->Orbit=FMath::Fmod(Company->Orbit+D*(3.f+134.f*Bake+45.f*Speed),360.f);
   Company->Halo->SetWorldRotation(FRotator(0.,Company->Orbit,0.));
  }
  if(Company->Needle){
   const float Age=Elapsed-StationAt;
   const float Angle=StationLast==194&&Age<3.f?-12.7f+32.f*FMath::Exp(-1.64f*Age)*FMath::Cos(8.12f*Age):18.7f;
   Company->Dial=FMath::FInterpTo(Company->Dial,Angle,D,11.f);
   Company->Needle->SetWorldRotation(FRotator(Company->Dial,0.f,0.f));
  }
 }
 if(Company->Pointer&&FMath::Abs(IndicatorAngle-IndexStep*30.f)>.001f){
  IndicatorAngle=FMath::FInterpConstantTo(IndicatorAngle,IndexStep*30.f,D,123.f);
  Company->Pointer->SetWorldRotation(FRotator(IndicatorAngle,-83.36749f,0.f));
 }
 if(Company->LockSlide&&Company->UnlockTravel<1.f&&IndicatorAngle>=89.99f&&(StationChecks&32)){
  Company->UnlockTravel=FMath::Min(1.f,Company->UnlockTravel+2.354f*D);
  const double A=FMath::SmoothStep(0.f,1.f,Company->UnlockTravel);
  const FVector LockTarget=FMath::Lerp(FVector(106.082753865,-44.408982109,5.151),FVector(106.056650671,-44.184494641,5.151),A)*100.0;
  Company->LockSlide->SetWorldLocation(LockTarget);
  if(Company->UnlockTravel>=1.f)UE_LOG(LogTemp,Display,TEXT("SPIRE cabinet catch open pathCm=22.6 notch=%d at=%s"),IndexStep,*Company->LockSlide->GetComponentLocation().ToString());
 }
 if(Company->Dragon){
  if(Company->Lit!=int8(Night)){
   for(const auto& Light:Company->CrownLights)Light.Key->SetIntensity(Light.Value*(Night?1.f:.084f));
   Company->Lit=int8(Night);
  }
  const float Beat=.21f*FMath::Sin(Elapsed*6.3f)+.108f*FMath::Sin(Elapsed*13.7f);
  if(FVector::DistSquared2D(Here,FVector(-46.49,-33.34,0)) < 162.f*162.f){
   Company->Bellows->SetIntensity((Night?603.f:231.f)*(1+Beat*.37f));
   Company->Flare->SetIntensity(2200.f*(1+Beat));
   Company->Dragon->SetCustomPrimitiveDataFloat(15,FMath::Sin(Elapsed*1.074f)+.19f*FMath::Sin(Elapsed*2.35f));
   if(FMath::Abs(Here.Z-10.95)<8.f){
    const float Pulse=FMath::Clamp((TemperedAt+5.25f-Elapsed)*.32f,0.f,1.f);
    Company->Kiln->SetIntensity((445.f+1430.f*Pulse)*(1+Beat*.293f));
    Company->Kiln->SetLightColor(FLinearColor(1.f,.235f+.207f*Pulse,.054f+.041f*Pulse));
   }
  }
  if(DragonScope){
   if(Guide||OpenAtlas||FVector::Dist2D(Here,FVector(-30.355,-30.359,0))>2.841||FMath::Abs(Here.Z-18.08)>1.6)DragonScope=false;
   else if(Elapsed-ScopedAt<1.11f&&Controller){
    const FVector Aim=FVector(-44.229,-25.415,35.026)-Here-FVector(0,0,.75);
    Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Aim.Rotation(),D,5.73f));
   }
  }
 }
 for(int i=0;i<4;i++){
  auto& A=Spire::Staff[i];auto& N=Company->Faculty[i];if(!N.Mesh)continue;
  const FVector Offset=Here-A.Foot;
  const double D2=Offset.SizeSquared2D();
  if(Dialogue==i&&(D2>6.25||FMath::Abs(Offset.Z-.90)>1.5||OpenAtlas||Guide||Telescope||InLesson||Practicum>=0)) EndConversation();
  if(D2>225.||FMath::Abs(Offset.Z) > 6.)continue;
  // Give each lecturer a resting breath and a point of interest in the room.
  // Rotation is driven by the player capsule, independent of FOV and capture mode.
  static constexpr float Pace[]={.94f,1.052f,.887f,.984f};
  static constexpr float Incline[]={1.67f,2.33f,1.22f,2.86f};
  static constexpr float IdleFocus[]={-5.4f,8.8f,4.3f,-7.8f};
  static constexpr float RestPitch[]={-1.45f,-4.51f,-2.16f,-3.17f};
  const float Clock=Elapsed*Pace[i]+N.Phase;
  const auto Ease=[D](float A0,float A1,float Rate){
   return A0+(A1-A0)*(1.f-FMath::Exp(-Rate*FMath::Clamp(D,0.f,.082f)));
  };
  const float Delta=FMath::FindDeltaAngleDegrees(A.Angle,float(Offset.Rotation().Yaw));
  const float Near=1.f-FMath::SmoothStep(2.5f,5.81f,float(FMath::Sqrt(D2)));
  const float Attentive=Near*(1.f-FMath::SmoothStep(90.f,134.f,FMath::Abs(Delta)));
  N.DistanceFocus=Ease(N.DistanceFocus,Attentive,Attentive>N.DistanceFocus?10.5f:4.13f);
  const float Attention=N.DistanceFocus;
  const float Elsewhere=FMath::SmoothStep(-.246f,.62f,FMath::Sin(.66f*Clock+N.Phase))*(1.f-Attention);
  const float LookSide=FMath::Clamp(Delta,-41.f,41.f)*FMath::Min(Attention,Attentive+.14f)+Elsewhere*IdleFocus[i];
  const float Idle=1.f-.71f*Attention;
  constexpr float Hands[]={.45f,-1.04f,.24f,.94f};
  const float Torso=Hands[i]+.269f*LookSide+Idle*(1.872f*FMath::Sin(.811f*Clock)+.421f*FMath::Cos(1.23f*Clock));
  N.Shoulders=Ease(N.Shoulders,Torso,2.67f);
  float Target=FMath::Clamp(LookSide-N.Shoulders,-29.f,29.f)+Idle*(1.53f*FMath::Sin(.935f*Clock)+.956f*FMath::Sin(2.17f*Clock));
  N.Turn=Ease(N.Turn,Target,5.4f*Pace[i]);
  N.BlinkAge+=D;
  if(Elapsed>N.NextBlink){
   N.BlinkAge=0;N.Cycles++;
   N.NextBlink=Elapsed+(N.Cycles%7==4?.376f:3.62f+1.32f*FMath::Cos(6.23f*N.Phase+N.Cycles*3.73f));
  }
  const float Blink=N.BlinkAge>.205f?0.f:N.BlinkAge<.074f?FMath::SmoothStep(0.f,.074f,N.BlinkAge):1.f-FMath::SmoothStep(.079f,.205f,N.BlinkAge);
  const float Inhale=FMath::Sin(1.531f*Clock)+.152f*FMath::Sin(2.87f*Clock+N.Phase);
  float Nod=.8f*FMath::Sin(1.154f*Clock+.3f)+.53f*FMath::Cos(1.568f*Clock);
  if(Attention>.01f)Nod+=Attention*FMath::Clamp(float(FMath::RadiansToDegrees(FMath::Atan2((Offset.Z+.75)-A.Eye,FMath::Sqrt(D2)))), -6.5f,5.f);
  Nod+=Elsewhere*RestPitch[i];
  if(Dialogue==i){
   const float Seconds=FMath::Max(0.f,Elapsed-SpeechTime);
   Nod-=Incline[i]*(SpeechPage?.65f:1.f)*FMath::SmoothStep(.023f,.198f,Seconds)*(1.f-FMath::SmoothStep(.208f,.558f,Seconds));
  }
  N.Pitch=Ease(N.Pitch,Nod,5.73f);
  // With both feet planted, shift weight above the pelvis. The fingers and held book stay together.
  const float Sway=.699f*FMath::Sin(Clock*.79f)+.236f*FMath::Sin(Clock*1.281f);
  // The eyes lead a turn briefly and settle on the viewer before the head catches up.
  const float Fix=FMath::SmoothStep(.081f,.37f,N.BlinkAge);
  const float Rest=FMath::Sin(Clock*1.75f)+.518f*FMath::Sin(Clock*4.28f);
  const float WantEye=FMath::Clamp(.0127f*(LookSide-N.Shoulders-N.Turn)+Rest*.046f*Idle,-.176f,.176f);
  N.Glance=Ease(N.Glance,WantEye,13.4f);
  N.LidAim=Ease(N.LidAim,FMath::Clamp((Nod-N.Pitch)*.016f-.023f*Rest*Idle-.027f*(1-Fix),-.065f,.063f),8.f);
  if(!Company->PoseStudy){
   N.Mesh->SetCustomPrimitiveDataVector4(13,FVector4(FMath::DegreesToRadians(N.Shoulders),Sway,0.f,N.Glance));
   N.Mesh->SetCustomPrimitiveDataFloat(17,N.LidAim);
  }
  const auto HeadPose=Company->PoseStudy?FVector4(0.,0.,0.,0.):FVector4(FMath::DegreesToRadians(N.Turn),Blink,Inhale,FMath::DegreesToRadians(N.Pitch));
  N.Mesh->SetCustomPrimitiveDataVector4(0,HeadPose);
  if(N.Fringes){
   N.Fringes->SetCustomPrimitiveDataVector4(0,HeadPose);
   if(!Company->PoseStudy)N.Fringes->SetCustomPrimitiveDataVector4(13,FVector4(FMath::DegreesToRadians(N.Shoulders),Sway,0.f,N.Glance));
  }
 }
}
int AAstralWalker::StationAction(const FVector& Here,const FVector& Direction)
{
 const bool Kitchen=Here.X< -44.&&Here.X> -57.&&Here.Y< -3.&&Here.Y> -19.&&Here.Z<2.;
 if(!Kitchen&&Here.X> -85.&&Here.X<90.)return -1;
 for(int k=Kitchen?6:0;k<(Kitchen?9:6);++k){
  const auto& S=Spire::Devices[k];
  if(FMath::Abs(Here.Z-.90-S.Floor)>.39||FVector::DistSquared2D(Here,S.Focus)>S.Reach*S.Reach)continue;
  if(FVector::DotProduct((S.Focus-Here-FVector(0,0,.75)).GetSafeNormal(),Direction)<.772)continue;
  if((k==4||k==5)&&(!Company->Pointer||!Company->LockSlide))continue;
  Prompt=S.Action;
  if(k==6&&!Cooked&&!CarryBun&&!ServedBun&&Brioche)Prompt=TEXT("后厨  ·  启动烹饪魔法阵");
  if(k==5&&(StationChecks&32))Prompt=TEXT("校纹柜  ·  查看合拢的星纹");
  return 186+k;
 }
 if(Company->Bands[0]&&FMath::Abs(Here.Z-5.4)<.375&&FVector::DistSquared2D(Here,Spire::MoodFocus)<FMath::Square(Spire::MoodReach)
  &&FVector::DotProduct((Spire::MoodFocus-Here-FVector(0,0,.75)).GetSafeNormal(),Direction)>.873){
  static const TCHAR* Next[]={TEXT("心绪回廊  ·  带着好奇细看"),TEXT("心绪回廊  ·  鼓起勇气"),TEXT("心绪回廊  ·  静下心来")};
  Prompt=Next[RuneMood];return 195;
 }
 if(Here.Z>40.42&&Here.Z<41.27&&FVector::DistSquared2D(Here,FVector(-104.,-44.,0.))<6.86){
  Prompt=TEXT("祭坛  ·  查看课程要求");
  return 189;
 }
 return -1;
}
void AAstralWalker::UseStation(int Id)
{
 if(Id<186||Id>195||!Company)return;
 StationLast=Id;StationAt=Elapsed;
 if(Id!=191)StationChecks|=1<<(Id-186);
 if(Id==186)Say(TEXT("护腕内衬还带着余温。最外一道皮扣要留出一指，才能转腕收火。"));
 if(Id==187)Say(TEXT("铜针指在第三道刻线。两次火焰落点相同，第二次用的魔力少了一格。"));
 if(Id==188)Say(TEXT("两条轨迹在南端错开，恰好留出一人宽的通道。火线随后又合拢了。"));
 if(Id==189)Say(TEXT("净火试炼    仅限二年级实践课。请在导师带领下入场，旁观时勿触祭坛。"));
 if(Id==190)Say(TEXT("原纹的长笔指着正上方的蓝星。去东侧校纹柜，把拨片转到同一位置。"));
 if(Id>=192&&Id<=194&&(!Company->Halo||!Company->Needle))return;
 if(Id==192){
  if(!Cooked&&!CarryBun&&!ServedBun&&Brioche){Serve(26);Say(TEXT("阵纹亮起。一只圆面包正在膨起，稍后去餐厅传菜台取。"));}
  else if(Cooked)Say(Elapsed-BakeAt<3.4f?TEXT("面团正在发起，炉膛的火沿阵纹游向出菜口。"):TEXT("炉火已经收小。回餐厅传菜台，取走刚出炉的圆面包。"));
  else Say(TEXT("上一份餐点还没吃完。回到餐厅，把面包放在原来那只木盘里。"));
 }
 if(Id==193)Say(TEXT("炉膛分作两层。上层烤面包，下层用余温烘干迷迭香。"));
 if(Id==194)Say(BreadTaken?TEXT("糖和盐的砝码摆反了。难怪第一口这么甜。"):TEXT("糖罐边是盐的砝码。餐厅木盘里那只面包尝起来会是什么味道？"));
 if(Id==195){
  RuneMood=(RuneMood+1)%3;
  const TCHAR* Reading[]={TEXT("心绪平静下来，蓝光沿着笔画慢慢退回。"),TEXT("你想知道下一笔通往哪里。紫光沿着凹槽漫过转角。"),TEXT("你下定决心再试一次。笔锋转为琥珀色。")};
  Say(Reading[RuneMood]);
  UE_LOG(LogTemp,Display,TEXT("SPIRE enamel choice=%d at=%s"),RuneMood,*GetActorLocation().ToString());
 }
 if(Id==191){
  if(!(StationChecks&16))Say(TEXT("这张拓片少了一笔。先去刘玄希教授身后的原纹柜查证方向。"));
  else if(IndexStep==3)Say(TEXT("两道星纹已经接通。蓝星下方浮现出一道完整的长笔。"));
  else{
   ++IndexStep;
   if(IndexStep==3){StationChecks|=32;Say(TEXT("拨片扣住蓝星，断笔接通了。归档抽屉上的锁舌轻轻退开。"));}
   else Say(IndexStep==1?TEXT("长笔刚刚越过第一道刻线。再拨一格。"):TEXT("笔锋已经碰到星环。还差一格。"));
  }
 }
 UE_LOG(LogTemp,Display,TEXT("SPIRE instrument id=%d checks=%d notch=%d"),Id,StationChecks,IndexStep);
}
int AAstralWalker::FacultyAction(const FVector& Here)
{
 if(!Company||Practicum>=0||InLesson||Telescope||Moving||UnderTravel)return -1;
 if(Dialogue>=0)return 160+Dialogue;
 if(Company->Dragon){
  if(FMath::Abs(Here.Z-10.883)<.437&&FVector::Dist2D(Here,FVector(-46.349,-32.249,0.))<2.294){
   Prompt=TEXT("回火试验炉   /   观察铜样");return 180;
  }
  if(DragonScope||(FMath::Abs(Here.Z-18.083)<.49&&FVector::Dist2D(Here,FVector(-30.355,-30.359,0.))<2.486)){
   Prompt=DragonScope?TEXT("放下测角镜"):TEXT("测角镜   /   寻找龙首");return 181;
  }
 }
 if(int Pet=CompanionAction(Here);Pet>=0)return Pet;
 const FVector Fwd=Controller?Controller->GetControlRotation().Vector():GetActorForwardVector();
 if(int Instrument=StationAction(Here,Fwd);Instrument>=0)return Instrument;
 for(int i=0;i<4;i++){
  const auto& A=Spire::Staff[i];
  if(!Company->Faculty[i].Mesh)continue;
  const FVector Delta=A.Foot-Here;
  if(Delta.SizeSquared2D()>3.61||FMath::Abs(Delta.Z+.90)>.39)continue;
  if(FVector::DotProduct((Delta+FVector(0,0,A.Eye-.19-.75)).GetSafeNormal(),Fwd)<.717)continue;
  Prompt=FString::Printf(TEXT("与%s教授交谈"),A.Name);
  return 160+i;
 }
 return -1;
}
void AAstralWalker::EndConversation()
{
 if(Dialogue>=0){
  UE_LOG(LogTemp,Display,TEXT("SPIRE farewell speaker=%d stage=%d"),Dialogue,SpeechPage);
  Dialogue=-1;SpeechPage=0;
 }
}
void AAstralWalker::Speak(int Id)
{
 if(!Company||Id<160||Id>=164||!Company->Faculty[Id-160].Mesh)return;
 if(Dialogue<0){
  Dialogue=Id-160;SpeechPage=0;HiddenUI=false;NoticeEnd=0.f;
 }else if(SpeechPage==0){SpeechPage=1;}
 else {EndConversation();return;}
 SpeechTime=Elapsed;
 const auto& A=Spire::Staff[Dialogue];
 Speaker=FString::Printf(TEXT("%s    /    %s首席"),A.Name,A.House);
 Sentence=SpeechPage?A.Advice:A.Greeting;
 if(SpeechPage==1){
  FriendsSeen|=1<<Dialogue;
  constexpr int SeatOrder[]={0,2,1,3};
  const int Bit=1<<SeatOrder[Dialogue];
  const TCHAR* Signed[]={
   TEXT("巡检批注已经送回。遗址的外圈就足够了，别伸手去试那道封印。"),
   TEXT("那张批注上有一行我特意留了空。见到同样的刮痕，只记下来，不要补笔。"),
   TEXT("我的那份已经签了。在遗址听见第二声钟响，记得回头看看北门。"),
   TEXT("我的批注在会议簿里。下面的残留魔力会放大血脉反噬，身体不适就立刻回来。")};
  if(Chiefs&Bit)Sentence=Signed[Dialogue];
  else if(SentSeats&Bit)Sentence=TEXT("我收到你的巡检申请了。等四份批注都回到会议簿，再去北阶。");
  else if(Dialogue==1&&(StationChecks&32))Sentence=TEXT("蓝星接上了。记下你刚才拨过的三道刻线，下次抄录时从最后一道反推。");
  else if(Dialogue==0&&(StationChecks&8))Sentence=TEXT("看过塔顶的告示了？先把量室里的刻度练准，再谈净火的事。");
  else if(Dialogue==2&&Sites[4])Sentence=TEXT("看过沙漏了吗？下次别盯着落下的砂，看它在底下堆成的那道弧。");
  else if(Dialogue==3&&CheckedSpring)Sentence=TEXT("你在泉边察看过残留的痕迹了。留心叶子的背面，有些变化要到明早才看得见。");
  else if(Dialogue==3&&WishMade)Sentence=TEXT("硬币沉到底了？先别走，等水纹静下来，再到池边看一眼。");
  else if(Dialogue==1&&RuneMood==1)Sentence=TEXT("紫光绕过了拐角。顺着它去东边，看看校纹柜上哪一笔还没接通。");
  UE_LOG(LogTemp,Display,TEXT("SPIRE remark actor=%s signed=%d registry=%d"),A.Model,(Chiefs&Bit)!=0,Chiefs);
 }
 UE_LOG(LogTemp,Display,TEXT("SPIRE talk model=%s stage=%d distance=%.3f"),A.Model,SpeechPage,FVector::Dist2D(A.Foot,GetActorLocation()*.01));
}
bool AAstralWalker::AimProfessor(int Id,float DeltaTime)
{
 if(Id==195){
  const auto Delta=Spire::MoodFocus-GetActorLocation()*.01-FVector(0,0,.75);
  Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Delta.Rotation(),DeltaTime,8.f));
  return RunClock<.83f||(RunClock<2.17f&&Choice!=Id);
 }
 if(Id>=186&&Id<=194){
  const auto Delta=Spire::Devices[Id-186].Focus-GetActorLocation()*.01-FVector(0,0,.75);
  Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Delta.Rotation(),DeltaTime,8.f));
  return RunClock<.83f||(RunClock<2.17f&&Choice!=Id);
 }
 if(Id==184||Id==185){
  if(!Company)return false;
  auto Delta=Company->Bases[Id-183]+FVector(0,0,.293)-GetActorLocation()*.01-FVector(0,0,.75);
  Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Delta.Rotation(),DeltaTime,7.f));
  return RunClock<.73f||(RunClock<2.27f&&Choice!=Id);
 }
 if(Id<160||Id>=180)return false;
 auto& Person=Spire::Staff[(Id-160)%4];
 auto Delta=Person.Foot+FVector(0,0,Person.Eye)-GetActorLocation()*.01-FVector(0,0,.75);
 Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(),Delta.Rotation(),DeltaTime,7.f));
 return RunClock<.75f||(RunClock<2.4f&&Choice!=160+(Id-160)%4);
}
bool AAstralWalker::CheckProfessor(int Id)
{
 const int CastMember=(Id-160)%4,Page=(Id-160)/4;
 if(Choice!=160+CastMember)return false;
 if(TestTap!=2)return false;
 if(Page==4||Page==2)return Dialogue<0;
 return Dialogue==CastMember&&SpeechPage==(Page==1?1:0)&&!Sentence.IsEmpty();
}

void AAstralWalker::LoadCompanions()
{
 if(!Company||FParse::Param(FCommandLine::Get(),TEXT("NoCompanions")))return;
 static const TCHAR* Keys[]={TEXT("Meowbeth"),TEXT("Nono"),TEXT("Six")};
 TArray<FString> Rows;
 if(!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectContentDir()/TEXT("WalkData/residents.txt")))||Rows.Num()!=3)return;
 for(int i=0;i<3;++i){
  TArray<FString> Terms;
  if(Rows[i].ParseIntoArrayWS(Terms)!=10)continue;
  float R[10]={};for(int j=0;j<10;j++)R[j]=FCString::Atof(*Terms[j]);
  auto& Part=Company->Pets[i];
  Company->Bases[i]=FVector(R[0],R[1],R[2]);Company->Yaws[i]=R[3];
  Part.Mesh=Spire::Load(Campus,Keys[i],Company->Bases[i],R[3],3400.f);
  if(!Part.Mesh)continue;
  Part.Mesh->SetCustomPrimitiveDataVector4(4,FVector4(R[6],R[4],R[5],R[7]));
  Part.Mesh->SetCustomPrimitiveDataVector4(8,FVector4(R[8],R[9],0,0));
  Part.Phase=1.38f*i;Part.NextBlink=1.974f+2.13f*i;
  if(!i){
   ModernDirector=true;
   for(auto& Piece:Director)if(Piece)Piece->SetVisibility(false);
  }
 }
}
bool AAstralWalker::PetVisible(int Slot) const
{
 if(Slot<0||Slot>2)return false;
 if(Company&&Company->Pets[Slot].Mesh)return Company->Pets[Slot].Mesh->IsVisible();
 return Slot==0&&Director.IsValidIndex(0)&&Director[0]&&Director[0]->IsVisible();
}
int AAstralWalker::CompanionAction(const FVector& Here)
{
 if(!Company||Here.Z<.4||Here.Z>1.35||Here.Y> -10.45||Here.X<34.6||Here.X>39.)return -1;
 const FVector Aim=Controller?Controller->GetControlRotation().Vector():GetActorForwardVector();
 int Best=-1;
 double Score=.798;
 for(int i=1;i<=2;++i){
  if(!Status[i]||!PetVisible(i))continue;
  auto Delta=Company->Bases[i]+FVector(0,0,.28)-Here-FVector(0,0,.75);
  const double Gap=Delta.Size2D();
  if(Gap>2.16)continue;
  double Look=FVector::DotProduct(Delta.GetSafeNormal(),Aim)-.054*Gap;
  if(Look>Score){Score=Look;Best=i;}
 }
 if(Best<0)return -1;
 Prompt=Best==1?TEXT("向闹闹打招呼"):TEXT("让六七陪一会儿");
 return 183+Best;
}
void AAstralWalker::GreetPet(int Id)
{
 if(Id!=184&&Id!=185)return;
 const int Slot=Id-183;
 if(!Status[Slot]||!PetVisible(Slot))return;
 GreetedAt[Slot]=Elapsed;LastPet=Slot;FriendsSeen|=1<<(Slot+3);
 Say(Slot==1?TEXT("闹闹眯起金色的眼睛，木牌边绕过一点蓝光。"):TEXT("六七把脸转向你。星坠晃了两下，慢慢停稳了。"));
 UE_LOG(LogTemp,Display,TEXT("SPIRE pet=%d visible=%d"),Slot,int(PetVisible(Slot)));
}
void AAstralWalker::UpdateCompanions(float D)
{
 if(!Company)return;
 for(int i=0;i<3;++i){
  auto& N=Company->Pets[i];if(!N.Mesh)continue;
  if(N.Mesh->IsVisible()!=Status[i])N.Mesh->SetVisibility(Status[i]);
  if(!Status[i])continue;
  const FVector Delta=GetActorLocation()*.01+FVector(0,0,.75)-Company->Bases[i]-FVector(0,0,.308);
  if(Delta.SizeSquared()>12.*12.||FMath::Abs(Delta.Z)>3.1)continue;
  const float Clock=Elapsed+N.Phase;
  float Attention=FMath::Clamp(1.78f-.455f*float(Delta.Size2D()),0.f,1.f);
  float Want=FMath::Clamp(FMath::FindDeltaAngleDegrees(Company->Yaws[i],float(Delta.Rotation().Yaw)),-26.f,26.f);
  float Reception=FMath::Clamp(1.f-.33f*(Elapsed-GreetedAt[i]),0.f,1.f);
  N.Turn=FMath::FInterpTo(N.Turn,Want*Attention+2.52f*FMath::Sin(Clock*1.77f),D,4.14f);
  float Angle=i?N.Turn:CatAz;
  float Lift=i?(FMath::Clamp(float(Delta.Rotation().Pitch)*.858f,-10.f,32.5f)*Attention+2.17f*FMath::Sin(Clock*1.141f)):CatEl;
  N.Pitch=FMath::FInterpTo(N.Pitch,Lift,D,5.4f);Lift=N.Pitch;
  N.BlinkAge+=D;
  if(Elapsed>N.NextBlink){
   N.BlinkAge=0.f;N.NextBlink=Elapsed+4.78f+1.508f*FMath::Sin(3.45f*N.Cycles+N.Phase);N.Cycles++;
  }
  float Shut=N.BlinkAge>.41f?0.f:FMath::SmoothStep(0.f,.138f,N.BlinkAge)*(1-FMath::SmoothStep(.179f,.41f,N.BlinkAge));
  if(i==0&&Touches>0&&Touches<4)Shut=FMath::Max(Shut,1.f-FMath::SmoothStep(.25f,.79f, FMath::Abs(Elapsed-StrokeAt-.69f)));
  if(i==1)Shut=FMath::Max(Shut,Reception*.831f);
  float Tail=(.128f+.137f*Reception)*FMath::Sin(1.84f*Clock+.51f*FMath::Sin(1.8f*Clock));
  if(i==0&&Touches>=3)Tail+=.244f*FMath::Sin(6.45f*Elapsed);
  if(Company->PoseStudy){Angle=0;Lift=0;Shut=0;Tail=0;}
  N.Mesh->SetCustomPrimitiveDataVector4(0,FVector4(FMath::DegreesToRadians(Angle),Shut,.393f*FMath::Sin(Clock*3.121f),FMath::DegreesToRadians(Lift)));
  N.Mesh->SetCustomPrimitiveDataFloat(10,Tail);
  const float Velocity=FMath::Clamp(FRotator::NormalizeAxis(Angle-N.PreviousYaw)/FMath::Max(D,.002f),-93.f,93.f);
  N.ChainDrag=FMath::FInterpTo(N.ChainDrag,Velocity*.0106f,D,6.914f);
  N.PreviousYaw=Angle;
  const float Age=FMath::Min(8.f,Elapsed-GreetedAt[i]);
  const float Pendulum=.208f*FMath::Exp(-1.332f*Age)*FMath::Sin(13.457f*Age)+.039f*N.ChainDrag;
  const float Trail=Age<1.63f?Age*.986f-.281f:2.f;
  const FVector4 Fitting=Company->PoseStudy?FVector4(0.,0.,0.,2.):FVector4(N.ChainDrag,FMath::Sin(Pendulum),FMath::Cos(Pendulum)-1.f,Trail);
  N.Mesh->SetCustomPrimitiveDataVector4(18,Fitting);
 }
}
