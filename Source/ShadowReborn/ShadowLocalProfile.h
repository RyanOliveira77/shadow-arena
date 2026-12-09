#pragma once
#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ShadowLocalProfile.generated.h"

// Untrusted local guest data. Never use this ID or stats for online authentication/rating.
UCLASS()
class SHADOWREBORN_API UShadowLocalProfile : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame)
    int32 SchemaVersion=1;
    UPROPERTY(SaveGame)
    FGuid LocalId;
    UPROPERTY(SaveGame)
    FString DisplayName=TEXT("Convidado");
    UPROPERTY(SaveGame)
    int32 Matches=0;
    UPROPERTY(SaveGame)
    int32 Wins=0;
    UPROPERTY(SaveGame)
    int32 Eliminations=0;
    UPROPERTY(SaveGame)
    int32 BestPlacement=0;
    static bool IsValidDisplayName(const FString& Name);
};
