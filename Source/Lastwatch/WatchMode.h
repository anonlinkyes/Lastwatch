#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "WatchMode.generated.h"

class UCameraComponent;

UCLASS()
class LASTWATCH_API AWatchPawn : public APawn
{
    GENERATED_BODY()

public:
    AWatchPawn();
    UPROPERTY() TObjectPtr<UCameraComponent> Eye;
    UPROPERTY() TObjectPtr<USceneComponent> Gun;
};

UCLASS()
class LASTWATCH_API AWatchMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AWatchMode();
    virtual void PreLogin(const FString& Options, const FString& Address,
                          const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
    virtual APlayerController* Login(UPlayer* NewPlayer, ENetRole InRemoteRole, const FString& Portal,
                                     const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    virtual void PostLogin(APlayerController* NewPlayer) override;
    virtual void Logout(AController* Exiting) override;
private:
    UPROPERTY() TObjectPtr<AActor> StartPoint;
};
