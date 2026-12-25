#include "AcademyWorkshop.h"
#if WITH_EDITOR
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMeshSourceData.h"
#include "RawMesh.h"
#include "Materials/MaterialInterface.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "StaticMeshCompiler.h"
#endif
AActor* UAcademyWorkshop::PlaceAssembly(UWorld* World,UStaticMesh* Mesh)
{
#if WITH_EDITOR
 if(!World||!Mesh)return nullptr;
 auto* Part=World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(),FVector::ZeroVector,FRotator::ZeroRotator);
 if(Part){
  Part->GetStaticMeshComponent()->SetStaticMesh(Mesh);
  Part->SetActorEnableCollision(false);
  Part->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->Tags.AddUnique(TEXT("GalleryAssembly"));
 }
 return Part;
#else
 return nullptr;
#endif
}
bool UAcademyWorkshop::ImportSection(const FString& Section)
{
#if WITH_EDITOR
 struct FTriData { FVector3f V[3]; uint8 R,G,B,K; };
 static_assert(sizeof(FTriData)==40);
 TArray<uint8> Data;
 if(!FFileHelper::LoadFileToArray(Data, *(FPaths::ProjectDir()/TEXT("Art/Meshes")/(Section+TEXT(".raw")))) || Data.Num()%40!=0 || !Data.Num())return false;
 const FString ObjectName=TEXT("SM_")+Section, Path=TEXT("/Game/Academy/")+ObjectName;
 const FString File=FPackageName::LongPackageNameToFilename(Path,FPackageName::GetAssetPackageExtension());
 UPackage* Pkg=CreatePackage(*Path);
 Pkg->FullyLoad();
 UStaticMesh* S=NewObject<UStaticMesh>(Pkg,*ObjectName,RF_Public|RF_Standalone);
 const bool Wick=Section.StartsWith(TEXT("SpLampGas"));
 const TCHAR* Kinds[]={Section.StartsWith(TEXT("Meow"))?TEXT("Fleece"):TEXT("Stone"),TEXT("Marble"),TEXT("Wood"),TEXT("Metal"),TEXT("Velvet"),Wick?TEXT("Studio_lantern"):Section.StartsWith(TEXT("FireTip_"))?TEXT("Hearth"):TEXT("Light"),Section.StartsWith(TEXT("SpLampPane"))?TEXT("Studio_glass"):TEXT("Pane"),TEXT("Sky"),TEXT("Ashlar"),TEXT("Bronze"),TEXT("Spring"),TEXT("Thatch"),TEXT("Flag"),TEXT("Courses")};
 const float Scale[]={2,3,1.5f,.7f,.6f,1,1,1,1.65f,1.06f,2.75f,2.24f,2.48f,2.64f};
 // Retain weathering at the angular resolution of distant alpine slopes.
 const bool bDistantRock=Section.StartsWith(TEXT("AlpineRelief_Valley"))||Section.StartsWith(TEXT("AlpineRelief_Crest"));
 int32 Group[14]={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
 FRawMesh Raw;
 TMap<FVector3f,uint32> Verts;
 for(int32 at=0;at<Data.Num();at+=40)
 {
  const FTriData& T=*reinterpret_cast<const FTriData*>(Data.GetData()+at);
  const int32 K=T.K;
  if(K>13)return false;
  if(Group[K]<0)
  {
   const FString MatPath=FString::Printf(TEXT("/Game/Academy/M_%s.M_%s"),Kinds[K],Kinds[K]);
   UMaterialInterface* M=LoadObject<UMaterialInterface>(nullptr,*MatPath);
   if(!M)return false;
   Group[K]=S->GetStaticMaterials().Add(FStaticMaterial(M,FName(Kinds[K]),FName(Kinds[K])));
  }
  const FVector3f N=FVector3f::CrossProduct(T.V[1]-T.V[0],T.V[2]-T.V[0]).GetSafeNormal(1e-19f);
  if(N.IsNearlyZero())continue;
  Raw.FaceMaterialIndices.Add(Group[K]);
  Raw.FaceSmoothingMasks.Add(0);
  for(int j=2;j>=0;--j)
  {
   const FVector3f V=T.V[j];
   const uint32* Index=Verts.Find(V);
   if(Index)Raw.WedgeIndices.Add(*Index);
   else {uint32 I=Raw.VertexPositions.Add(V*100.f);Verts.Add(V,I);Raw.WedgeIndices.Add(I);}
   Raw.WedgeTangentZ.Add(N);
   FVector2f UV;
   if(Wick){
    // R is the index of the upper ring of a flame segment, G the phase of this burner.
    if(T.B>3 || T.R<1 || T.R>9)return false;
    const FColor Tints[]={FColor(234,151,58),FColor(115,192,234),FColor(188,155,234),FColor(117,218,167)};
    const float Top=FMath::Max3(T.V[0].Z,T.V[1].Z,T.V[2].Z);
    UV={(float(T.R)-(V.Z<Top-1.e-4f?1.f:0.f))/9.f,T.G*(6.2831853f/255.f)};
    Raw.WedgeColors.Add(FLinearColor::FromSRGBColor(Tints[T.B]).ToFColor(false));
   }
   else {
    Raw.WedgeColors.Add(FLinearColor::FromSRGBColor(FColor(T.R,T.G,T.B,255)).ToFColor(false));
    if(K==7){
    FVector3f D=V.GetSafeNormal();
    float A=FMath::Acos(FMath::Clamp(D.Z,-1.f,1.f))/(3.6f*FMath::Max(1.e-6f,FMath::Sqrt(D.X*D.X+D.Y*D.Y)));
    UV={.5f+A*D.X,.5f+A*D.Y};
   }
   else if(FMath::Abs(N.Z)>.66f)UV={V.X,V.Y};
   else if(FMath::Abs(N.X)>FMath::Abs(N.Y))UV={V.Y,-V.Z};
   else UV={V.X,-V.Z};
   }
   Raw.WedgeTexCoords[0].Add(UV/((bDistantRock&&K==0)?9.25f:Scale[K]));
  }
 }
 // Smooth contiguous carved surfaces without rounding edges across a hard crease or inlay.
 const bool Relief=Section.StartsWith(TEXT("MoonStudy"))||Section.StartsWith(TEXT("SpLampPane"))||Section.StartsWith(TEXT("SpLampMetal"))||Section.StartsWith(TEXT("CanopyLeaf"))||Section.StartsWith(TEXT("SpTopiary"))||Section.StartsWith(TEXT("AlpineRelief"))||Section.StartsWith(TEXT("Meow"));
 if(Relief||Section.StartsWith(TEXT("North"))||Section.StartsWith(TEXT("Crypt"))||Section.StartsWith(TEXT("Hearth"))||Section.StartsWith(TEXT("Mist"))||Section.StartsWith(TEXT("Sanctum"))||Section.StartsWith(TEXT("HortusStone"))||Section.StartsWith(TEXT("GateCats"))||Section.StartsWith(TEXT("Terrace"))||Section.StartsWith(TEXT("Zodiac"))||Section.StartsWith(TEXT("StairCraft"))||Section.StartsWith(TEXT("Masonry"))){
  TArray<TArray<int32>> Fans;
  Fans.SetNum(Raw.VertexPositions.Num());
  for(int i=0;i<Raw.WedgeIndices.Num();i++)Fans[Raw.WedgeIndices[i]].Add(i);
  const auto Source=Raw.WedgeTangentZ;
  const auto Colors=Raw.WedgeColors;
  for(const auto& Fan:Fans)for(int i:Fan){
   FVector3f Sum=Source[i];
   FLinearColor Mix(0,0,0,0);
   int32 Count=0;
   for(int j:Fan)if((Relief||Colors[i]==Colors[j])&&FVector3f::DotProduct(Source[i],Source[j])>(Relief?.60f:.84f)){
    if(i!=j)Sum+=Source[j];
    if(Relief){Mix+=Colors[j].ReinterpretAsLinear();++Count;}
   }
   if(Relief&&Count>0)Raw.WedgeColors[i]=(Mix/float(Count)).ToFColor(false);
   Raw.WedgeTangentZ[i]=Sum.GetSafeNormal();
  }
 }
 if(!Raw.IsValid())return false;
 FStaticMeshSourceModel& Src=S->AddSourceModel();
 Src.BuildSettings.bRecomputeNormals=false;
 Src.BuildSettings.bRecomputeTangents=true;
 Src.BuildSettings.bUseMikkTSpace=false;
 Src.BuildSettings.bGenerateLightmapUVs=false;
 Src.BuildSettings.bUseFullPrecisionUVs=true;
 Src.BuildSettings.bRemoveDegenerates=true;
 Src.BuildSettings.bGenerateDistanceFieldAsIfTwoSided=true;
 const bool bNanite=!Wick && !Section.StartsWith(TEXT("UnderMotion")) && !Section.StartsWith(TEXT("Meow")) && Group[6]<0 && Group[7]<0 && Group[10]<0 && Raw.FaceMaterialIndices.Num()>3000 && !Section.StartsWith(TEXT("Door")) && !Section.StartsWith(TEXT("Night"));
 S->GetNaniteSettings().bEnabled=bNanite;
 Src.SaveRawMesh(Raw);
 S->SetLightingGuid();
 S->Build(true);
 FStaticMeshCompilingManager::Get().FinishCompilation({S});
 FAssetRegistryModule::AssetCreated(S);
 Pkg->MarkPackageDirty();
 FSavePackageArgs SaveArgs;
 SaveArgs.TopLevelFlags=RF_Public|RF_Standalone;
 UE_LOG(LogTemp,Display,TEXT("WORKSHOP %s : %d faces, %d vertices, Nanite=%d"),*Section,Raw.FaceMaterialIndices.Num(),Verts.Num(),int(bNanite));
 return UPackage::SavePackage(Pkg,S,*File,SaveArgs);
#else
 return false;
#endif
}
