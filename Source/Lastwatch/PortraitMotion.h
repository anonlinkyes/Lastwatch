#pragma once
#include "CoreMinimal.h"

namespace Watch::Portrait
{
    enum class Mood { Quiet, Warm, Worried, Resolve };

    // A local delivery cue. The game owns the words and the choices. This
    // struct supplies the speaker, the tone and a 0..1 line envelope.
    struct Cue
    {
        int Speaker=-1; // Mira. Non-negative values index TownLife::Worker.
        Mood Tone=Mood::Quiet;
        float Speech=0.f;
        float LookPitch=0.f; // degrees from Mira's eye line to the visitor
    };

    struct Expression
    {
        double Warm=0., Worry=0., Set=0., Talk=0.;
    };

    inline Expression reading(Cue Line,int Speaker,double Attending)
    {
        if(Line.Speaker!=Speaker) return {};
        const double Weight=FMath::Clamp(Attending,0.,1.);
        return {Line.Tone==Mood::Warm ? Weight:0.,Line.Tone==Mood::Worried ? Weight:0.,
                Line.Tone==Mood::Resolve ? Weight:0.,Weight*FMath::Clamp(double(Line.Speech),0.,1.)};
    }

    // Small articulated pieces in head space, expressed in centimetres.
    // EyeZ is 163.2 in the standing rig and zero at the worker head joint.
    struct Frame
    {
        FTransform Eyes, Focus, Brow, Inner, Mouth, Lower, Corners;
    };

    inline Frame sample(double Time, double EyeZ, const Expression& Feeling,
                        double Blink, double Glance, double LookDown)
    {
        const double Warm=FMath::Clamp(Feeling.Warm,0.,1.);
        const double Worry=FMath::Clamp(Feeling.Worry,0.,1.);
        const double Set=FMath::Clamp(Feeling.Set,0.,1.);
        const double Close=FMath::Clamp(Blink,0.,1.);
        const double Intent=FMath::Clamp(LookDown,0.,1.);
        // Several short syllables and a longer pause. The lips relax
        // together between phrases. A held expression is independent of
        // the duration of a voice line.
        const double Rhythm=.54+.27*FMath::Sin(14.7*Time+.48*FMath::Sin(4.66*Time))
                                  +.19*FMath::Sin(22.3*Time);
        const double Pause=FMath::SmoothStep(-.88,-.41,FMath::Sin(4.18*Time-.21));
        const double Syllable=FMath::Clamp(Feeling.Talk,0.,1.)*Rhythm*Pause;
        const double Breath=.5+.5*FMath::Sin(2.68*Time+.23);
        Frame Out;
        // Tuck the upper lid toward the lower one. Iris, glint and
        // sclera share a closing transform, even on the flinch frame.
        const double Aperture=FMath::Lerp(1.+.076*Worry-.108*Set-.073*Warm-.079*Intent,.061,Close);
        Out.Eyes=FTransform(FQuat::Identity,FVector(0,0,EyeZ*(1.-Aperture)-.068*Close),
                            FVector(1,1,Aperture));
        const double Drift=.014*FMath::Sin(8.82*Time+.48)+.031*FMath::Sin(1.82*Time);
        const double Y=FMath::Clamp(Glance+Drift,-.231,.231);
        const double Down=.116*Intent+.032*Worry+.017*(1.-Breath);
        Out.Focus=FTransform(FVector(0,Y,-Down))*Out.Eyes;
        const double Lift=.115*Warm+.108*Worry-.092*Set-.075*Intent-.052*Close+.056*Syllable;
        Out.Brow=FTransform(FVector(0,0,Lift));
        Out.Inner=FTransform(FVector(0,0,Lift+.176*Worry-.113*Set-.052*Warm));
        const double Smile=.222*Warm-.144*Worry-.034*Set;
        const double Width=1.+.045*Warm-.036*Worry-.052*Syllable;
        const double Open=1.+1.8*Syllable+.26*Worry+.058*Breath;
        const double Seam=EyeZ-7.32;
        Out.Mouth=FTransform(FQuat::Identity,FVector(-.107*Syllable,0,Seam*(1.-Open)-.212*Syllable),
                            FVector(1,Width,Open));
        Out.Lower=FTransform(FQuat::Identity,FVector(-.136*Syllable,0,
            -.436*Syllable-.055*Worry+.37*Smile),FVector(1,Width,1));
        Out.Corners=FTransform(FQuat::Identity,FVector(0,0,Smile-.046*Syllable),
                              FVector(1,Width,1));
        return Out;
    }
}
