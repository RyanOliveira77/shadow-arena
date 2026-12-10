#include "ShadowGameInstance.h"
#include "ShadowLocalProfile.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Misc/DateTime.h"
#include "Engine/Texture2D.h"
#include "MoviePlayer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    class SShadowMapLoading : public SCompoundWidget
    {
    public:
        SLATE_BEGIN_ARGS(SShadowMapLoading) {}
            SLATE_ARGUMENT(UTexture2D*, Art)
        SLATE_END_ARGS()

        void Construct(const FArguments& Args)
        {
            TSharedRef<SOverlay> Background=SNew(SOverlay);
            if (UTexture2D* Texture=Args._Art)
            {
                Brush.DrawAs=ESlateBrushDrawType::Image;
                Brush.SetResourceObject(Texture);
                Brush.SetImageSize(FVector2D(Texture->GetSizeX(),Texture->GetSizeY()));
                Background->AddSlot()
                [
                    SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
                    [
                        SNew(SImage).Image(&Brush)
                    ]
                ];
            }
            Background->AddSlot().VAlign(VAlign_Bottom)
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.012f,.031f,.033f,.92f))
                .Padding(FMargin(48.f,24.f))
                [
                    SNew(STextBlock)
                    .Text(NSLOCTEXT("ShadowReborn","MapLoading","Carregando mapa"))
                    .Font(FCoreStyle::GetDefaultFontStyle("Regular",20))
                    .ColorAndOpacity(FSlateColor(FLinearColor(.96f,.88f,.72f)))
                ]
            ];
            ChildSlot
            [
                SNew(SBorder)
                .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.012f,.031f,.033f))
                .Padding(0.f)
                [
                    Background
                ]
            ];
        }

    private:
        FSlateBrush Brush;
    };
}

void UShadowGameInstance::Init()
{
    Super::Init();
    if (!IsRunningDedicatedServer() && !IsRunningCommandlet())
    {
        LoadLocalProfile();
        if (!FrontEndArt.IsNull()) LoadedFrontEndArt=FrontEndArt.LoadSynchronous();
        if (!MainMenuArt.IsNull()) LoadedMainMenuArt=MainMenuArt.LoadSynchronous();
        if (IsMoviePlayerEnabled())
            PreLoadMapHandle=FCoreUObjectDelegates::PreLoadMap.AddUObject(this,&UShadowGameInstance::BeginMapLoading);
    }
    if (GEngine)
    {
        NetworkFailureHandle=GEngine->OnNetworkFailure().AddUObject(this,&UShadowGameInstance::OnNetworkFailure);
        TravelFailureHandle=GEngine->OnTravelFailure().AddUObject(this,&UShadowGameInstance::OnTravelFailure);
    }
}

void UShadowGameInstance::BeginMapLoading(const FString&)
{
    if (const UWorld* World=GetWorld(); World && World->WorldType==EWorldType::PIE) return;
    IGameMoviePlayer* MoviePlayer=GetMoviePlayer();
    if (!MoviePlayer || MoviePlayer->IsMovieCurrentlyPlaying()) return;
    FLoadingScreenAttributes Attributes;
    Attributes.bAutoCompleteWhenLoadingCompletes=true;
    Attributes.bWaitForManualStop=false;
    Attributes.bMoviesAreSkippable=false;
    Attributes.WidgetLoadingScreen=SNew(SShadowMapLoading).Art(LoadedFrontEndArt.Get());
    MoviePlayer->SetupLoadingScreen(Attributes);
}

void UShadowGameInstance::Shutdown()
{
    if (PreLoadMapHandle.IsValid())
        FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadMapHandle);
    if (AuthRequest.IsValid())
    {
        AuthRequest->OnProcessRequestComplete().Unbind();
        AuthRequest->CancelRequest();
        AuthRequest.Reset();
    }
    ClearAuthSession();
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


namespace
{
    FString AuthBody(const FString& Username,const FString& Password,const FString* DisplayName)
    {
        TSharedRef<FJsonObject> Json=MakeShared<FJsonObject>();
        Json->SetStringField(TEXT("username"),Username);
        Json->SetStringField(TEXT("password"),Password);
        if (DisplayName) Json->SetStringField(TEXT("display_name"),*DisplayName);
        FString Body;
        auto Writer=TJsonWriterFactory<>::Create(&Body);
        FJsonSerializer::Serialize(Json,Writer);
        return Body;
    }
}

bool UShadowGameInstance::CanUseLocalAuth() const
{
    return GetWorld() && GetWorld()->GetNetMode()==NM_Standalone && !IsRunningDedicatedServer() && !IsRunningCommandlet();
}

bool UShadowGameInstance::HasAuthSession() const
{
    return !AccessToken.IsEmpty() && SessionExpiresAt>FDateTime::UtcNow().ToUnixTimestamp();
}

void UShadowGameInstance::ClearAuthSession()
{
    AccessToken.Reset();
    SessionExpiresAt=0;
    AccountName.Reset();
    AccountMatches=AccountWins=AccountEliminations=0;
}

void UShadowGameInstance::RegisterAccount(const FString& Username,const FString& Password,const FString& DisplayName)
{
    if (!CanUseLocalAuth() || IsAuthBusy() || HasAuthSession()) return;
    if (!UShadowLocalProfile::IsValidDisplayName(Username) || !UShadowLocalProfile::IsValidDisplayName(DisplayName) ||
        Password.Len()<12 || Password.Len()>128)
    {
        AuthStatus=TEXT("Usuario/apelido: 3-20 caracteres. Senha: 12-128.");
        return;
    }
    SendAuth(EShadowAuthAction::Register,AuthBody(Username,Password,&DisplayName));
}

void UShadowGameInstance::LoginAccount(const FString& Username,const FString& Password)
{
    if (!CanUseLocalAuth() || IsAuthBusy() || HasAuthSession()) return;
    if (!UShadowLocalProfile::IsValidDisplayName(Username) || Password.Len()<12 || Password.Len()>128)
    {
        AuthStatus=TEXT("Confira usuario e senha.");
        return;
    }
    ClearAuthSession();
    SendAuth(EShadowAuthAction::Login,AuthBody(Username,Password,nullptr));
}

void UShadowGameInstance::RefreshAccount()
{
    if (!CanUseLocalAuth() || IsAuthBusy()) return;
    if (!HasAuthSession()) { ClearAuthSession(); AuthStatus=TEXT("Sessao expirada. Entre novamente."); return; }
    SendAuth(EShadowAuthAction::Profile,FString());
}

void UShadowGameInstance::LogoutAccount()
{
    if (!CanUseLocalAuth() || IsAuthBusy()) return;
    if (!HasAuthSession()) { ClearAuthSession(); AuthStatus=TEXT("Sessao encerrada."); return; }
    SendAuth(EShadowAuthAction::Logout,FString());
}

void UShadowGameInstance::SendAuth(EShadowAuthAction Action,const FString& Body)
{
    if (!CanUseLocalAuth() || AuthRequest.IsValid()) return;
    // Fixed loopback endpoint: never send credentials to a player-provided URL.
    const TCHAR* Path=Action==EShadowAuthAction::Register?TEXT("/v1/register"):
        Action==EShadowAuthAction::Login?TEXT("/v1/login"):Action==EShadowAuthAction::Profile?TEXT("/v1/me"):TEXT("/v1/logout");
    AuthRequest=FHttpModule::Get().CreateRequest();
    AuthRequest->SetURL(FString(TEXT("http://127.0.0.1:8765"))+Path);
    AuthRequest->SetVerb(Action==EShadowAuthAction::Profile?TEXT("GET"):TEXT("POST"));
    AuthRequest->SetTimeout(12.f);
    AuthRequest->SetHeader(TEXT("Accept"),TEXT("application/json"));
    if (Action==EShadowAuthAction::Profile || Action==EShadowAuthAction::Logout)
        AuthRequest->SetHeader(TEXT("Authorization"),TEXT("Bearer ")+AccessToken);
    if (!Body.IsEmpty())
    {
        AuthRequest->SetHeader(TEXT("Content-Type"),TEXT("application/json"));
        AuthRequest->SetContentAsString(Body);
    }
    AuthStatus=TEXT("Aguardando servico local...");
    AuthRequest->OnProcessRequestComplete().BindUObject(this,&UShadowGameInstance::OnAuthComplete,Action);
    if (!AuthRequest->ProcessRequest())
    {
        AuthRequest.Reset();
        if (Action==EShadowAuthAction::Logout) ClearAuthSession();
        AuthStatus=TEXT("Nao foi possivel iniciar a conexao local.");
    }
}

void UShadowGameInstance::OnAuthComplete(FHttpRequestPtr Request,FHttpResponsePtr Response,bool bSuccess,EShadowAuthAction Action)
{
    if (Request!=AuthRequest) return;
    AuthRequest.Reset();
    const int32 Code=Response.IsValid()?Response->GetResponseCode():0;
    if (Action==EShadowAuthAction::Logout)
    {
        ClearAuthSession();
        AuthStatus=bSuccess && Code==200?TEXT("Sessao encerrada."):TEXT("Sessao local encerrada; revogacao nao confirmada.");
        return;
    }
    if (!bSuccess || !Response.IsValid())
    {
        AuthStatus=TEXT("API indisponivel. Inicie python backend/server.py.");
        return;
    }
    if (Code==401)
    {
        ClearAuthSession();
        AuthStatus=TEXT("Credenciais ou sessao invalidas.");
        return;
    }
    if (Code!=200 && Code!=201)
    {
        AuthStatus=Code==409?TEXT("Cadastro indisponivel. Escolha outro usuario."):
            Code==429?TEXT("Muitas tentativas. Tente novamente em um minuto."):TEXT("Solicitacao recusada pelo servico local.");
        return;
    }
    TSharedPtr<FJsonObject> Json;
    if (Response->GetContent().Num()>16384 ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Response->GetContentAsString()),Json) || !Json.IsValid())
    {
        AuthStatus=TEXT("Resposta invalida do servico local.");
        return;
    }
    if (Action==EShadowAuthAction::Register)
    {
        AuthStatus=TEXT("Cadastro concluido. Pressione F1 e entre.");
        return;
    }
    if (Action==EShadowAuthAction::Login)
    {
        FString Token;
        double Expiry=0;
        bool bValid=Json->TryGetStringField(TEXT("access_token"),Token) && Token.Len()==43 &&
            Json->TryGetNumberField(TEXT("expires_at"),Expiry) && FMath::IsFinite(Expiry);
        for (TCHAR C : Token)
            if (!((C>='A' && C<='Z') || (C>='a' && C<='z') || (C>='0' && C<='9') || C=='-' || C=='_')) bValid=false;
        const int64 Now=FDateTime::UtcNow().ToUnixTimestamp();
        if (!bValid || Expiry<=static_cast<double>(Now) || Expiry>static_cast<double>(Now+43260))
        {
            AuthStatus=TEXT("Sessao invalida recebida.");
            return;
        }
        AccessToken=MoveTemp(Token);
        SessionExpiresAt=static_cast<int64>(Expiry);
        RefreshAccount();
        return;
    }
    FString Name;
    double Matches=0,Wins=0,Kills=0;
    if (!Json->TryGetStringField(TEXT("display_name"),Name) || !UShadowLocalProfile::IsValidDisplayName(Name) ||
        !Json->TryGetNumberField(TEXT("matches"),Matches) || !Json->TryGetNumberField(TEXT("wins"),Wins) ||
        !Json->TryGetNumberField(TEXT("eliminations"),Kills) ||
        !FMath::IsFinite(Matches) || !FMath::IsFinite(Wins) || !FMath::IsFinite(Kills) ||
        Matches<0 || Matches>1000000000 || Wins<0 || Wins>Matches || Kills<0 || Kills>1000000000)
    {
        AuthStatus=TEXT("Perfil invalido recebido.");
        return;
    }
    AccountName=MoveTemp(Name);
    AccountMatches=static_cast<int32>(Matches);
    AccountWins=static_cast<int32>(Wins);
    AccountEliminations=static_cast<int32>(Kills);
    AuthStatus=TEXT("Conta local autenticada.");
}
