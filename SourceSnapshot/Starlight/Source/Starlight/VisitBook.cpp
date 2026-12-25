// The local book is a collection, independent of access rights, quest state and world position.
// A small append-only set of snapshots allows recovery from an interrupted last write.
#include "AstralMode.h"
#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"

struct FSpireBook
{
 TFuture<bool> Work;
 uint32 Queued=0;
 float Retry=-1.f;
};
namespace LocalVisit
{
 static FString Shelf(){return FPaths::ProjectSavedDir()/TEXT("TravelBook/Spire141");}
 struct FLeaf
 {
  uint32 Collection=0x53545052;
  uint32 Format=1;
  uint32 Marks=0;
  uint32 Check=0;
 };
 static_assert(sizeof(FLeaf)==16);
 static bool Read(const FString& Path,uint32& Out)
 {
  if(IFileManager::Get().FileSize(*Path)!=sizeof(FLeaf))return false;
  TArray<uint8> Data;
  if(!FFileHelper::LoadFileToArray(Data,*Path)||Data.Num()!=sizeof(FLeaf))return false;
  FLeaf S;
  FMemory::Memcpy(&S,Data.GetData(),sizeof(S));
  if(S.Collection!=0x53545052||S.Format!=1||S.Marks==0||S.Check!=FCrc::MemCrc32(&S,12))return false;
  Out=S.Marks;return true;
 }
 static bool Store(uint32 Mask)
 {
  FLeaf S;S.Marks=Mask;S.Check=FCrc::MemCrc32(&S,12);
  if(!IFileManager::Get().MakeDirectory(*Shelf(),true)&&!IFileManager::Get().DirectoryExists(*Shelf()))return false;
  const FString Path=Shelf()/(FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".stamps"));
  TArray<uint8> Buffer;
  Buffer.Append(reinterpret_cast<const uint8*>(&S),sizeof(S));
  uint32 Verify=0;
  return FFileHelper::SaveArrayToFile(Buffer,*Path,&IFileManager::Get(),FILEWRITE_NoReplaceExisting)
       && Read(Path,Verify)&&Mask==Verify;
 }
}
uint32 AAstralWalker::CurrentMarks()const
{
 const bool Earned[]={Notes[5],Tuned,SeenMeals,MatchedWard,Sites[0],Sites[1],Solved[0],Sites[6],
  Sites[2],InkDone,Solved[1],Sites[7],Solved[2],Sites[3],Sites[8],Sites[4],WishMade,Solved[3],RoseHeard&&BedRead,Sites[5],
  (FriendsSeen&1)!=0,(FriendsSeen&2)!=0,(FriendsSeen&4)!=0,(FriendsSeen&8)!=0,Touches>0,(FriendsSeen&16)!=0,(FriendsSeen&32)!=0,
  TemperedAt>=0.f,(FriendsSeen&64)!=0,(StationChecks&15)==15,(StationChecks&32)!=0,(StationChecks&448)==448&&TastedBun};
 static_assert(UE_ARRAY_COUNT(Earned)==32);
 uint32 Mask=0;
 for(int k=0;k<32;k++)if(Earned[k])Mask|=(1u<<k);
 return Mask;
}
void AAstralWalker::OpenVisitBook()
{
 const bool Diagnostic=FParse::Param(FCommandLine::Get(),TEXT("JournalProbe"));
 if(!Diagnostic&&(FieldViews||Shots||Checks||Tour||TestKeys||Audit||WestTest||UpperTest||GardenTest))return;
 Book=MakeShared<FSpireBook>();
 TArray<FString> Leaves;
 IFileManager::Get().FindFiles(Leaves,*(LocalVisit::Shelf()/TEXT("*.stamps")),true,false);
 int Invalid=0;
 for(const auto& Name:Leaves){
  uint32 Entry=0;
  if(LocalVisit::Read(LocalVisit::Shelf()/Name,Entry))SavedMarks|=Entry;
  else ++Invalid;
 }
 BookRecovered=Invalid>0;
 UE_LOG(LogTemp,Display,TEXT("VISIT read valid=%d invalid=%d marks=%08x rights=%d%d%d chiefs=%d"),
        Leaves.Num()-Invalid,Invalid,SavedMarks,int(Permit),int(PawPermit),int(JointOpening),Chiefs);
}
void AAstralWalker::WriteVisitBook(bool Closing)
{
 if(!Book)return;
 if(Book->Work.IsValid()){
  if(!Closing&&!Book->Work.IsReady())return;
  BookFailed=!Book->Work.Get();
  Book->Work=TFuture<bool>();
  if(!BookFailed)SavedMarks|=Book->Queued;
  else Book->Retry=Elapsed+20.f;
  UE_LOG(LogTemp,Display,TEXT("VISIT stored ok=%d marks=%08x"),int(!BookFailed),SavedMarks);
 }
 const uint32 Desired=CurrentMarks()|SavedMarks;
 if(SavedMarks==Desired||(!Closing&&Elapsed<Book->Retry))return;
 if(Closing){
  BookFailed=!LocalVisit::Store(Desired);
  if(!BookFailed)SavedMarks=Desired;
  UE_LOG(LogTemp,Display,TEXT("VISIT close ok=%d marks=%08x"),int(!BookFailed),SavedMarks);
 }else{
  Book->Queued=Desired;
  Book->Work=Async(EAsyncExecution::ThreadPool,[Desired](){return LocalVisit::Store(Desired);});
 }
}
