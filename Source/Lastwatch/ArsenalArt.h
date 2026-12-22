#pragma once

#include "ArsenalLongarms.h"
#include "ArsenalSidearms.h"
#include "ArsenalMelee.h"

namespace Watch::ArsenalArt
{
// Small black slot and folded upper lip where spent brass leaves the
// receiver. Retained rounds already have individually modelled rims.
inline void caseSlot(Brush& B,int Id)
{
    const FVector At=ejectionPort(Id);
    const float X=float(At.X*10.), Y=float(At.Y*10.-160.), Z=float(At.Z*10.+140.);
    const float W=Id<3 ? 53.f : 38.f;
    Workshop::Pen G{B};
    G.block(X,Y-3,Z,W+7,7,20,Workshop::Steel);
    G.block(X,Y,Z,W,2.2f,15,Workshop::Ink);
    G.block(X-2,Y+1,Z+8,W+2,3,3,Workshop::Scale);
    G.block(X-.27f*W,Y+1,Z-5,.42f*W,1.4f,2,Workshop::Pewter);
}

// Four extra children under the same weapon root as the palm. The starter
// uses its own articulated hand. For the other weapons, animate the folded
// index finger separately, or the rear grasp on a two-handed tool.
inline void hands(Brush& Tips,Brush& Knuckles,Brush& Thumb,Brush& Trigger,int Id)
{
    Tips.pieces.clear();
    Knuckles.pieces.clear();
    Thumb.pieces.clear();
    Trigger.pieces.clear();
    if (!Arsenal::valid(Id) || Id==0) return;
    using Workshop::ELeather;
    const FSockets S=sockets(Id);
    const FTransform Support(S.supportFrame,S.support);
    Workshop::leather(Tips,Support,-1,ELeather::Distal);
    Workshop::leather(Knuckles,Support,-1,ELeather::Proximal);
    Workshop::leather(Thumb,Support,-1,ELeather::Thumb);
    if (Arsenal::melee(Id))
    {
        const FTransform Rear(S.primaryFrame,S.grip);
        Workshop::leather(Trigger,Rear,1,ELeather::Proximal);
        Workshop::leather(Trigger,Rear,1,ELeather::Distal);
    }
    else Workshop::indexFinger(Trigger,S);
}

// Rebuild only on an equipment change. Melee already has an articulated
// rear arm in Loop. A firearm can use a separate sleeve under the root.
inline void make(Brush (&Parts)[Count],int Id,int Barrel,int Optic,int Caliber=0,
                 Brush* RightSleeve=nullptr,bool bHeld=true)
{
    for (Brush& Part : Parts) Part.pieces.clear();
    if (RightSleeve)
    {
        RightSleeve->pieces.clear();
        if (bHeld && !Arsenal::melee(Id)) Workshop::sleeve(*RightSleeve);
    }
    if (!Arsenal::valid(Id) || Id==0)
    {
        // The original repeater retains its separate finger and thumb rig.
        // Its two finger groups are still assembled by the scene.
        SalvageRifle::fixed(Parts[Fixed],RightSleeve==nullptr,bHeld);
        caseSlot(Parts[Fixed],0);
        SalvageRifle::barrel(Parts[Fixed],Barrel);
        SalvageRifle::optic(Parts[Fixed],Optic,Barrel);
        if(bHeld)
        {
            SalvageRifle::gloves(Parts[Palm]);
            SalvageRifle::sleeve(Parts[Sleeve]);
        }
        SalvageRifle::pack(Parts[Pack]);
        SalvageRifle::bolt(Parts[Bolt]);
        SalvageRifle::lever(Parts[Loop]);
        return;
    }

    FSockets S=sockets(Id,Barrel);
    S.held=bHeld;
    if(bHeld)
    {
        Workshop::mitten(Parts[Palm],FTransform(S.supportFrame,S.support),-1.f);
        Workshop::sleeve(Parts[Sleeve]);
    }
    switch (Arsenal::get(Id).family)
    {
        case Arsenal::Family::Rifle:   Workshop::rifle(Parts,S,Id,Barrel,Optic,Caliber); break;
        case Arsenal::Family::Pistol:  Workshop::pistol(Parts,S,Id,Barrel,Optic); break;
        case Arsenal::Family::Shotgun: Workshop::shotgun(Parts,S,Id,Barrel,Optic); break;
        case Arsenal::Family::SMG:     Workshop::compact(Parts,S,Id,Barrel,Optic); break;
        case Arsenal::Family::Melee:   Workshop::tool(Parts,S,Id); break;
    }
    if (!Arsenal::melee(Id))
    {
        if (bHeld && !RightSleeve) Workshop::fixedSleeve(Parts[Fixed],S);
        if (S.feed==EFeed::Base) caseSlot(Parts[Fixed],Id);
        Workshop::Pen Nose{Parts[S.feed==EFeed::Break ? Bolt : Fixed]};
        Workshop::ferrule(Nose,Id,Barrel,float(S.muzzle.X*10.),Workshop::finish(Id));
    }
}
}
