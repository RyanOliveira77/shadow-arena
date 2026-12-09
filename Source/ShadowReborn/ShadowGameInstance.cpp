#include "ShadowGameInstance.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void UShadowGameInstance::Init()
{
    Super::Init();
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
