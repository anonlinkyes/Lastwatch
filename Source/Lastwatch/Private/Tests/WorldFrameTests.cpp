#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "../../WatchState.h"
#include "../../WatchPacket.h"
#include "Misc/AutomationTest.h"
#include "Serialization/BitReader.h"
#include "Serialization/BitWriter.h"
#include "Serialization/MemoryReader.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchAtomicFrameTest,"Lastwatch.Gameplay.WorldFrame",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWatchAtomicFrameTest::RunTest(const FString&)
{
    bool OK=true;
    auto Receive=[&](FWatchWorldFrame& Next,FWatchWorldFrame& Seen,bool bDeliver)
    {
        FBitWriter Writer(Watch::Packet::MaxBytes*8+32,false);
        // Deliberately start at a non-byte-aligned property offset.
        Writer.WriteBit(1);
        bool bSuccess=false;
        const bool Mapped=Next.NetSerialize(Writer,nullptr,bSuccess);
        if(!bSuccess || !Mapped || Writer.IsError() || Writer.GetNumBits()>Next.Bytes.Num()*8+12) return false;
        if(!bDeliver) return true;
        FBitReader Reader(Writer.GetData(),Writer.GetNumBits());
        if(!Reader.ReadBit()) return false;
        bSuccess=false;
        return Seen.NetSerialize(Reader,nullptr,bSuccess) && bSuccess && !Reader.IsError() &&
            Reader.GetBitsLeft()==0 && Seen==Next;
    };

    FWatchWorldFrame Seen,Next;
    Watch::Match Server,Client;
    Server.begin(1048,false);
    for(int32 I=0;I<Watch::PlayerCount;++I) if(!Server.players[I].active) Server.join(I);
    // Shrink and regrow in the middle with deliberately different data in
    // the slot after the vacancy. Skip alternating states, as packet loss can.
    for(int32 Step=0;Step<18;++Step)
    {
        if(Step%3==1) Server.leave(1);
        if(Step%3==2) OK &= Server.join(1);
        Server.players[2].x=2.f+float(Step)*.5f;
        Server.players[2].shots=Step;
        Server.clock=Step+.5f;
        const auto Data=Watch::encode(Server);
        if(Data.empty()) return TestTrue(TEXT("Source simulation must encode"),false);
        Next.Bytes.Reset();
        Next.Bytes.Append(Data.data(),int32(Data.size()));
        const bool bArrive=Step%5!=1;
        OK &= Receive(Next,Seen,bArrive);
        if(!bArrive) continue;
        OK &= Watch::decode(Seen.Bytes.GetData(),Seen.Bytes.Num(),Client);
        OK &= Client.count()==Server.count() && Client.players[1].active==Server.players[1].active &&
            Client.players[2].shots==Step && Client.players[2].x==Server.players[2].x;
    }
    TestTrue(TEXT("Joined state arrives intact despite lost shrink and regrowth frames"),OK);
    Next.Bytes.SetNumUninitialized(Watch::Packet::MaxBytes);
    for(int32 I=0;I<Next.Bytes.Num();++I) Next.Bytes[I]=uint8(I*17);
    TestTrue(TEXT("Full byte budget and offset"),Receive(Next,Seen,true));
    Next.Bytes.Add(7);
    FBitWriter Over(Watch::Packet::MaxBytes*8+64,false);
    bool bSuccess=true;
    Next.NetSerialize(Over,nullptr,bSuccess);
    TestTrue(TEXT("Local oversize frame never leaves the writer"),!bSuccess && Over.IsError() && Over.GetNumBits()==0);
    const FWatchWorldFrame Before=Seen;
    const TArray<uint8> Cut{5,0,0,0,7};
    FMemoryReader Truncated(Cut,true);
    Seen.NetSerialize(Truncated,nullptr,bSuccess);
    TestTrue(TEXT("Truncated payload cannot replace the previous good frame"),!bSuccess && Truncated.IsError() && Seen==Before);
    return true;
}
#endif
