#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "WatchHUD.generated.h"

class AWatchController;
class UWatchParty;
class UTexture2D;
namespace Watch
{
    struct Player;
    struct Match;
}

UCLASS()
class LASTWATCH_API AWatchHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;
    int32 HoveredRow(AWatchController& PC, const UWatchParty& Party) const;
    int32 ArtsHover(AWatchController& PC) const;
    int32 LinkHover(AWatchController& PC) const;
    int32 FoxHover(AWatchController& PC) const;
    int32 SlateHover(AWatchController& PC) const;
    int32 FieldHover(AWatchController& PC, const UWatchParty& Party) const;

private:
    // Coordinates below use a 1280 x 720 reference area. The extra space on
    // taller or wider screens stays in the middle, clear for aiming.
    float Unit = 1.f, W = 1280.f, H = 720.f;
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> Schematic;
    int32 SchematicKey=INDEX_NONE;
    float FirstBattle=-1.f;
#if WITH_DEV_AUTOMATION_TESTS
    friend class AWatchController;
#endif
    void Drawing(int32 Model,int32 Parts,int32 Hover,bool Tag,bool Coil,bool Primed,float X,float Y);
    void Block(float X, float Y, float Width, float Height, FLinearColor Color);
    void Stroke(float X, float Y, float EndX, float EndY, FLinearColor Color, float Weight = 1.5f);
    void Plate(float X, float Y, float Width, float Height, FLinearColor Accent);
    void RealmMark(float X, float Y, float Radius);
    void Meter(float X, float Y, float Width, float Fraction, FLinearColor Color);
    void Diamond(float X, float Y, float Radius, FLinearColor Color);
    void Caption(const FString& Words, float X, float Y, float Height, float Width,
                 FLinearColor Color, bool bCenter = false, bool bWrap = false);
    void DrawFieldWatch(AWatchController& PC,const UWatchParty& Party,const Watch::Match& Match,int32 Slot);
    void DrawRoster(AWatchController& PC,const Watch::Match& Match,int32 Slot,bool Full);
    void Arc(float X,float Y,float Radius,float From,float Span,FLinearColor Tint,float Width=1.5f);
    void Rune(int32 Id,float X,float Y,float S,FLinearColor Tint);
    void Ribbon(float X,float Y,float Width,float Height,FLinearColor Color,bool bReverse=false);
    void DrawBearings(AWatchController& PC, const Watch::Match& Match, const Watch::Player& Local);
    void DrawSight(const Watch::Player& Local, bool bAiming);
    void DrawMenu(AWatchController& PC, const UWatchParty& Party, int32 Players);
    void Frontispiece(float Offset,bool bHome);
    void MenuStamp(int32 Index,float X,float Y,bool bActive);
    void Slip(float X,float Y,float Width,float Height,FLinearColor Tint,FLinearColor Key);
    void DrawField(AWatchController& PC,const UWatchParty& Party,const Watch::Match& Match,int32 Slot);
    void DrawArts(AWatchController& PC,const UWatchParty& Party,const Watch::Match& Match,int32 Slot);
    void DrawLink(AWatchController& PC,const UWatchParty& Party,const Watch::Match& Match,int32 Slot);
    void DrawFox(AWatchController& PC, const UWatchParty& Party, const Watch::Match& Match, int32 Slot);
    void DrawSlate(AWatchController& PC, const UWatchParty& Party, const Watch::Match& Match, int32 Slot);
};
