#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../HarvestArt.h"

namespace WatchHarvestTests
{
    struct FSiteBounds
    {
        double Footprint=0.,Crown=0.,Top=0.,Base=10.;
        int32 Lights=0;
        bool Valid=true;
        TSet<uint32> Paint;

        void Check(const Watch::Piece& P)
        {
            Valid &= P.kind>=0 && P.kind<=3 && P.rgb<=0xffffffu && P.sx>0 && P.sy>0 && P.sz>0 &&
                FMath::IsFinite(P.x+P.y+P.z+P.sx+P.sy+P.sz+P.pitch+P.roll+P.yaw);
            if(!Valid) return;
            Lights+=P.glow?1:0;
            Paint.Add(P.rgb);
            const FRotator Facing(P.pitch,P.yaw,P.roll);
            const FVector Origin(P.x,P.y,P.z);
            const auto Sample=[&](double X,double Y,double Z)
            {
                const FVector V=Origin+Facing.RotateVector(.5*FVector(X*P.sx,Y*P.sy,Z*P.sz));
                const double Radius=V.Size2D();
                Top=FMath::Max(Top,V.Z);
                Base=FMath::Min(Base,V.Z);
                if(V.Z<2.10) Footprint=FMath::Max(Footprint,Radius);
                Crown=FMath::Max(Crown,Radius);
            };
            // Oriented corners for boxes. A box around an ellipsoid would
            // otherwise count empty corners as part of the walking lane.
            if(P.kind==0)
            {
                for(int32 N=0;N<8;++N) Sample(N&1 ? 1:-1,N&2 ? 1:-1,N&4 ? 1:-1);
                return;
            }
            for(int32 N=0;N<24;++N)
            {
                const double U=FMath::Cos(N*UE_DOUBLE_PI/12.), V=FMath::Sin(N*UE_DOUBLE_PI/12.);
                if(P.kind==2)
                {
                    for(int32 Ring=-4;Ring<=4;++Ring)
                    {
                        const double R=FMath::Cos(Ring*UE_DOUBLE_PI/8.);
                        Sample(R*U,R*V,FMath::Sin(Ring*UE_DOUBLE_PI/8.));
                    }
                }
                else
                {
                    Sample(U,V,-1);
                    Sample(P.kind==3 ? U:0.,P.kind==3 ? V:0.,1);
                }
            }
        }
    };

    bool Same(const Watch::Piece& A,const Watch::Piece& B)
    {
        return A.kind==B.kind && A.rgb==B.rgb && A.glow==B.glow && A.x==B.x && A.y==B.y &&
            A.z==B.z && A.sx==B.sx && A.sy==B.sy && A.sz==B.sz &&
            A.pitch==B.pitch && A.yaw==B.yaw && A.roll==B.roll;
    }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchHarvestArtStages,"Lastwatch.Gameplay.Harvest.Stages",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchHarvestArtStages::RunTest(const FString&)
{
    namespace Site=Watch::HarvestArt;
    using Painter=void(*)(Watch::Brush&,int);
    const Painter Draw[]={Site::tree,Site::ore,[](Watch::Brush& B,int Stage){ Site::hoard(B,Stage); }};
    WatchHarvestTests::FSiteBounds Bounds[3][3];
    for(int Kind=0;Kind<3;++Kind)
    {
        for(int Stage=0;Stage<3;++Stage)
        {
            auto& Size=Bounds[Kind][Stage];
            Watch::Brush Model,Copy;
            Draw[Kind](Model,Stage);
            Copy.box(9,0,0,1,1,1,0x102030);
            Draw[Kind](Copy,Stage);
            bool Stable=Copy.pieces.size()==Model.pieces.size()+1 && Copy.pieces.front().x==9.f;
            for(auto I=Model.pieces.size();I>0;--I)
            {
                Size.Check(Model.pieces[I-1]);
                Stable=Stable && WatchHarvestTests::Same(Model.pieces[I-1],Copy.pieces[I]);
            }
            TestTrue(TEXT("Harvest models append deterministically with bounded cost"),
                Stable && Size.Valid && Model.pieces.size()>=30 && Model.pieces.size()<290 && Size.Paint.Num()<=18);
            if(Size.Footprint>.65 || Size.Crown>(Kind==0 ? 2.:.65) || Size.Base>.04 || Size.Base<-.17)
                AddError(FString::Printf(TEXT("Site %d stage %d has footprint %.3f, extent %.3f, ground %.3f m"),
                    Kind,Stage,Size.Footprint,Size.Crown,Size.Base));
            TestTrue(TEXT("Spent sites lose every luminous signal"),(Size.Lights==0)==(Stage==2));
        }
    }
    TestTrue(TEXT("The sapling survives the last cut and the high fork disappears"),
        Bounds[0][0].Top>4.8 && Bounds[0][1].Top>4.8 && Bounds[0][2].Top>.91 && Bounds[0][2].Top<1.1);
    Watch::Brush Falling;
    Site::fallenTop(Falling);
    WatchHarvestTests::FSiteBounds Broken;
    for(const auto& P:Falling.pieces) Broken.Check(P);
    TestTrue(TEXT("The top separates at the wound, retaining the raised crown without uprooting the sapling"),
        Broken.Valid && Broken.Base>.64 && Broken.Base<.73 && Broken.Top==Bounds[0][1].Top && Broken.Lights==1);
    TestTrue(TEXT("The vein loses both height and light in successive cuts"),
        Bounds[1][0].Top>Bounds[1][1].Top+.19 && Bounds[1][1].Top>Bounds[1][2].Top+.09 &&
        Bounds[1][0].Lights>Bounds[1][1].Lights);
    TestTrue(TEXT("The coffer opens higher on each visit"),
        Bounds[2][0].Top<Bounds[2][1].Top && Bounds[2][1].Top<Bounds[2][2].Top);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchHarvestHinge,"Lastwatch.Gameplay.Harvest.FalseTide",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchHarvestHinge::RunTest(const FString&)
{
    namespace Paint=Watch::HarvestArt::Detail;
    for(int Stage=0;Stage<3;++Stage)
    {
        Watch::Brush Frame,Chest;
        Watch::HarvestArt::hoard(Frame,Stage,&Chest);
        TestTrue(TEXT("The moving part excludes the body, feet and lock"),Frame.pieces.size()>60);
        int32 Upper=0,Lower=0;
        for(const auto& P:Frame.pieces)
        {
            if(P.kind!=0 || P.sy!=.011f || P.sz!=.011f || P.x>=0) continue;
            if(P.z>.393f) ++Upper;
            else ++Lower;
        }
        TestTrue(TEXT("Removing the ingot tray reveals six doors and sixteen beds in the tally"),
            Upper==(Stage==2 ? 6:0) && Lower==(Stage==2 ? 16:0));
        bool Hinged=false;
        int32 People=0,Shadows=0,Extra=0;
        for(const auto& P:Chest.pieces)
        {
            const FRotator Face(P.pitch,P.yaw,P.roll);
            if(P.kind==0 && P.rgb==Paint::Black && P.sx==.508f)
            {
                const FVector Pin=FVector(P.x,P.y,P.z)-Face.RotateVector(FVector(.243,0,.033));
                Hinged=Pin.Equals(FVector(Paint::Lid::PinX,0,Paint::Lid::PinZ),.00001) &&
                    P.pitch==(Stage==0 ? 0.f : Stage==1 ? 32.f : 99.f);
            }
            if(P.kind!=3 || P.glow || P.sz!=.01f) continue;
            if(P.rgb==Paint::Heart) ++People;
            if(P.rgb==Paint::Brass) ++Shadows;
            if(P.rgb==Paint::Sea)
            {
                ++Extra;
                if(Stage==2) TestTrue(TEXT("The engraving opens toward the viewer"),
                    Face.RotateVector(FVector(0,0,-1)).X>.95);
            }
        }
        TestTrue(TEXT("The lid rotates on the same two pins"),Hinged);
        TestTrue(TEXT("Only the open states reveal two people but a third reflection"),
            People==(Stage ? 2:0) && People==Shadows && Extra==(Stage ? 1:0));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchHarvestOrders,"Lastwatch.Gameplay.Harvest.Board",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchHarvestOrders::RunTest(const FString&)
{
    namespace Art=Watch::HarvestArt;
    Watch::Brush Display,Button,Together;
    Art::board(Display,&Button);
    Art::board(Together);
    TestTrue(TEXT("The marker separates cleanly for local animation"),
        !Button.pieces.empty() && Together.pieces.size()==Display.pieces.size()+Button.pieces.size());
    WatchHarvestTests::FSiteBounds Size;
    bool Clear=true;
    int Slips=0;
    for(const auto& P:Display.pieces)
    {
        Size.Check(P);
        if(P.z-.5f*P.sz<.46f) Clear &= FMath::Abs(P.y)-.5f*P.sy>.35f;
        if(P.rgb==Art::Detail::Heart && P.sy==.202f) ++Slips;
    }
    TestTrue(TEXT("The three slips fit between the poles and above the bedroll"),
        Slips==3 && Clear && Size.Valid && Size.Footprint<.5 && Size.Top>1.7);
    for(int Task=0;Task<3;++Task)
    {
        const float Y=Art::orderY(Task);
        bool Socket=false;
        for(const auto& P:Display.pieces)
            Socket |= P.kind==3 && P.y==Y && P.z==1.31f && P.rgb==Art::Detail::Copper;
        TestTrue(TEXT("Every work order lines up with its own peg"),Socket);
    }
    TestTrue(TEXT("Timber and iron are on opposite sides of rest"),
        Art::orderY(1)>Art::orderY(0) && Art::orderY(0)>Art::orderY(2));
    return true;
}
#endif
