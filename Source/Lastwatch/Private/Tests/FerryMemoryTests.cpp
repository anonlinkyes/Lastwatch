#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "../../FerryMemories.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFerryMemoryTest,"Lastwatch.Gameplay.Ferry.SchoolMemories",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFerryMemoryTest::RunTest(const FString&)
{
    namespace Book=Watch::FerryMemories;
    namespace R=Watch::Resonance;
    using Practice=Watch::SpellPractice::Record;
    Practice Keeper,Friend;
    TestTrue(TEXT("A new book is sealed"),Book::count(Keeper)==0 && !Book::coda(Keeper));
    TestTrue(TEXT("Invalid schools return no entry"),!Book::read(Keeper,-1) && !Book::read(Keeper,R::Schools));
    TSet<FString> Titles;
    const int32 Order[]={3,0,4,2,1};
    for(int32 School:Order)
    {
        Keeper.confirm(School);
        if(School==0)
        {
            Keeper.confirm(0);
            Keeper.confirm(0);
            TestEqual(TEXT("One ward counts only once"),Keeper.marks[0],1);
        }
        Keeper.countedWard=false;
        Keeper.confirm(School);
        TestTrue(TEXT("Two successes reveal neither entry nor coda"),!Book::read(Keeper,School) && !Book::coda(Keeper));
        Keeper.countedWard=false;
        Keeper.confirm(School);
        const int32 Before=Keeper.packed();
        const auto* Entry=Book::read(Keeper,School);
        if(!TestNotNull(TEXT("Third success reveals this school"),Entry)) return false;
        Titles.Add(UTF8_TO_TCHAR(Entry->title));
        TestTrue(TEXT("Title and two paragraphs fit the page"),
            FCStringAnsi::Strlen(Entry->title)<33 && FCStringAnsi::Strlen(Entry->first)<221 &&
            FCStringAnsi::Strlen(Entry->last)<221 && *Entry->first && *Entry->last);
        TestTrue(TEXT("Reading neither spends nor advances a practice"),Keeper.ready==School && Keeper.packed()==Before);
        Keeper.ready=-1;
        TestTrue(TEXT("Gift spent, memory retained"),Book::read(Keeper,School)==Entry);
        TestTrue(TEXT("Both spell tiers open the same school"),
            Book::read(Keeper,R::spell(R::atPage(School,1)).element)==Entry);
        TestTrue(TEXT("The other watcher's copy is still closed"),!Book::read(Friend,School));
    }
    TestEqual(TEXT("Five different recollections"),Titles.Num(),R::Schools);
    TestTrue(TEXT("The coda appears after the fifth discovery"),Book::coda(Keeper)!=nullptr);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWatchFerryMemoryMaskTest,"Lastwatch.Gameplay.Ferry.SchoolMemoryPacking",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FWatchFerryMemoryMaskTest::RunTest(const FString&)
{
    namespace Book=Watch::FerryMemories;
    for(int32 Packed=0;Packed<=Watch::SpellPractice::MarkMask;++Packed)
    {
        Watch::SpellPractice::Record Keeper;
        if(!Keeper.unpack(Packed)) return false;
        int32 Count=0;
        for(int32 School=0;School<Watch::Resonance::Schools;++School)
        {
            const bool HasPage=((Packed>>(School*2))&3)==3;
            if(HasPage) ++Count;
            if(HasPage!=(Book::read(Keeper,School)!=nullptr))
            {
                AddError(TEXT("A record unlocked the wrong school"));
                return false;
            }
        }
        if(Count!=Book::count(Keeper) || (Count==Watch::Resonance::Schools)!=(Book::coda(Keeper)!=nullptr))
        {
            AddError(TEXT("Collection total or coda does not agree with earned practices"));
            return false;
        }
    }
    return true;
}
#endif
