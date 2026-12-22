#include "WatchDawnFile.h"

#include "Dawn.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/Archive.h"

namespace WatchDawnDisk
{
    namespace Codec=Watch::Dawn;

    struct FLocation
    {
        FString Directory;
        bool bProbe=false;
    };

    static FLocation Resolve()
    {
        if(IsRunningCommandlet() || IsRunningDedicatedServer()) return {};
        const TCHAR* Args=FCommandLine::Get();
        const FString Line=Args;
        if(FParse::Param(Args,TEXT("nullrhi")) || FParse::Param(Args,TEXT("WatchRoomProbe"))) return {};
        if(Line.Contains(TEXT("-WatchDawn")))
        {
#if WITH_DEV_AUTOMATION_TESTS
            const bool bWrite=FParse::Param(Args,TEXT("WatchDawnWrite"));
            const bool bRead=FParse::Param(Args,TEXT("WatchDawnRead"));
            FString Id;
            if(bRead==bWrite || !FApp::IsUnattended() ||
               !FParse::Param(Args,TEXT("WatchTitle")) || !FParse::Param(Args,TEXT("NoSteam")) ||
               !FParse::Param(Args,TEXT("RenderOffScreen")) ||
               !FParse::Value(Args,TEXT("WatchDawnRun="),Id) || Id.IsEmpty() || Id.Len()>48) return {};
            for(TCHAR Ch:Id)
                if(!(Ch>='a' && Ch<='z') && !(Ch>='A' && Ch<='Z') && !(Ch>='0' && Ch<='9') && Ch!='-')
                    return {};
            return {FPaths::ProjectSavedDir()/TEXT("Checks/DawnProbe")/Id,true};
#else
            return {};
#endif
        }
        // A malformed test command must never fall through to a real account.
        if(FApp::IsUnattended() || Line.Contains(TEXT("ExecCmds=")) || FParse::Param(Args,TEXT("RenderOffScreen")) ||
           FParse::Param(Args,TEXT("unattended"))) return {};
        TArray<FString> Tokens,Switches;
        FCommandLine::Parse(Args,Tokens,Switches);
        for(const FString& Option:Switches)
            if(Option.StartsWith(TEXT("Watch")) && !Option.Equals(TEXT("WatchTitle"),ESearchCase::IgnoreCase))
                return {};
        return {FPaths::ProjectSavedDir()/TEXT("SaveGames/Lastwatch"),false};
    }

    static const FLocation& Location()
    {
        static const FLocation Result=Resolve();
        return Result;
    }

    static FString Path(const FString& Folder,int32 Index)
    {
        return Folder/(Index==0 ? TEXT("Dawn-v1-A.sav") : TEXT("Dawn-v1-B.sav"));
    }

    static Codec::Slot Read(const FString& Name,Watch::Match& Game)
    {
        auto& Files=IFileManager::Get();
        if(!Files.FileExists(*Name))
            return {Files.DirectoryExists(*Name) ? Codec::Status::Unreadable : Codec::Status::Missing,0};
        TUniquePtr<FArchive> Reader(Files.CreateFileReader(*Name));
        if(!Reader) return {Codec::Status::Unreadable,0};
        const int64 Size=Reader->TotalSize();
        if(Size<0 || Size>int64(Codec::MaxBytes)) return {Codec::Status::Unreadable,0};
        uint8 Bytes[Codec::MaxBytes]{};
        if(Size>0) Reader->Serialize(Bytes,Size);
        if(!Reader->Close() || Reader->IsError()) return {Codec::Status::Unreadable,0};
        return Codec::decode(Bytes,std::size_t(Size),Game);
    }

    struct FPair
    {
        Watch::Match Games[2];
        Codec::Slot Slots[2];
        Codec::Selection Pick;

        explicit FPair(const FString& Folder)
        {
            for(int32 Index=0;Index<2;++Index) Slots[Index]=Read(Path(Folder,Index),Games[Index]);
            Pick=Codec::select(Slots[0],Slots[1]);
        }

        FWatchDawnInfo Info() const
        {
            FWatchDawnInfo Result;
            Result.bBackup=Pick.backup;
            Result.bBlocked=Pick.save<0;
            Result.bAvailable=Pick.load>=0;
            if(Result.bAvailable)
            {
                const auto& Game=Games[Pick.load];
                Result.bFinishedMercy=Game.canDepart();
                Result.bEpilogue=Game.epilogue;
                Result.WorldDay=Game.worldDay();
                Result.Seed=Game.seed;
                Result.HomeSeed=Game.homeSeed;
            }
            if(Result.bBlocked)
                Result.Message=TEXT("Unrecognized or unreadable dawn. Saving paused.");
            else if(Result.bBackup)
                Result.Message=TEXT("One dawn was damaged. The other is ready.");
            else if(!Result.bAvailable && (Slots[0].state!=Codec::Status::Missing || Slots[1].state!=Codec::Status::Missing))
                Result.Message=TEXT("Damaged dawn. No backup survived.");
            return Result;
        }
    };

    static bool Write(const FString& Folder,const Watch::Match& Game,FString& Message)
    {
        const FPair Current(Folder);
        if(Current.Pick.save<0)
        {
            Message=Current.Info().Message;
            return false;
        }
        const auto Bytes=Codec::encode(Game,Current.Pick.next);
        if(Bytes.empty())
        {
            Message=TEXT("Dawn unavailable. Previous progress unchanged.");
            return false;
        }
        const FString Target=Path(Folder,Current.Pick.save);
        auto& Files=IFileManager::Get();
        if(Files.MakeDirectory(*Folder,true) &&
           FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Bytes.data(),int64(Bytes.size())),*Target))
        {
            Watch::Match Verify;
            const auto Slot=Read(Target,Verify);
            if(Slot.state==Codec::Status::Ready && Slot.generation==Current.Pick.next &&
               Codec::encode(Verify,Slot.generation)==Bytes)
            {
                Message=Game.canDepart() ? TEXT("Mercy saved. Continue to take the road.") :
                    FString::Printf(TEXT("Day %d saved at dawn."),Game.worldDay());
                return true;
            }
        }
        Message=TEXT("Could not save dawn. Check free space and write access.");
        return false;
    }
}

bool FWatchDawnFile::Enabled()
{
    return !WatchDawnDisk::Location().Directory.IsEmpty();
}

FWatchDawnInfo FWatchDawnFile::Inspect()
{
    if(!Enabled()) return {};
    return WatchDawnDisk::FPair(WatchDawnDisk::Location().Directory).Info();
}

bool FWatchDawnFile::Save(const Watch::Match& Game,FString& Message)
{
    if(!Enabled()) { Message=TEXT("Dawn saves unavailable."); return false; }
    return WatchDawnDisk::Write(WatchDawnDisk::Location().Directory,Game,Message);
}

bool FWatchDawnFile::Load(Watch::Match& Game,FString& Message)
{
    if(!Enabled()) { Message=TEXT("Dawn saves unavailable."); return false; }
    const WatchDawnDisk::FPair Current(WatchDawnDisk::Location().Directory);
    const auto Info=Current.Info();
    if(!Info.bAvailable)
    {
        Message=Info.Message.IsEmpty() ? TEXT("No dawn has been saved yet.") : Info.Message;
        return false;
    }
    Game=Current.Games[Current.Pick.load];
    Message=Info.Message.IsEmpty() ? TEXT("Back at the beacon.") : Info.Message;
    return true;
}

#if WITH_DEV_AUTOMATION_TESTS
bool FWatchDawnFile::IsProbe()
{
    return WatchDawnDisk::Location().bProbe;
}

bool FWatchDawnFile::CheckIsolatedSlots(FString& Error)
{
    // This path is independent of Location(), even in an interactive editor.
    using namespace WatchDawnDisk;
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Checks/DawnSlotTests")/FGuid::NewGuid().ToString(EGuidFormats::Digits);
    Watch::Match First;
    First.setValley(3489);
    First.join(0);
    First.day=2;
    const auto Expect=[&](bool Value,const TCHAR* Why)
    {
        if(!Value) Error=Why;
        return Value;
    };
    FString Message;
    if(!Expect(Write(Folder,First,Message),TEXT("Initial write failed"))) return false;
    Watch::Match Second=First;
    Second.day=3;
    Second.wood+=5;
    if(!Expect(Write(Folder,Second,Message) && FPair(Folder).Info().WorldDay==3,
        TEXT("A verified newer dawn should win"))) return false;

    const FString Newer=Path(Folder,1);
    auto Short=Codec::encode(Second,2);
    if(!Expect(Short.size()>8,TEXT("Missing valid test payload"))) return false;
    if(!Expect(FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Short.data(),8),*Newer),
        TEXT("Failed to simulate interrupted write"))) return false;
    const auto Backup=FPair(Folder).Info();
    if(!Expect(Backup.bAvailable && Backup.bBackup && !Backup.bBlocked && Backup.WorldDay==2 &&
        Write(Folder,Second,Message),TEXT("Surviving dawn should be safe to resume and replace damaged sibling"))) return false;
    Short[4]=99;
    if(!Expect(FFileHelper::SaveArrayToFile(TArrayView64<const uint8>(Short.data(),int64(Short.size())),*Newer),
        TEXT("Failed to simulate future version"))) return false;
    const auto Future=FPair(Folder).Info();
    TArray<uint8> Verify;
    if(!Expect(Future.bBlocked && Future.bAvailable && Future.WorldDay==2 && !Write(Folder,Second,Message) &&
        FFileHelper::LoadFileToArray(Verify,*Newer) && Verify.Num()==int32(Short.size()) &&
        FMemory::Memcmp(Verify.GetData(),Short.data(),Short.size())==0 && FPair(Folder).Info().WorldDay==2,
        TEXT("Unknown version must protect both slots from writes"))) return false;
    Error.Reset();
    return true;
}
#endif
