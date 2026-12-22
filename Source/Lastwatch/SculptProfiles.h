#pragma once
// Profile IDs follow the four unmodified primitive meshes. The End marker
// bounds the original set of enemy silhouettes. LibraryEnd covers all art.
namespace Watch::Sculpt
{
enum : int
{
    Skull=4, Mandible, Caul, Belly, OilCoat, WardenMask, Breastplate, Pauldron, Boot, Gauntlet,
    Rib, LongBone, Tooth, Tusk, Claw, Horn, Tendon, Bandage, Scale, Fringe, End,
    GlovePalm=End, Finger, FingerPad, Forearm, WristCuff, ThumbWeb,
    KeeperFace, HairCap, FeltHat, KeeperCoat, Wrap, Pack, FieldBoot, Lock, Smock, Trouser, Roll, HoodTail,
    FoxHead, FoxEar, FoxBrush, FoxPaw, LibraryEnd
};
constexpr const TCHAR* Labels[] = {
    TEXT("Skull"),TEXT("Mandible"),TEXT("Caul"),TEXT("Belly"),TEXT("OilCoat"),
    TEXT("WardenMask"),TEXT("Breastplate"),TEXT("Pauldron"),TEXT("Boot"),TEXT("Gauntlet"),
    TEXT("Rib"),TEXT("LongBone"),TEXT("Tooth"),TEXT("Tusk"),TEXT("Claw"),
    TEXT("Horn"),TEXT("Tendon"),TEXT("Bandage"),TEXT("Scale"),TEXT("Fringe"),
    TEXT("GlovePalm"),TEXT("Finger"),TEXT("FingerPad"),TEXT("Forearm"),TEXT("WristCuff"),TEXT("ThumbWeb"),
    TEXT("KeeperFace"),TEXT("HairCap"),TEXT("FeltHat"),TEXT("KeeperCoat"),TEXT("Wrap"),TEXT("Pack"),
    TEXT("FieldBoot"),TEXT("Lock"),TEXT("Smock"),TEXT("Trouser"),TEXT("Roll"),TEXT("HoodTail"),
    TEXT("FoxHead"),TEXT("FoxCup"),TEXT("FoxBrush"),TEXT("FoxPaw")
};
static_assert(UE_ARRAY_COUNT(Labels)==LibraryEnd-Skull && End-Skull==20 && FoxBrush-End==20 && LibraryEnd-FoxBrush<=9);
inline FString Path(int Kind) { return FString(TEXT("SM_"))+Labels[Kind-Skull]; }

// The renderer has four shape bits in the high nibble, two primitive
// bits at 24 and 25, and two reserved bits for brightness and FX.
// Existing variants 1-10 modify boxes (0) or cylinders (3) only. With
// primitives 1 and 2 we have twenty spare codes. The only profiled
// cylinder uses variant 10, so variants 1 to 9 can store animal forms.
constexpr uint32 shapeCode(int Kind)
{
    if(Kind<Skull || Kind>=LibraryEnd) return 0;
    if(Kind<End)
    {
        const uint32 Offset=uint32(Kind-Skull);
        return ((11u+Offset/4u)<<28) | ((Offset&3u)<<24);
    }
    if(Kind>=FoxBrush)
        return ((1u+uint32(Kind-FoxBrush))<<28) | (3u<<24);
    const uint32 Offset=uint32(Kind-End);
    return ((1u+Offset/2u)<<28) | ((1u+(Offset&1u))<<24);
}

constexpr int fromCode(uint32 Key)
{
    const int Stock=int(Key>>28);
    const int Base=int((Key>>24)&3u);
    if(Stock>=11) return Skull+(Stock-11)*4+Base;
    if(!Stock || !Base) return -1;
    if(Base==3)
    {
        const int Id=FoxBrush+Stock-1;
        return Stock!=10 && Id<LibraryEnd ? Id:-1;
    }
    const int Kind=End+(Stock-1)*2+Base-1;
    return Kind<LibraryEnd ? Kind:-1;
}
}
