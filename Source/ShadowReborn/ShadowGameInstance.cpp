#include "ShadowGameInstance.h"
#include "ShadowLocalProfile.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void UShadowGameInstance::Init()
{
    Super::Init();
    if (!IsRunningDedicatedServer() && !IsRunningCommandlet()) LoadLocalProfile();
    if (GEngine)
    {
        NetworkFailureHandle=GEngine->OnNetworkFailure().AddUObject(this,&UShadowGameInstance::OnNetworkFailure);
        TravelFailureHandle=GEngine->OnTravelFailure().AddUObject(this,&UShadowGameInstance::OnTravelFailure);
    }
}

void UShadowGameInstance::Shutdown()
{
    if (GEngine)
    {
        GEngine->OnNetworkFailure().Remove(NetworkFailureHandle);
        GEngine->OnTravelFailure().Remove(TravelFailureHandle);
    }
    Super::Shutdown();
}

void UShadowGameInstance::OnNetworkFailure(UWorld* World,UNetDriver* Driver,ENetworkFailure::Type Type,const FString& Error)
{
    if (!World || World->GetGameInstance()!=this) return;
    switch (Type)
    {
        case ENetworkFailure::ConnectionTimeout:
            ConnectionNotice=TEXT("Tempo de conexao esgotado. Verifique a rede e tente novamente."); break;
        case ENetworkFailure::ConnectionLost:
            ConnectionNotice=TEXT("Conexao perdida. A sala pode ter sido encerrada."); break;
        case ENetworkFailure::OutdatedClient:
        case ENetworkFailure::OutdatedServer:
            ConnectionNotice=TEXT("Versoes diferentes. Atualize os dois jogos."); break;
        case ENetworkFailure::FailureReceived:
            ConnectionNotice=TEXT("Entrada recusada. Confira codigo, vagas e fase da sala."); break;
        default:
            ConnectionNotice=TEXT("Falha de rede. Confira o firewall e tente novamente."); break;
    }
}

void UShadowGameInstance::OnTravelFailure(UWorld* World,ETravelFailure::Type Type,const FString& Error)
{
    if (!World || World->GetGameInstance()!=this) return;
    ConnectionNotice=TEXT("Nao foi possivel carregar a sala. Confira se o mapa existe nos dois jogos.");
}


namespace
{
    const FString ProfileSlot=TEXT("ShadowGuest_v1");
    constexpr int32 StatCap=1000000000;
}

void UShadowGameInstance::LoadLocalProfile()
{
    if (LocalProfile) return;
    if (UGameplayStatics::DoesSaveGameExist(ProfileSlot,0))
    {
        UShadowLocalProfile* Loaded=Cast<UShadowLocalProfile>(UGameplayStatics::LoadGameFromSlot(ProfileSlot,0));
        if (Loaded && Loaded->SchemaVersion==1 && Loaded->LocalId.IsValid() &&
            UShadowLocalProfile::IsValidDisplayName(Loaded->DisplayName) &&
            Loaded->Matches>=0 && Loaded->Matches<=StatCap && Loaded->Wins>=0 && Loaded->Wins<=Loaded->Matches &&
            Loaded->Eliminations>=0 && Loaded->Eliminations<=StatCap && Loaded->BestPlacement>=0 && Loaded->BestPlacement<=40)
        {
            LocalProfile=Loaded;
            bProfileSaved=true;
            return;
        }
        // Never overwrite unreadable/newer data automatically.
        bProfileReadOnly=true;
    }
    LocalProfile=Cast<UShadowLocalProfile>(UGameplayStatics::CreateSaveGameObject(UShadowLocalProfile::StaticClass()));
    if (!LocalProfile) return;
    LocalProfile->LocalId=FGuid::NewGuid();
    // Write on a deliberate name change or offline result, not when a PIE world starts.
}

bool UShadowGameInstance::SaveLocalProfile()
{
    bProfileSaved=!bProfileReadOnly && LocalProfile && GetWorld() && GetWorld()->GetNetMode()==NM_Standalone &&
        GetWorld()->WorldType!=EWorldType::PIE && UGameplayStatics::SaveGameToSlot(LocalProfile.Get(),ProfileSlot,0);
    return bProfileSaved;
}

bool UShadowGameInstance::SetLocalDisplayName(const FString& Name)
{
    if (!LocalProfile || bProfileReadOnly || !GetWorld() || GetWorld()->GetNetMode()!=NM_Standalone ||
        GetWorld()->WorldType==EWorldType::PIE || !UShadowLocalProfile::IsValidDisplayName(Name)) return false;
    const FString Old=LocalProfile->DisplayName;
    LocalProfile->DisplayName=Name;
    if (SaveLocalProfile()) return true;
    LocalProfile->DisplayName=Old;
    return false;
}

void UShadowGameInstance::RecordOfflineResult(bool bWon,int32 Kills,int32 Placement)
{
    if (!LocalProfile || bProfileReadOnly || !GetWorld() || GetWorld()->GetNetMode()!=NM_Standalone ||
        GetWorld()->WorldType==EWorldType::PIE || Placement<1 || Placement>40 || Kills<0 || Kills>39) return;
    LocalProfile->Matches=FMath::Min(StatCap,LocalProfile->Matches+1);
    if (bWon) LocalProfile->Wins=FMath::Min(LocalProfile->Matches,LocalProfile->Wins+1);
    LocalProfile->Eliminations=FMath::Min(StatCap,LocalProfile->Eliminations+Kills);
    LocalProfile->BestPlacement=LocalProfile->BestPlacement==0?Placement:FMath::Min(Placement,LocalProfile->BestPlacement);
    SaveLocalProfile();
}
