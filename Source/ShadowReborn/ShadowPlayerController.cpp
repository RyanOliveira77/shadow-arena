#include "ShadowPlayerController.h"
#include "ShadowPlayerState.h"
#include "ShadowHero.h"
#include "ShadowInventoryLayout.h"
#include "ShadowGameMode.h"
#include "ShadowGameState.h"
#include "ShadowMatchConfirmation.h"
#include "ShadowOfflineMenuLayout.h"
#include "ShadowGameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/NetDriver.h"
#include "GameFramework/PlayerInput.h"
#include "Common/UdpSocketBuilder.h"
#include "Interfaces/IPv4/IPv4Endpoint.h"
#include "Sockets.h"
#include "IPAddress.h"
#include "SocketSubsystem.h"
#include "HAL/PlatformTime.h"

bool AShadowPlayerController::CanChangeNetworkLobby()
{
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!HasAuthority() || !Mode || !Mode->IsNetworkLobby() ||
        Mode->HasMatchStarted() || Mode->IsMatchConfirmationOpen()) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextLobbyRequest) return false;
    NextLobbyRequest=Now+.15;
    return true;
}

void AShadowPlayerController::ServerSelectLobbyClass_Implementation(int32 Index)
{
    if (Index<0 || Index>4 || !CanChangeNetworkLobby()) return;
    if (AShadowPlayerState* State=GetPlayerState<AShadowPlayerState>()) State->SelectLobbyClass(Index);
}

void AShadowPlayerController::ServerToggleLobbyReady_Implementation()
{
    if (!CanChangeNetworkLobby()) return;
    if (AShadowPlayerState* State=GetPlayerState<AShadowPlayerState>()) State->ToggleReady();
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>()) Mode->TryStartNetworkMatch();
}

void AShadowPlayerController::ServerRespondToMatchConfirmation_Implementation(const FGuid& ConfirmationId,bool bAccept)
{
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>())
        Mode->RespondToMatchConfirmation(this,ConfirmationId,bAccept);
}

bool AShadowPlayerController::IsValidRoomCode(const FString& Code)
{
    if (Code.Len()<6 || Code.Len()>32) return false;
    for (TCHAR C : Code)
        if (!((C>='A' && C<='Z') || (C>='a' && C<='z') || (C>='0' && C<='9') || C=='-' || C=='_')) return false;
    return true;
}

void AShadowPlayerController::ShadowHost() { HostWithCode(FString()); }
void AShadowPlayerController::ShadowHostProtected(const FString& Code)
{
    if (!IsValidRoomCode(Code)) { ClientMessage(TEXT("Codigo: 6 a 32 letras, numeros, hifen ou sublinhado.")); return; }
    HostWithCode(Code);
}

void AShadowPlayerController::HostWithCode(const FString& Code)
{
    if (!IsLocalController() || GetNetMode()!=NM_Standalone) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode || Mode->HasMatchStarted()) return;
    if (UShadowGameInstance* Instance=Cast<UShadowGameInstance>(GetGameInstance())) Instance->ClearConnectionNotice();
    FString Options=TEXT("listen?ShadowRoom=1");
    if (!Code.IsEmpty()) Options+=TEXT("?ShadowCode=")+Code;
    UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this,true)),true,Options);
}

void AShadowPlayerController::ShadowJoin(const FString& Address) { JoinWithCode(Address,FString()); }
void AShadowPlayerController::ShadowJoinProtected(const FString& Address,const FString& Code)
{
    if (!IsValidRoomCode(Code)) { ClientMessage(TEXT("Codigo invalido.")); return; }
    JoinWithCode(Address,Code);
}

void AShadowPlayerController::JoinWithCode(const FString& Address,const FString& Code)
{
    if (!IsLocalController() || GetNetMode()!=NM_Standalone || Address.IsEmpty() || Address.Len()>128) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode || Mode->HasMatchStarted()) return;
    for (TCHAR C : Address)
        if (!(FChar::IsAlnum(C) || C==TEXT('.') || C==TEXT('-') || C==TEXT(':'))) return;
    if (UShadowGameInstance* Instance=Cast<UShadowGameInstance>(GetGameInstance())) Instance->ClearConnectionNotice();
    const FString URL=Code.IsEmpty()?Address:Address+TEXT("?ShadowCode=")+Code;
    ClientTravel(URL,TRAVEL_Absolute);
}

void AShadowPlayerController::ServerRequestRematch_Implementation()
{
    // Only the local listen-server host may reset the completed round.
    if (!IsLocalController() || GetNetMode()!=NM_ListenServer) return;
    if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>())
        Mode->ReturnNetworkPlayersToLobby();
}

void AShadowPlayerController::LeaveNetworkLobby()
{
    if (!IsLocalController() || GetNetMode()==NM_Standalone) return;
    UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this,true)),true);
}


namespace
{
    constexpr int32 DiscoveryPort=7778;
    constexpr int32 MaxRooms=32;
    constexpr int32 MaxDatagram=256;

    bool SendDiscovery(FSocket* Socket,const FString& Message,const FInternetAddr& Destination)
    {
        if (!Socket) return false;
        FTCHARToUTF8 Bytes(*Message);
        int32 Sent=0;
        return Socket->SendTo(reinterpret_cast<const uint8*>(Bytes.Get()),Bytes.Length(),Sent,Destination)
            && Sent==Bytes.Length();
    }

    bool IsDigits(const FString& S)
    {
        if (S.IsEmpty() || S.Len()>5) return false;
        for (TCHAR C : S) if (C<'0' || C>'9') return false;
        return true;
    }

    bool IsNonce(const FString& S)
    {
        if (S.Len()!=32) return false;
        for (TCHAR C : S)
            if (!((C>='0' && C<='9') || (C>='a' && C<='f') || (C>='A' && C<='F'))) return false;
        return true;
    }
}

bool AShadowPlayerController::IsRoomBrowserOpen() const
{
    if (!IsLocalController() || GetNetMode()!=NM_Standalone || !GetWorld()) return false;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    return Mode && Mode->GetMenuScreen()==EShadowMenuScreen::Online && !Mode->HasMatchStarted();
}

void AShadowPlayerController::CloseDiscoverySocket()
{
    if (DiscoverySocket)
    {
        DiscoverySocket->Close();
        if (ISocketSubsystem* Subsystem=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM))
            Subsystem->DestroySocket(DiscoverySocket);
        DiscoverySocket=nullptr;
    }
}

void AShadowPlayerController::PawnLeavingGame()
{
    // The base controller destroys the pawn before the game mode receives Logout.
    if (UWorld* World=GetWorld())
        if (AShadowGameMode* Mode=World->GetAuthGameMode<AShadowGameMode>())
            Mode->HandleLeavingPawn(Cast<AShadowHero>(GetPawn()));
    Super::PawnLeavingGame();
}

void AShadowPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    CloseDiscoverySocket();
    TypedCode.Reset();
    CloseAccountMenu();
    Super::EndPlay(EndPlayReason);
}

void AShadowPlayerController::StopRoomSearch()
{
    CloseDiscoverySocket();
    SearchEnds=0.0;
    SearchNonce.Reset();
    CodeEntry=EShadowCodeEntry::None;
    TypedCode.Reset();
    PendingJoinAddress.Reset();
}

void AShadowPlayerController::StartRoomSearch()
{
    if (!IsRoomBrowserOpen()) return;
    StopRoomSearch();
    Rooms.Reset();
    SelectedRoom=0;
    DiscoverySocket=FUdpSocketBuilder(TEXT("ShadowLanSearch")).AsNonBlocking().WithBroadcast()
        .BoundToAddress(FIPv4Address::Any).BoundToPort(0);
    if (!DiscoverySocket)
    {
        BrowserStatus=TEXT("Falha ao abrir busca LAN. Verifique firewall.");
        return;
    }
    SearchNonce=FGuid::NewGuid().ToString(EGuidFormats::Digits);
    SearchEnds=FPlatformTime::Seconds()+2.5;
    NextProbeAt=0.0;
    BrowserStatus=TEXT("Buscando salas na rede local...");
}

void AShadowPlayerController::SendRoomProbe()
{
    ISocketSubsystem* Subsystem=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if (!Subsystem || !DiscoverySocket) return;
    auto Address=Subsystem->CreateInternetAddr();
    Address->SetBroadcastAddress();
    Address->SetPort(DiscoveryPort);
    const FString Message=TEXT("SR19Q|")+SearchNonce;
    SendDiscovery(DiscoverySocket,Message,*Address);
    bool bValid=false;
    Address->SetIp(TEXT("127.0.0.1"),bValid);
    if (bValid) SendDiscovery(DiscoverySocket,Message,*Address);
}

void AShadowPlayerController::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!IsLocalController()) return;
    if (FeedbackPawn.Get()!=GetPawn())
    {
        CombatFeedback.Reset();
        FeedbackPawn=GetPawn();
    }
    const float FeedbackNow=static_cast<float>(GetWorld()->GetTimeSeconds());
    CombatFeedback.RemoveAll([FeedbackNow](const FShadowCombatFeedback& Event)
    { return FeedbackNow-Event.CreatedAt>=ShadowFeedbackRules::Lifetime; });
    if (bInventoryOpen)
    {
        const AShadowHero* Hero=Cast<AShadowHero>(GetPawn());
        if (!Hero || !Hero->CanManageInventory()) SetInventoryOpen(false);
    }
    UpdateMenuCursor();
    if (bAccountMenuOpen && !IsMainMenuOpen()) CloseAccountMenu();
    const bool bOpen=IsRoomBrowserOpen();
    if (bOpen && !bBrowserWasOpen) StartRoomSearch();
    if (!bOpen && bBrowserWasOpen && GetNetMode()==NM_Standalone) StopRoomSearch();
    bBrowserWasOpen=bOpen;
    TickLanDiscovery();
}

void AShadowPlayerController::TickLanDiscovery()
{
    const bool bHost=GetNetMode()==NM_ListenServer && HasAuthority();
    AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (bHost && !bAdvertiseAttempted)
    {
        bAdvertiseAttempted=true;
        DiscoverySocket=FUdpSocketBuilder(TEXT("ShadowLanHost")).AsNonBlocking()
            .BoundToAddress(FIPv4Address::Any).BoundToPort(DiscoveryPort);
        if (!DiscoverySocket) UE_LOG(LogTemp,Warning,TEXT("LAN discovery port 7778 unavailable; direct IP remains available."));
    }
    if (!DiscoverySocket) return;
    const double Now=FPlatformTime::Seconds();
    if (!bHost)
    {
        if (!IsRoomBrowserOpen()) { StopRoomSearch(); return; }
        if (Now>=SearchEnds)
        {
            CloseDiscoverySocket();
            SearchNonce.Reset();
            if (CodeEntry==EShadowCodeEntry::None)
                BrowserStatus=Rooms.IsEmpty()?TEXT("Nenhuma sala encontrada. R para buscar novamente."):
                    FString::Printf(TEXT("%d sala(s) encontrada(s)."),Rooms.Num());
            return;
        }
        if (Now>=NextProbeAt) { SendRoomProbe(); NextProbeAt=Now+.65; }
    }
    ISocketSubsystem* Subsystem=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if (!Subsystem) return;
    auto Sender=Subsystem->CreateInternetAddr();
    for (int32 I=0;I<32;++I)
    {
        uint32 Pending=0;
        if (!DiscoverySocket->HasPendingData(Pending)) break;
        uint8 Buffer[MaxDatagram+1]={};
        int32 Read=0;
        if (!DiscoverySocket->RecvFrom(Buffer,MaxDatagram,Read,*Sender)) break;
        if (Read<=0 || Read>=MaxDatagram) continue;
        bool bAscii=true;
        for (int32 J=0;J<Read;++J) if (Buffer[J]<32 || Buffer[J]>126) { bAscii=false; break; }
        if (!bAscii) continue;
        Buffer[Read]=0;
        const FString Message(UTF8_TO_TCHAR(reinterpret_cast<const char*>(Buffer)));
        TArray<FString> Parts;
        Message.ParseIntoArray(Parts,TEXT("|"),false);
        if (bHost)
        {
            if (!Mode || Mode->HasMatchStarted() || Mode->IsMatchConfirmationOpen() ||
                Mode->GetNumPlayers()>=AShadowGameMode::NetworkLobbyCapacity ||
                Parts.Num()!=2 || Parts[0]!=TEXT("SR19Q") || !IsNonce(Parts[1])) continue;
            UNetDriver* Driver=GetWorld()->GetNetDriver();
            if (!Driver) continue;
            FString HostPart,PortPart;
            if (!Driver->LowLevelGetNetworkNumber().Split(TEXT(":"),&HostPart,&PortPart,ESearchCase::CaseSensitive,ESearchDir::FromEnd)) continue;
            if (!IsDigits(PortPart)) continue;
            const int32 Port=FCString::Atoi(*PortPart);
            if (Port<1 || Port>65535) continue;
            const FString Reply=FString::Printf(TEXT("SR19R|%s|%d|%d|%d|%d"),*Parts[1],Port,
                Mode->GetNumPlayers(),Mode->IsRoomProtected()?1:0,Mode->GetNetworkFillTarget());
            SendDiscovery(DiscoverySocket,Reply,*Sender);
            continue;
        }
        if (Parts.Num()!=6 || Parts[0]!=TEXT("SR19R") || Parts[1]!=SearchNonce) continue;
        if (!IsDigits(Parts[2]) || !IsDigits(Parts[3]) || !IsDigits(Parts[4]) || !IsDigits(Parts[5])) continue;
        const int32 Port=FCString::Atoi(*Parts[2]),Humans=FCString::Atoi(*Parts[3]);
        const int32 Protected=FCString::Atoi(*Parts[4]),Fill=FCString::Atoi(*Parts[5]);
        if (Port<1 || Port>65535 || Humans<1 || Humans>=8 || Protected>1 ||
            !(Fill==0 || Fill==10 || Fill==20 || Fill==30 || Fill==40)) continue;
        const FString Address=FString::Printf(TEXT("%s:%d"),*Sender->ToString(false),Port);
        FShadowLanRoom* Room=Rooms.FindByPredicate([&Address](const FShadowLanRoom& R){return R.Address==Address;});
        if (!Room)
        {
            if (Rooms.Num()>=MaxRooms) continue;
            Room=&Rooms.AddDefaulted_GetRef();
        }
        Room->Address=Address;
        Room->Humans=Humans;
        Room->FillTarget=Fill;
        Room->bProtected=Protected!=0;
    }
}

void AShadowPlayerController::JoinSelectedRoom()
{
    if (!Rooms.IsValidIndex(SelectedRoom)) { BrowserStatus=TEXT("Selecione uma sala ou pressione R."); return; }
    const FShadowLanRoom Room=Rooms[SelectedRoom];
    if (Room.bProtected)
    {
        CodeEntry=EShadowCodeEntry::Join;
        PendingJoinAddress=Room.Address;
        TypedCode.Reset();
        BrowserStatus=TEXT("Digite o codigo e confirme.");
    }
    else
    {
        BrowserStatus=TEXT("Conectando...");
        StopRoomSearch();
        JoinWithCode(Room.Address,FString());
    }
}

void AShadowPlayerController::UpdateMenuCursor()
{
    if (!IsLocalController() || !GetWorld()) return;
    const AShadowGameState* State=GetWorld()->GetGameState<AShadowGameState>();
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const bool bOfflineMenu=GetNetMode()==NM_Standalone && Mode && !bAccountMenuOpen &&
        (Mode->GetMenuScreen()==EShadowMenuScreen::Main || Mode->GetMenuScreen()==EShadowMenuScreen::Lobby);
    const bool bConfirming=State && State->GetSnapshot().Phase==EShadowMatchPhase::Confirming;
    const bool bOpen=bOfflineMenu || bConfirming || bInventoryOpen;
    if (bOpen==bMenuCursorActive) return;
    bMenuCursorActive=bOpen;
    bShowMouseCursor=bOpen;
    SetIgnoreLookInput(bOpen);
    if (bOpen)
    {
        if (AShadowHero* Hero=Cast<AShadowHero>(GetPawn())) Hero->ReleaseHeldInputs();
        FInputModeGameAndUI InputMode;
        InputMode.SetHideCursorDuringCapture(false);
        InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        SetInputMode(InputMode);
    }
    else
    {
        FInputModeGameOnly InputMode;
        SetInputMode(InputMode);
    }
}

bool AShadowPlayerController::HandleMatchConfirmationInput(const FInputKeyEventArgs& Params)
{
    if (!IsLocalController() || !GetWorld()) return false;
    const AShadowGameState* State=GetWorld()->GetGameState<AShadowGameState>();
    if (!State || State->GetSnapshot().Phase!=EShadowMatchPhase::Confirming) return false;
    const FShadowMatchSnapshot& Match=State->GetSnapshot();
    const bool bClick=Params.Key==EKeys::LeftMouseButton;
    if (!bClick && Params.Key!=EKeys::Enter && Params.Key!=EKeys::Escape) return false;

    if (Params.Event!=IE_Pressed) return true;
    const AShadowPlayerState* LocalPlayerState=GetPlayerState<AShadowPlayerState>();
    if (!LocalPlayerState || LocalPlayerState->HasAcceptedMatchConfirmation(Match.ConfirmationId) ||
        !ShadowMatchConfirmation::CanRespond(Match.ConfirmationId,Match.ConfirmationId,
            State->GetServerWorldTimeSeconds(),Match.ConfirmationDeadline)) return true;
    if (!bClick)
    {
        ServerRespondToMatchConfirmation(Match.ConfirmationId,Params.Key==EKeys::Enter);
        return true;
    }

    int32 Width=0,Height=0;
    float MouseX,MouseY;
    GetViewportSize(Width,Height);
    if (GetMousePosition(MouseX,MouseY))
    {
        const FBox2D Panel=ShadowMatchConfirmation::Panel(Width,Height);
        const FVector2D Mouse(MouseX,MouseY);
        if (ShadowMatchConfirmation::Button(Panel,true).IsInside(Mouse))
            ServerRespondToMatchConfirmation(Match.ConfirmationId,true);
        else if (ShadowMatchConfirmation::Button(Panel,false).IsInside(Mouse))
            ServerRespondToMatchConfirmation(Match.ConfirmationId,false);
    }
    return true;
}

void AShadowPlayerController::SetInventoryOpen(bool bOpen)
{
    if (!IsLocalController() || bInventoryOpen==bOpen) return;
    bInventoryOpen=bOpen;
    if (bOpen) InventorySelection=0;
    UpdateMenuCursor();
}

bool AShadowPlayerController::HandleOfflineMenuClick(const FInputKeyEventArgs& Params)
{
    if (Params.Key!=EKeys::LeftMouseButton || GetNetMode()!=NM_Standalone ||
        !IsLocalController() || !GetWorld() || bAccountMenuOpen) return false;
    AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode) return false;
    const EShadowMenuScreen Screen=Mode->GetMenuScreen();
    if (Screen!=EShadowMenuScreen::Main && Screen!=EShadowMenuScreen::Lobby) return false;
    if (Params.Event!=IE_Pressed) return true;

    int32 Width=0,Height=0;
    float MouseX,MouseY;
    GetViewportSize(Width,Height);
    if (!GetMousePosition(MouseX,MouseY)) return true;
    const FVector2D Mouse(MouseX,MouseY);
    using namespace ShadowOfflineMenuLayout;
    if (Screen==EShadowMenuScreen::Main)
    {
        if (MainButton(Width,Height,0).IsInside(Mouse)) Mode->MenuConfirm();
        else if (MainButton(Width,Height,1).IsInside(Mouse)) Mode->MenuOnline();
        else if (MainButton(Width,Height,2).IsInside(Mouse)) Mode->MenuControls();
        else if (MainButton(Width,Height,3).IsInside(Mouse)) OpenAccountMenu();
    }
    else
    {
        for (int32 Index=0;Index<5;++Index)
            if (ClassButton(Width,Height,Index).IsInside(Mouse))
            {
                Mode->MenuChooseClass(Index);
                return true;
            }
        if (LobbyButton(Width,Height,0).IsInside(Mouse)) Mode->MenuConfirm();
        else if (LobbyButton(Width,Height,1).IsInside(Mouse)) Mode->MenuBack();
    }
    UpdateMenuCursor();
    return true;
}

bool AShadowPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
    if (HandleMatchConfirmationInput(Params) || HandleOfflineMenuClick(Params)) return true;
    AShadowHero* Hero=Cast<AShadowHero>(GetPawn());
    if (!Hero || !Hero->CanManageInventory()) SetInventoryOpen(false);
    else
    {
        if (Params.Event==IE_Pressed && Params.Key==EKeys::I)
        {
            SetInventoryOpen(!bInventoryOpen);
            return true;
        }
        if (bInventoryOpen)
        {
            const bool bMouse=Params.Key==EKeys::LeftMouseButton || Params.Key==EKeys::RightMouseButton;
            if (Params.Event==IE_Pressed)
            {
                InventorySelection=FMath::Clamp(InventorySelection,0,FMath::Max(0,Hero->Inventory.Num()-1));
                if (Params.Key==EKeys::Escape) { SetInventoryOpen(false); return true; }
                if (Params.Key==EKeys::Up || Params.Key==EKeys::Down)
                {
                    InventorySelection=FMath::Clamp(InventorySelection+(Params.Key==EKeys::Down?1:-1),0,FMath::Max(0,Hero->Inventory.Num()-1));
                    return true;
                }
                if (Params.Key==EKeys::Enter || Params.Key==EKeys::X)
                {
                    Hero->RequestInventoryAction(InventorySelection,Params.Key==EKeys::X);
                    return true;
                }
                if (bMouse)
                {
                    float MX=0.f,MY=0.f;
                    int32 W=0,H=0;
                    GetViewportSize(W,H);
                    if (W>0 && H>0 && GetMousePosition(MX,MY))
                    {
                        const FShadowInventoryLayout L(static_cast<float>(W),static_cast<float>(H));
                        const int32 Row=L.HitRow(MX,MY,Hero->Inventory.Num());
                        if (Row!=INDEX_NONE)
                        {
                            InventorySelection=Row;
                            if (Params.Key==EKeys::RightMouseButton) Hero->RequestInventoryAction(Row,false);
                        }
                        else if (Params.Key==EKeys::LeftMouseButton)
                        {
                            const int32 Button=L.HitButton(MX,MY);
                            if (Button==2) SetInventoryOpen(false);
                            else if (Button>=0 && Hero->Inventory.IsValidIndex(InventorySelection))
                                Hero->RequestInventoryAction(InventorySelection,Button==1);
                        }
                    }
                }
            }
            if (bMouse) return true;
        }
    }
    if (bAccountMenuOpen && IsMainMenuOpen()) return HandleAccountKey(Params);
    if (IsMainMenuOpen() && Params.Key==EKeys::F8 && Params.Event==IE_Pressed)
    {
        OpenAccountMenu();
        return true;
    }
    if (!IsRoomBrowserOpen()) return Super::InputKey(Params);
    const FKey Key=Params.Key;
    if (Key==EKeys::LeftShift || Key==EKeys::RightShift) return Super::InputKey(Params);
    if (Params.Event!=IE_Pressed) return Super::InputKey(Params);
    if (CodeEntry!=EShadowCodeEntry::None)
    {
        if (Key==EKeys::Escape)
        {
            CodeEntry=EShadowCodeEntry::None; TypedCode.Reset(); PendingJoinAddress.Reset();
            BrowserStatus=TEXT("Entrada de codigo cancelada.");
            return true;
        }
        if (Key==EKeys::BackSpace)
        {
            if (!TypedCode.IsEmpty()) TypedCode.LeftChopInline(1);
            return true;
        }
        if (Key==EKeys::Enter)
        {
            if (!IsValidRoomCode(TypedCode)) { BrowserStatus=TEXT("Use 6 a 32 caracteres."); return true; }
            const FString Code=TypedCode, Address=PendingJoinAddress;
            const EShadowCodeEntry Entry=CodeEntry;
            StopRoomSearch();
            BrowserStatus=TEXT("Conectando...");
            if (Entry==EShadowCodeEntry::Host) HostWithCode(Code); else JoinWithCode(Address,Code);
            return true;
        }
        const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        if (TypedCode.Len()<32)
        {
            for (int32 I=0;I<10;++I) if (Key==Digits[I]) { TypedCode.AppendChar(static_cast<TCHAR>('0'+I)); return true; }
            const FString Name=Key.GetFName().ToString();
            const bool bShift=IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
            if (Name.Len()==1 && Name[0]>='A' && Name[0]<='Z') TypedCode.AppendChar(bShift?Name[0]:static_cast<TCHAR>(Name[0]-'A'+'a'));
            else if (Name==TEXT("Hyphen") || Name==TEXT("Minus")) TypedCode.AppendChar(bShift?'_':'-');
        }
        return true;
    }
    if (Key==EKeys::R) { StartRoomSearch(); return true; }
    if (Key==EKeys::H) { StopRoomSearch(); ShadowHost(); return true; }
    if (Key==EKeys::P) { CodeEntry=EShadowCodeEntry::Host; TypedCode.Reset(); BrowserStatus=TEXT("Escolha um codigo de acesso."); return true; }
    if (Key==EKeys::Up || Key==EKeys::Down)
    {
        if (!Rooms.IsEmpty()) SelectedRoom=FMath::Clamp(SelectedRoom+(Key==EKeys::Down?1:-1),0,Rooms.Num()-1);
        return true;
    }
    if (Key==EKeys::Enter) { JoinSelectedRoom(); return true; }
    if (Key==EKeys::Escape)
    {
        StopRoomSearch();
        if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>()) Mode->MenuBack();
        return true;
    }
    return Super::InputKey(Params);
}


void AShadowPlayerController::ShadowProfileName(const FString& Name)
{
    if (!IsLocalController() || GetNetMode()!=NM_Standalone) return;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (!Mode || Mode->HasMatchStarted()) return;
    UShadowGameInstance* Instance=Cast<UShadowGameInstance>(GetGameInstance());
    const bool bSaved=Instance && Instance->SetLocalDisplayName(Name);
    ClientMessage(bSaved?TEXT("Apelido local salvo."):TEXT("Nao salvo. Use Standalone, 3-20 letras/numeros/hifen/sublinhado."));
}


bool AShadowPlayerController::IsMainMenuOpen() const
{
    if (!IsLocalController() || !GetWorld() || GetNetMode()!=NM_Standalone) return false;
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    return Mode && Mode->GetMenuScreen()==EShadowMenuScreen::Main;
}

void AShadowPlayerController::OpenAccountMenu()
{
    bAccountMenuOpen=true;
    bRegisterMode=false;
    AccountField=0;
    bAccountShift=false;
    UpdateMenuCursor();
}

void AShadowPlayerController::CloseAccountMenu()
{
    bAccountMenuOpen=false;
    bAccountShift=false;
    AccountPassword.Reset();
    AccountUsername.Reset();
    AccountDisplayName.Reset();
    AccountField=0;
}

bool AShadowPlayerController::HandleAccountKey(const FInputKeyEventArgs& Params)
{
    UShadowGameInstance* Instance=Cast<UShadowGameInstance>(GetGameInstance());
    if (!Instance) { CloseAccountMenu(); return true; }
    const FKey Key=Params.Key;
    if (Key==EKeys::LeftShift || Key==EKeys::RightShift)
    {
        bAccountShift=Params.Event==IE_Pressed || Params.Event==IE_Repeat;
        return true;
    }
    if (Params.Event!=IE_Pressed && Params.Event!=IE_Repeat) return true;
    if (Key==EKeys::Escape || Key==EKeys::F8) { CloseAccountMenu(); return true; }
    if (Instance->IsAuthBusy()) return true;
    if (Instance->HasAuthSession())
    {
        AccountPassword.Reset();
        if (Key==EKeys::F3) Instance->RefreshAccount();
        else if (Key==EKeys::F4) Instance->LogoutAccount();
        return true;
    }
    if (Key==EKeys::F1 || Key==EKeys::F2)
    {
        bRegisterMode=Key==EKeys::F2;
        AccountPassword.Reset();
        AccountField=0;
        return true;
    }
    if (Key==EKeys::Tab)
    {
        AccountField=(AccountField+1)%(bRegisterMode?3:2);
        return true;
    }
    if (Key==EKeys::Enter)
    {
        if (bRegisterMode) Instance->RegisterAccount(AccountUsername,AccountPassword,AccountDisplayName);
        else Instance->LoginAccount(AccountUsername,AccountPassword);
        AccountPassword.Reset();
        return true;
    }
    FString& Field=AccountField==0?AccountUsername:AccountField==1?AccountPassword:AccountDisplayName;
    if (Key==EKeys::BackSpace)
    {
        if (!Field.IsEmpty()) Field.LeftChopInline(1);
        return true;
    }
    if (Field.Len()>=(AccountField==1?128:20)) return true;
    const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    for (int32 I=0;I<10;++I) if (Key==Digits[I]) { Field.AppendChar(static_cast<TCHAR>('0'+I)); return true; }
    const FString Name=Key.GetFName().ToString();
    if (Name.Len()==1 && Name[0]>='A' && Name[0]<='Z')
        Field.AppendChar(bAccountShift?Name[0]:static_cast<TCHAR>(Name[0]-'A'+'a'));
    else if (Name==TEXT("Hyphen") || Name==TEXT("Minus"))
        Field.AppendChar(bAccountShift?'_':'-');
    return true;
}

void AShadowPlayerController::ClientCombatFeedback_Implementation(float Amount,FVector Position,FVector Origin,uint8 Style,uint8 ClassIndex,bool bCritical,bool bIncoming)
{
    if (!IsLocalController() || !GetWorld() || !ShadowFeedbackRules::IsValidEvent(Amount,Position,Origin,Style,ClassIndex)) return;
    if (FeedbackPawn.Get()!=GetPawn())
    {
        CombatFeedback.Reset();
        FeedbackPawn=GetPawn();
    }
    if (CombatFeedback.Num()>=ShadowFeedbackRules::MaxEvents) CombatFeedback.RemoveAt(0);
    FShadowCombatFeedback Event;
    Event.Amount=Amount;
    Event.Position=Position;
    Event.Origin=Origin;
    Event.CreatedAt=static_cast<float>(GetWorld()->GetTimeSeconds());
    Event.Style=Style;
    Event.ClassIndex=ClassIndex;
    Event.bCritical=bCritical && Amount>0.f;
    Event.bIncoming=bIncoming;
    CombatFeedback.Add(Event);
}
