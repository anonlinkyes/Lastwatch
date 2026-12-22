#pragma once

#include "CoreMinimal.h"

class AActor;

// A local visual-study controller polls this alongside rendered frames.
// No device or world mutation. Returns 0 pending, 1 pass, -1 failure.
struct FWatchScoreStudy
{
    int32 Update(AActor* Owner);

private:
    TSharedPtr<struct FWatchScoreStudySession> Session;
    int32 Result=0;
};
