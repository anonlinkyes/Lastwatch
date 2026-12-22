#include "ArmoryDrawing.h"
#include "ArsenalArt.h"
#include "AnswerArt.h"
#include "SixTicket.h"
#include "WatchHUD.h"
#include "Engine/Texture2D.h"
#include "RHI.h"

namespace Watch::ArmoryDrawing
{
namespace
{
    // Orthographic projection of the actual boxes, screws, barrels and
    // tubes. Work directly in the armory paper's axes, facing the loader.
    struct Draft
    {
        FBox Extent{ForceInit};
        double Scale=1.;
        FVector Origin=FVector::ZeroVector;
        TArray<float> Depth;
        TArray<FColor>& Page;
        bool Tracing=false;
        FColor Copper=FColor(230,163,82);

        explicit Draft(TArray<FColor>& Target):Page(Target){}
        static FVector project(const FVector& P)
        {
            // Depth points at the reader. Slight elevation reveals the
            // channel down the centre of the sight.
            return FVector(P.X,-P.Y*.174-P.Z*.9848,-P.Y*.9848+P.Z*.174);
        }

        void start()
        {
            const FVector Span=Extent.GetSize();
            Origin=Extent.GetCenter();
            Scale=FMath::Min((Width-266.)/FMath::Max(.03,Span.X),(Height-39.)/FMath::Max(.03,Span.Y));
            Depth.Init(-1.e6f,Width*Height);
            Page.SetNumUninitialized(Width*Height);
            Tracing=true;
        }

        static FColor shade(FColor Base,float Intensity,int32 Gleam)
        {
            const auto Channel=[&](uint8 V)
            {
                return uint8(FMath::Clamp(int32(V*Intensity)+Gleam,0,255));
            };
            return FColor(Channel(Base.R),Channel(Base.G),Channel(Base.B));
        }
        void facet(const FVector& A,const FVector& B,const FVector& C,FColor Swatch,bool Bright)
        {
            const auto U=B-A,V=C-A;
            const double Area=U.X*V.Y-U.Y*V.X;
            if(FMath::Abs(Area)<.001) return;
            const int MinX=FMath::Max(0,FMath::FloorToInt(FMath::Min3(A.X,B.X,C.X)));
            const int MaxX=FMath::Min(Width-1,FMath::CeilToInt(FMath::Max3(A.X,B.X,C.X)));
            const int MinY=FMath::Max(0,FMath::FloorToInt(FMath::Min3(A.Y,B.Y,C.Y)));
            const int MaxY=FMath::Min(Height-1,FMath::CeilToInt(FMath::Max3(A.Y,B.Y,C.Y)));
            const FVector N=FVector::CrossProduct(U,V).GetSafeNormal()*(Area<0 ? -1.:1.);
            const double Sun=FMath::Max(0.,FVector::DotProduct(N,FVector(-.24,-.662,.71)));
            const FColor Paint=Bright ? shade(Swatch,1.35f,48) :
                shade(Swatch,float(.74+.75*Sun),int32(5.+14.*Sun+43.*FMath::Pow(Sun,16.)));
            for(int Y=MinY;Y<=MaxY;++Y)
            {
                const double Dy=Y+.5-A.Y;
                for(int X=MinX;X<=MaxX;++X)
                {
                    const double Dx=X+.5-A.X;
                    const double S=(Dx*V.Y-Dy*V.X)/Area;
                    const double T=(U.X*Dy-U.Y*Dx)/Area;
                    if(S<0 || T<0 || S+T>1.00001) continue;
                    const float D=float(A.Z+S*U.Z+T*V.Z);
                    const int I=Y*Width+X;
                    if(D<Depth[I]) continue;
                    Depth[I]=D;
                    Page[I]=Paint;
                }
            }
        }

        void element(const Piece& Part,bool Chosen)
        {
            const FQuat R=FRotator(Part.pitch,Part.yaw,Part.roll).Quaternion();
            const FVector P(Part.x,Part.y,Part.z);
            const FVector Half(.5*Part.sx,.5*Part.sy,.5*Part.sz);
            const auto point=[&](double X,double Y,double Z)
            {
                const FVector Projected=project(P+R.RotateVector(FVector(X,Y,Z)*Half));
                if(!Tracing) Extent+=Projected;
                return (Projected-Origin)*Scale+FVector(Width*.5,Height*.5,0);
            };
            // Stock, fittings, long, short and standard all participate
            // in the bounds pass. Only the active combination is painted.
            if(!Tracing)
            {
                for(int U:{-1,1}) for(int V:{-1,1}) for(int W:{-1,1}) point(U,V,W);
                return;
            }
            const unsigned RGB=Part.rgb;
            const FColor Pigment=Chosen ? Copper:FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB));
            const auto Face=[&](const FVector& A,const FVector& B,const FVector& C)
                { facet(A,B,C,Pigment,Part.glow); };
            if(Part.kind==0)
            {
                FVector Points[8];
                for(int I=0;I<8;++I) Points[I]=point((I&1)?1:-1,(I&2)?1:-1,(I&4)?1:-1);
                const int Quad[6][4]={{0,1,3,2},{4,5,7,6},{0,1,5,4},{2,3,7,6},{0,4,6,2},{1,5,7,3}};
                for(const auto& Ind:Quad)
                {
                    Face(Points[Ind[0]],Points[Ind[1]],Points[Ind[2]]);
                    Face(Points[Ind[2]],Points[Ind[3]],Points[Ind[0]]);
                }
                return;
            }
            if(Part.kind==2)
            {
                // Rounded grips, rivet heads, knots and turned pommels.
                constexpr int Steps=12;
                FVector Ring[Steps+1];
                for(auto& Vertex:Ring) Vertex=point(0,0,-1);
                for(int Strip=1;Strip<=7;++Strip)
                {
                    const double Arc=UE_DOUBLE_PI*(Strip/7.-.5);
                    const double Radius=FMath::Cos(Arc),Z=FMath::Sin(Arc);
                    FVector Prev=Ring[0],Next=point(Radius,0,Z);
                    Ring[0]=Next;
                    for(int I=1;I<=Steps;++I)
                    {
                        const double Theta=2.*UE_DOUBLE_PI*I/Steps;
                        const FVector Top=point(Radius*FMath::Cos(Theta),Radius*FMath::Sin(Theta),Z);
                        Face(Prev,Ring[I],Top);
                        Face(Prev,Next,Top);
                        Prev=Ring[I]; Next=Ring[I]=Top;
                    }
                }
                return;
            }
            const FVector Low=point(0,0,-1),High=point(0,0,1);
            const double End=Part.kind==1 ? .0:1.;
            constexpr int N=16;
            FVector A=point(1,0,-1),B=point(End,0,1);
            for(int I=1;I<=N;++I)
            {
                const double Angle=2.*UE_DOUBLE_PI*I/N;
                const double X=FMath::Cos(Angle),Y=FMath::Sin(Angle);
                const FVector C=point(X,Y,-1),D=point(End*X,End*Y,1);
                Face(A,C,Low); Face(B,D,High);
                Face(A,B,C); Face(B,C,D);
                A=C; B=D;
            }
        }

        void finish(Record& Bounds)
        {
            // Pick out edges where the visible depth changes. Hatch the
            // shade underneath. Retain the bright fillet round the metal.
            for(int Y=0;Y<Height;++Y) for(int X=0;X<Width;++X)
            {
                const int I=Y*Width+X;
                constexpr float Blank=-9.e5f;
                const auto Ink=[&](int Offset){ return I>=-Offset && I+Offset<Depth.Num() && Depth[I+Offset]>Blank; };
                const unsigned Dither=uint32(X)*12871u+uint32(Y)*39827u;
                const int Grain=int(((Dither^(Dither>>7))*407u>>5)%8)-4;
                if(Depth[I]>Blank)
                {
                    Bounds.First=FMath::Min(Bounds.First,X);
                    Bounds.Last=FMath::Max(Bounds.Last,X);
                    Bounds.Top=FMath::Min(Bounds.Top,Y);
                    Bounds.Bottom=FMath::Max(Bounds.Bottom,Y);
                    ++Bounds.Pixels;
                    const auto Front=[&](int Offset){return !Ink(Offset) || Depth[I]-Depth[I+Offset]>6.;};
                    const bool Catch=Front(-Width*2) || Front(-2);
                    const bool Back=Front(Width*2) || Front(2);
                    const float Hatch=(Y+X)%9==0 ? .94f:1.f;
                    Page[I]=shade(Page[I],(Catch?1.19f:Back?.60f:1.f)*Hatch,
                        Grain+(Catch?32:0));
                    continue;
                }
                const bool Graph=X%54==0 || Y%54==0;
                const bool Axis=(X%270<=1 || Y%270<=1);
                const bool Shadow=Ink(-Width*9-6);
                int G=Axis?13:Graph?8:0;
                G+=(X%54<=4 && Y%54<=4) ? 12:0;
                G+=Grain;
                if(Shadow) G-=12;
                const bool Border=Ink(-3) || Ink(3) || Ink(-3*Width) || Ink(3*Width);
                Page[I]=Border?FColor(155,139,105):FColor(uint8(23+G),uint8(44+G),uint8(45+G));
            }
        }
    };
}


bool make(int32 Model,int32 Parts,Accent Selection,bool Tag,bool Coil,TArray<FColor>& Paper,Record& Bounds,bool Primed)
{
    Paper.Reset();
    Bounds=Record{};
    if(!Arsenal::valid(Model) || Parts<0 || Parts>11) return false;

    namespace A=ArsenalArt;
    using ModelParts=Brush[A::Count];
    ModelParts Now,Comparison;
    const bool Tool=Arsenal::melee(Model);
    const bool Rifle=Arsenal::get(Model).family==Arsenal::Family::Rifle;
    const int32 Barrel=Parts>>2, Scope=(Parts>>1)&1, Caliber=Parts&1;
    A::make(Now,Model,Barrel,Scope,Caliber,nullptr,false);
    const auto Marks=[&](ModelParts& Set,int32 Stamp)
    {
        if(!Rifle) return;
        // The smith stamps one or two notches beside the chamber.
        Woodcut::Repeater G{Set[A::Fixed]};
        const float X=Model==0?296.f:313.f;
        const float Y=Model==0?-47.f:-51.f;
        G.block(X,Y,2,33,3,19,0x1a2427);
        for(int32 I=0;I<1+Stamp;++I)
            G.block(X-6+I*12,Y-3,2,6.4f,3,14,Stamp?0x84e4cf:0xeeb652,0,-12,0,true);
    };
    Marks(Now,Caliber);

    // Fit the union of *all* barrel lengths and sights, using the
    // actual first-person drawings with both gloves left off.
    Draft Sheet(Paper);
    if(!Tool)
    {
        for(int32 B=0;B<3;++B) for(int32 O=0;O<2;++O)
        {
            A::make(Comparison,Model,B,O,0,nullptr,false);
            for(const auto& Group:Comparison) for(const auto& Part:Group.pieces) Sheet.element(Part,false);
        }
    }
    else for(const auto& Group:Now) for(const auto& Part:Group.pieces) Sheet.element(Part,false);

    Brush Gifts,Mount;
    if(Model==0 && Tag)
    {
        SixTicket::make(Mount,Gifts);
        const FVector Pin=SixTicket::hinge()*.01;
        for(Brush* Group:{&Mount,&Gifts}) for(auto& Part:Group->pieces)
        {
            Part.x+=float(Pin.X); Part.y+=float(Pin.Y); Part.z+=float(Pin.Z);
        }
    }
    if(Model==2 && Coil)
    {
        Brush Live;
        AnswerArt::receiver(Mount,Gifts,Live);
        if(Primed) Gifts=MoveTemp(Live);
    }
    Sheet.start();
    if(Model==0 || Model==2)
    {
        Sheet.Scale*=.935;
        Sheet.Origin.X+=67./Sheet.Scale;
    }
    // Highlight the pieces that really change. This also handles the
    // split shotgun's sight and the two different receiver mechanisms.
    if(!Tool && Selection!=None)
    {
        A::make(Comparison,Model,Selection==Tube ? (Barrel==1?2:1) : Barrel,
            Selection==Sight ? 1-Scope : Scope,Selection==Chamber ? 1-Caliber : Caliber,nullptr,false);
        Marks(Comparison,Selection==Chamber ? 1-Caliber:Caliber);
    }
    const auto Changed=[&](const Piece& P,int32 Joint)
    {
        if(Tool || Selection==None || (Selection==Chamber && !Rifle)) return false;
        if(Selection==Chamber && Joint==A::Bolt) return true;
        for(const auto& Q:Comparison[Joint].pieces)
            if(P.x==Q.x && P.y==Q.y && P.z==Q.z && P.sx==Q.sx && P.sy==Q.sy && P.sz==Q.sz &&
               P.pitch==Q.pitch && P.yaw==Q.yaw && P.roll==Q.roll && P.kind==Q.kind && P.rgb==Q.rgb)
                return false;
        return true;
    };
    for(int32 I=0;I<A::Count;++I)
        for(const auto& Part:Now[I].pieces)
        {
            Sheet.element(Part,Changed(Part,I));
            ++Bounds.Pieces;
        }
    for(const Brush* Group:{&Mount,&Gifts}) for(const auto& Part:Group->pieces)
    {
        Sheet.element(Part,false);
        ++Bounds.Pieces;
    }
    if((Model==0 && Tag) || (Model==2 && Coil))
    {
        // A rubbing at the edge of the sheet. Show the face of an
        // earned keepsake at a legible scale, even on the smaller screens.
        Brush Face;
        if(Model==0)
        {
            SixTicket::Bench::tag({Face,FVector::ZeroVector,FRotator(0,90,0).Quaternion()},false);
            Face.tube(0,-.0016f,.011f,.0021f,.0021f,.016f,0xad392d,0,11);
        }
        else AnswerArt::dial(Face,Primed);
        Sheet.Scale=Model==0 ? 6550.:4440.;
        Sheet.Origin=FVector((Width*.5-1557.)/Sheet.Scale,Model==0 ? -.0011:-.004,-.3);
        for(auto Part:Face.pieces)
        {
            Part.x=-Part.x; Part.pitch=-Part.pitch; Part.yaw=-Part.yaw;
            Sheet.element(Part,false);
            ++Bounds.Pieces;
        }
    }
    Sheet.finish(Bounds);
    return Bounds.Pixels>0;
}
}

void AWatchHUD::Drawing(int32 Model,int32 Parts,int32 Hover,bool Tag,bool Coil,bool Primed,float X,float Y)
{
    namespace Art=Watch::ArmoryDrawing;
    constexpr int32 Span=Art::Width, Rows=Art::Height;
    const auto Selection=Hover>=16 && Hover<=18 ? Art::Accent(Hover-15) : Art::None;
    const int32 Key=(Model*12+Parts) | (int32(Selection)<<8) | (Tag?1<<12:0) | (Coil?1<<13:0) | (Primed?1<<14:0);
    if(!Schematic || SchematicKey!=Key)
    {
        TArray<FColor> Ink;
        Art::Record Report;
        if(!Art::make(Model,Parts,Selection,Tag,Coil,Ink,Report,Primed)) return;
        constexpr int32 Bytes=Span*Rows*sizeof(FColor);
        if(!Schematic)
        {
            Schematic=UTexture2D::CreateTransient(Span,Rows,PF_B8G8R8A8,NAME_None,
                TConstArrayView64<uint8>(reinterpret_cast<const uint8*>(Ink.GetData()),Bytes));
            if(!Schematic) return;
            Schematic->SRGB=true;
            Schematic->NeverStream=true;
            Schematic->Filter=TF_Bilinear;
            Schematic->UpdateResource();
        }
        else
        {
            // Upload changes to a single plate, including during fast key
            // repeat. The render thread owns the copy until the upload ends.
            const auto* Region=new FUpdateTextureRegion2D(0,0,0,0,Span,Rows);
            auto* Copy=static_cast<uint8*>(FMemory::Malloc(Bytes));
            FMemory::Memcpy(Copy,Ink.GetData(),Bytes);
            Schematic->UpdateTextureRegions(0,1,Region,Span*4,4,Copy,
                [](uint8* Src,const FUpdateTextureRegion2D* Area){FMemory::Free(Src); delete Area;});
        }
        SchematicKey=Key;
    }
    DrawTexture(Schematic.Get(),X*Unit,Y*Unit,560*Unit,104*Unit,0,0,1,1,FLinearColor::White,BLEND_Opaque);
}
