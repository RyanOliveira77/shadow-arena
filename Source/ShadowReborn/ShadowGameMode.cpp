#include "ShadowGameMode.h"
#include "ShadowMatchConfirmation.h"
#include "ShadowGameState.h"
#include "ShadowGameInstance.h"
#include "ShadowPlayerState.h"
#include "ShadowPlayerController.h"
#include "ShadowHero.h"
#include "ShadowHUD.h"
#include "ShadowArena.h"
#include "ShadowLegendaryChest.h"
#include "ShadowLoot.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "ShadowTrainingTarget.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AShadowGameMode::AShadowGameMode()
{
    DefaultPawnClass = AShadowHero::StaticClass();
    HUDClass = AShadowHUD::StaticClass();
    GameStateClass = AShadowGameState::StaticClass();
    PlayerStateClass = AShadowPlayerState::StaticClass();
    PlayerControllerClass = AShadowPlayerController::StaticClass();
}

void AShadowGameMode::InitGame(const FString& MapName,const FString& Options,FString& ErrorMessage)
{
    Super::InitGame(MapName,Options,ErrorMessage);
    if (!ErrorMessage.IsEmpty()) return;
    if (UGameplayStatics::HasOption(Options,TEXT("ShadowCode")))
    {
        const FString Code=UGameplayStatics::ParseOption(Options,TEXT("ShadowCode"));
        if (!AShadowPlayerController::IsValidRoomCode(Code))
        {
            ErrorMessage=TEXT("Codigo de sala invalido.");
            return;
        }
        RoomCode=Code;
    }
    if (GetNetMode()==NM_DedicatedServer)
    {
        MinimumHumans=FMath::Clamp(UGameplayStatics::GetIntOption(Options,TEXT("MinHumans"),2),2,NetworkLobbyCapacity);
        const int32 Fill=UGameplayStatics::GetIntOption(Options,TEXT("Fill"),10);
        NetworkFillTarget=(Fill==0 || Fill==10 || Fill==20 || Fill==30 || Fill==40)?Fill:10;
        DedicatedRematchDelay=static_cast<float>(FMath::Clamp(UGameplayStatics::GetIntOption(Options,TEXT("RematchDelay"),15),5,60));
    }
}

void AShadowGameMode::StartPlay()
{
    Super::StartPlay();
    if (GetNetMode()==NM_DedicatedServer)
    {
        UE_LOG(LogTemp,Display,TEXT("Shadow dedicated lobby: minHumans=%d fill=%d rematchDelay=%.0f"),MinimumHumans,NetworkFillTarget,DedicatedRematchDelay);
        GetWorldTimerManager().SetTimer(DedicatedLifecycleTimer,this,&AShadowGameMode::TickDedicatedLifecycle,1.f,true);
    }
    if (IsNetworkLobby()) return;
    if (UGameplayStatics::HasOption(OptionsString,TEXT("Lobby")))
    {
        MenuScreen=EShadowMenuScreen::Lobby;
        BotCount=FMath::Clamp(UGameplayStatics::GetIntOption(OptionsString,TEXT("Bots"),19),0,39);
        LobbyClass=FMath::Clamp(UGameplayStatics::GetIntOption(OptionsString,TEXT("HeroClass"),0),0,4);
    }
}

void AShadowGameMode::SpawnTrainingTarget()
{
    for (TActorIterator<AShadowTrainingTarget> It(GetWorld()); It; ++It) return;
    AShadowHero* Hero = Cast<AShadowHero>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Hero) return;
    const FVector Center = Hero->GetActorLocation()+Hero->GetActorForwardVector()*350.f;
    FHitResult Floor;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(Hero);
    if (!GetWorld()->LineTraceSingleByChannel(Floor,Center+FVector(0,0,160),Center-FVector(0,0,500),ECC_Visibility,Params)) return;
    const FVector Spawn = Floor.ImpactPoint+FVector(0,0,98);
    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding;
    GetWorld()->SpawnActor<AShadowTrainingTarget>(AShadowTrainingTarget::StaticClass(),Spawn,FRotator::ZeroRotator,SpawnParams);
}

void AShadowGameMode::BeginSelectedMatch()
{
    if (!HasAuthority() || bMatchStarted || IsNetworkLobby()) return;
    AShadowHero* Hero=Cast<AShadowHero>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!IsValid(Hero) || !Hero->bClassSelected) return;
    bMatchStarted=true;
    MenuScreen=EShadowMenuScreen::Match;
    StartArena();
}

void AShadowGameMode::StartArena()
{
    AShadowHero* Hero=Cast<AShadowHero>(UGameplayStatics::GetPlayerPawn(this,0));
    if (!Hero)
    {
        if (++SpawnAttempts<120)
            GetWorld()->GetTimerManager().SetTimerForNextTick(this,&AShadowGameMode::StartArena);
        return;
    }
    if (!bGenerateMedievalArena) { SpawnTrainingTarget(); return; }

    AShadowArena* Arena=nullptr;
    for (TActorIterator<AShadowArena> It(GetWorld());It;++It) { Arena=*It; break; }
    if (!Arena)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        // Separar a arena do piso e dos objetos do nivel de teste existente.
        const FVector Origin=Hero->GetActorLocation()+FVector(AShadowArena::HalfMapSize+36000.f,0,-100);
        Arena=GetWorld()->SpawnActor<AShadowArena>(AShadowArena::StaticClass(),Origin,FRotator::ZeroRotator,Params);
    }
    if (!Arena) { SpawnTrainingTarget(); return; }
    Arena->BuildArena();
    ActiveArena=Arena;
    FVector SafeSpawn=FVector::ZeroVector;
    bool bFound=false;
    const FVector Desired=Arena->GetPlayerSpawn();
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Hero);
    for (const FVector& Offset : {FVector::ZeroVector,FVector(-300,0,0),FVector(0,350,0),FVector(0,-350,0),FVector(-700,0,0)})
    {
        const FVector Candidate=Desired+Offset;
        FHitResult Floor;
        if (!GetWorld()->LineTraceSingleByChannel(Floor,Candidate+FVector(0,0,150),Candidate-FVector(0,0,180),ECC_Visibility,Query)) continue;
        if (Floor.GetActor()!=Arena || Floor.ImpactNormal.Z<.85f) continue;
        const FVector Spawn=Floor.ImpactPoint+FVector(0,0,Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4.f);
        if (GetWorld()->OverlapBlockingTestByProfile(Spawn,FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(42.f,96.f),Query)) continue;
        SafeSpawn=Spawn; bFound=true; break;
    }
    if (!bFound)
    {
        UE_LOG(LogTemp,Error,TEXT("Shadow arena: no safe initial spawn; returning to lobby."));
        ReloadMenu(true);
        return;
    }
    Arena->ResetMatchClock();
    Hero->GetCharacterMovement()->StopMovementImmediately();
    Hero->SetActorLocationAndRotation(SafeSpawn,Arena->GetActorRotation(),false,nullptr,ETeleportType::TeleportPhysics);
    Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Hero->ResetGameplayCamera();
    if (AController* Controller=Hero->GetController())
        Controller->SetControlRotation(FRotator(-8,Arena->GetActorRotation().Yaw,0));
    if (APlayerController* PC=Cast<APlayerController>(Hero->GetController())) PC->SetViewTarget(Hero);
    UE_LOG(LogTemp,Log,TEXT("Shadow spawn: class=%d location=%s zoneRadius=%.0f"),static_cast<int32>(Hero->HeroClass),*SafeSpawn.ToCompactString(),Arena->GetSafeRadius());

    SpawnArenaMonsters();
    SpawnLegendaryChest();
    SpawnOrdinaryChests();
    SpawnCompetitors(Hero);
    if (AShadowGameState* State=GetGameState<AShadowGameState>()) State->RefreshFromAuthority();
}

float AShadowGameMode::GetOutgoingDamageMultiplier(const FVector& Position) const
{
    return IsValid(ActiveArena) ? ActiveArena->GetOutgoingDamageMultiplier(Position) : 1.f;
}

AShadowLegendaryChest* AShadowGameMode::TrySpawnChest(const FVector& Site,int32 Tier)
{
    if (!HasAuthority() || !IsValid(ActiveArena)) return nullptr;
    const FVector P=ActiveArena->GetActorTransform().TransformPosition(Site);
    FHitResult Floor;
    FCollisionQueryParams Query;
    if (!GetWorld()->LineTraceSingleByChannel(Floor,P+FVector(0,0,160),P-FVector(0,0,160),ECC_Visibility,Query)) return nullptr;
    if (Floor.ImpactNormal.Z<.85f || FMath::Abs(Floor.ImpactPoint.Z-P.Z)>30.f) return nullptr;
    const FVector Spawn=Floor.ImpactPoint+FVector(0,0,4);
    for (const auto& Existing : MatchChests)
        if (IsValid(Existing.Get()) && FVector::DistSquared2D(Spawn,Existing->GetActorLocation())<FMath::Square(700.f)) return nullptr;
    if (GetWorld()->OverlapBlockingTestByProfile(Spawn+FVector(0,0,100),FQuat::Identity,
        TEXT("Pawn"),FCollisionShape::MakeBox(FVector(150,150,90)),Query)) return nullptr;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AShadowLegendaryChest* Chest=GetWorld()->SpawnActor<AShadowLegendaryChest>(
        AShadowLegendaryChest::StaticClass(),Spawn,FRotator(0,FMath::RandRange(0,359),0),Params);
    if (!IsValid(Chest)) return nullptr;
    Chest->InitializeChest(Tier);
    MatchChests.Add(Chest);
    return Chest;
}

void AShadowGameMode::SpawnLegendaryChest()
{
    if (!HasAuthority() || bLegendaryChestSpawned || !IsValid(ActiveArena)) return;
    TArray<FVector> Sites={
        FVector(17400,0,0),FVector(16500,400,0),FVector(-19500,0,0),
        FVector(-12000,0,0),FVector(0,20000,0),FVector(0,11500,0),
        FVector(-780,-16800,0),FVector(780,-16800,0),FVector(0,-15200,0),
        FVector(11500,0,0),FVector(6500,6500,0),FVector(-6500,-6500,0),
        FVector(19000,6500,0),FVector(-19000,6500,0),FVector(12000,-12000,0),
        FVector(-12000,-12000,0)};
    for (int32 I=Sites.Num()-1;I>0;--I) Sites.Swap(I,FMath::RandRange(0,I));
    // Extra open-road alternatives if the original candidates are blocked.
    for (float D : {-21000.f,-18000.f,-14000.f,-10000.f,10000.f,14000.f,18000.f,21000.f})
    {
        Sites.Add(FVector(D,450,0)); Sites.Add(FVector(450,D,0));
    }
    for (const FVector& Site : Sites)
    {
        if (AShadowLegendaryChest* Chest=TrySpawnChest(Site,5))
        {
            LegendaryChest=Chest;
            bLegendaryChestSpawned=true;
            UE_LOG(LogTemp,Log,TEXT("Legendary chest spawned: %s"),*Chest->GetActorLocation().ToString());
            return;
        }
    }
    UE_LOG(LogTemp,Warning,TEXT("Legendary chest: no valid spawn site."));
}

void AShadowGameMode::SpawnOrdinaryChests()
{
    if (!HasAuthority() || !IsValid(ActiveArena)) return;
    // A few nearby beginner chests, with the rest distributed across all districts.
    for (const FVector& Site : {FVector(1600,0,0),FVector(-1800,0,0),FVector(0,1800,0),FVector(0,-1800,0)})
        TrySpawnChest(Site,1);
    TArray<FVector> Sites;
    for (float D : {-21000.f,-17000.f,-13000.f,-9000.f,-5000.f,5000.f,9000.f,13000.f,17000.f,21000.f})
    {
        Sites.Add(FVector(D,420,0)); Sites.Add(FVector(-420,D,0));
        Sites.Add(FVector(D,12400,0)); Sites.Add(FVector(D,-12400,0));
        Sites.Add(FVector(12400,D,0)); Sites.Add(FVector(-12400,D,0));
    }
    for (int32 X=-2;X<=2;++X)
        for (int32 Y=-2;Y<=2;++Y)
            if (X!=0 || Y!=0)
                for (const FVector& Offset : {FVector(600,1200,0),FVector(-1800,-600,0),FVector(2400,-600,0),FVector(-800,2800,0)})
                    Sites.Add(FVector(X*52000.f,Y*52000.f,0)+Offset);
    for (int32 I=Sites.Num()-1;I>0;--I) Sites.Swap(I,FMath::RandRange(0,I));
    for (const FVector& Site : Sites)
    {
        const int32 Tier=GetChestCount(3,false)<24?3:1;
        if (Tier==1 && GetChestCount(1,false)>=80) break;
        TrySpawnChest(Site,Tier);
    }
    UE_LOG(LogTemp,Log,TEXT("Chests spawned: common=%d rare=%d legendary=%d"),GetChestCount(1,false),GetChestCount(3,false),GetChestCount(5,false));
}

bool AShadowGameMode::IsRegisteredChest(const AShadowLegendaryChest* Chest) const
{
    for (const auto& Entry : MatchChests) if (Entry.Get()==Chest) return IsValid(Chest);
    return false;
}

int32 AShadowGameMode::GetChestCount(int32 Tier,bool bUnopenedOnly) const
{
    int32 Count=0;
    for (const auto& Entry : MatchChests)
        if (IsValid(Entry.Get()) && Entry->GetChestTier()==Tier && (!bUnopenedOnly || !Entry->IsOpened())) ++Count;
    return Count;
}

void AShadowGameMode::SpawnCompetitors(AShadowHero* Player)
{
    if (!HasAuthority() || !IsValid(ActiveArena) || !IsValid(Player) || Competitors.Num()>0) return;
    Competitors.Add(Player);
    FillWithBots(1+FMath::Clamp(BotCount,0,39));
    bBattleRoyaleActive=Competitors.Num()>1;
}

void AShadowGameMode::FillWithBots(int32 TargetTotal)
{
    if (!HasAuthority() || !IsValid(ActiveArena) || Competitors.IsEmpty()) return;
    TargetTotal=FMath::Clamp(TargetTotal,Competitors.Num(),40);
    const int32 HumanCount=Competitors.Num();
    // Open main and secondary roads; test the floor and capsule before every spawn.
    TArray<FVector> Sites;
    for (float D : {-21000.f,-17000.f,-13000.f,-9000.f,-5000.f,5000.f,9000.f,13000.f,17000.f,21000.f})
    {
        Sites.Add(FVector(D,0,0));
        Sites.Add(FVector(0,D,0));
        Sites.Add(FVector(D,12000,0));
        Sites.Add(FVector(D,-12000,0));
        Sites.Add(FVector(12000,D,0));
        Sites.Add(FVector(-12000,D,0));
    }
    // More open-ground alternatives; the collision and spacing tests remain mandatory.
    for (float X : {-20000.f,-15000.f,-10000.f,-5000.f,5000.f,10000.f,15000.f,20000.f})
        for (float Y : {-20000.f,-15000.f,-10000.f,-5000.f,5000.f,10000.f,15000.f,20000.f})
            Sites.Add(FVector(X,Y,0));
    for (int32 X=-2;X<=2;++X)
        for (int32 Y=-2;Y<=2;++Y)
            if (X!=0 || Y!=0)
                Sites.Add(FVector(X*52000.f+500.f,Y*52000.f+500.f,0));
    for (int32 I=Sites.Num()-1;I>0;--I) Sites.Swap(I,FMath::RandRange(0,I));
    for (const FVector& Site : Sites)
    {
        if (Competitors.Num()>=TargetTotal) break;
        const FVector P=ActiveArena->GetActorTransform().TransformPosition(Site);
        FHitResult Floor;
        FCollisionQueryParams Query;
        if (!GetWorld()->LineTraceSingleByChannel(Floor,P+FVector(0,0,130),P-FVector(0,0,100),ECC_Visibility,Query)) continue;
        if (Floor.ImpactNormal.Z<.9f || FMath::Abs(Floor.ImpactPoint.Z-P.Z)>15.f) continue;
        const FVector Spawn=Floor.ImpactPoint+FVector(0,0,100);
        if (GetWorld()->OverlapBlockingTestByProfile(Spawn,FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(42.f,96.f),Query)) continue;
        bool bCrowded=false;
        for (const auto& Other : Competitors)
            if (IsValid(Other.Get()) && FVector::DistSquared2D(Spawn,Other->GetActorLocation())<FMath::Square(1000.f)) { bCrowded=true; break; }
        if (bCrowded) continue;
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
        if (AShadowHero* Bot=GetWorld()->SpawnActor<AShadowHero>(AShadowHero::StaticClass(),Spawn,FRotator::ZeroRotator,Params))
        {
            Bot->InitializeBot(static_cast<EShadowHeroClass>(FMath::RandRange(0,4)),Competitors.Num()-HumanCount+1);
            Competitors.Add(Bot);
            Bot->ForceNetUpdate();
        }
    }
    UE_LOG(LogTemp,Log,TEXT("Battle royale fill: humans=%d bots=%d total=%d target=%d"),HumanCount,Competitors.Num()-HumanCount,Competitors.Num(),TargetTotal);
}

int32 AShadowGameMode::GetAliveCount() const
{
    int32 Count=0;
    for (const auto& Hero : Competitors)
        if (IsAliveCompetitor(Hero.Get())) ++Count;
    return Count;
}

void AShadowGameMode::NotifyElimination()
{
    if (!HasAuthority() || !bBattleRoyaleActive || bMatchFinished) return;
    const int32 Alive=GetAliveCount();
    if (!bOfflineResultRecorded && GetNetMode()==NM_Standalone)
    {
        const AShadowHero* Local=Cast<AShadowHero>(UGameplayStatics::GetPlayerPawn(this,0));
        if (IsValid(Local) && (Local->Health<=0.f || Alive<=1))
        {
            bOfflineResultRecorded=true;
            const bool bWon=Local->Health>0.f && Alive==1;
            if (UShadowGameInstance* Instance=Cast<UShadowGameInstance>(GetGameInstance()))
                Instance->RecordOfflineResult(bWon,Local->Eliminations,bWon?1:FMath::Clamp(Alive+1,1,40));
        }
    }
    if (Alive>1)
    {
        // Preserve the eliminated pawn/HUD and follow a surviving competitor.
        for (FConstPlayerControllerIterator It=GetWorld()->GetPlayerControllerIterator();It;++It)
        {
            APlayerController* PC=(*It).Get();
            if (!PC) continue;
            const AShadowHero* Local=Cast<AShadowHero>(PC->GetPawn());
            const AShadowHero* Current=Cast<AShadowHero>(PC->GetViewTarget());
            if (Local && Local->Health<=0.f && !IsAliveCompetitor(Current))
                for (const auto& Other : Competitors)
                    if (IsAliveCompetitor(Other.Get()))
                    {
                        PC->SetViewTargetWithBlend(Other.Get(),.35f);
                        break;
                    }
        }
        return;
    }
    bMatchFinished=true;
    if (GetNetMode()==NM_DedicatedServer) DedicatedResetTime=GetWorld()->GetTimeSeconds()+DedicatedRematchDelay;
    for (const auto& Hero : Competitors)
    {
        if (!IsValid(Hero.Get())) continue;
        if (IsAliveCompetitor(Hero.Get())) Winner=Hero;
        Hero->StopForMatchEnd();
    }
    if (AShadowGameState* State=GetGameState<AShadowGameState>()) { State->RefreshFromAuthority(); State->ForceNetUpdate(); }
}

void AShadowGameMode::MenuConfirm()
{
    if (IsNetworkLobby()) return;
    if (!HasAuthority()) return;
    switch (MenuScreen)
    {
        case EShadowMenuScreen::Main: MenuScreen=EShadowMenuScreen::Lobby; break;
        case EShadowMenuScreen::Lobby:
        {
            AShadowHero* Hero=Cast<AShadowHero>(UGameplayStatics::GetPlayerPawn(this,0));
            if (IsValid(Hero) && !Hero->bClassSelected)
                Hero->StartLocalClass(static_cast<EShadowHeroClass>(LobbyClass));
            break;
        }
        case EShadowMenuScreen::Online:
            // Room-browser keyboard commands are handled by the local PlayerController.
            break;
        case EShadowMenuScreen::LeaveConfirm:
            ReloadMenu(true);
            break;
        case EShadowMenuScreen::Match:
            if (bMatchFinished) ReturnToLobby();
            break;
        default: break;
    }
}

void AShadowGameMode::MenuBack()
{
    if (IsNetworkLobby()) return;
    if (!HasAuthority()) return;
    switch (MenuScreen)
    {
        case EShadowMenuScreen::Lobby:
        case EShadowMenuScreen::Controls:
        case EShadowMenuScreen::Online:
            MenuScreen=EShadowMenuScreen::Main;
            break;
        case EShadowMenuScreen::Match:
            if (bMatchFinished) { ReturnToLobby(); break; }
            MenuScreen=EShadowMenuScreen::LeaveConfirm;
            UGameplayStatics::SetGamePaused(this,true);
            break;
        case EShadowMenuScreen::LeaveConfirm:
            MenuScreen=EShadowMenuScreen::Match;
            UGameplayStatics::SetGamePaused(this,false);
            break;
        default: break;
    }
}

void AShadowGameMode::MenuOnline()
{
    if (IsNetworkLobby()) return;
    if (HasAuthority() && MenuScreen==EShadowMenuScreen::Main) MenuScreen=EShadowMenuScreen::Online;
}

void AShadowGameMode::MenuControls()
{
    if (IsNetworkLobby()) return;
    if (HasAuthority() && MenuScreen==EShadowMenuScreen::Main) MenuScreen=EShadowMenuScreen::Controls;
}

void AShadowGameMode::MenuChangeBots(int32 Direction)
{
    if (IsNetworkLobby()) return;
    if (!HasAuthority() || MenuScreen!=EShadowMenuScreen::Lobby || Direction==0) return;
    const int32 Presets[]={0,9,19,29,39};
    int32 Nearest=0;
    for (int32 I=1;I<5;++I)
        if (FMath::Abs(Presets[I]-BotCount)<FMath::Abs(Presets[Nearest]-BotCount)) Nearest=I;
    BotCount=Presets[FMath::Clamp(Nearest+(Direction>0?1:-1),0,4)];
}

void AShadowGameMode::MenuChooseClass(int32 Index)
{
    if (IsNetworkLobby()) return;
    if (HasAuthority() && MenuScreen==EShadowMenuScreen::Lobby) LobbyClass=FMath::Clamp(Index,0,4);
}

void AShadowGameMode::ReturnToLobby()
{
    if (HasAuthority() && bMatchFinished) ReloadMenu(true);
}

void AShadowGameMode::ReloadMenu(bool bLobby)
{
    UGameplayStatics::SetGamePaused(this,false);
    const FString Options=bLobby?FString::Printf(TEXT("Lobby=1?Bots=%d?HeroClass=%d"),BotCount,LobbyClass):FString();
    UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this,true)),true,Options);
}

bool AShadowGameMode::IsNetworkLobby() const
{
    return GetNetMode()==NM_ListenServer || GetNetMode()==NM_DedicatedServer;
}

void AShadowGameMode::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage)
{
    Super::PreLogin(Options,Address,UniqueId,ErrorMessage);
    if (!ErrorMessage.IsEmpty()) return;
    if (IsMatchConfirmationOpen()) ErrorMessage=TEXT("Sala confirmando partida. Tente novamente em instantes.");
    else if (bResettingNetworkRound || bMatchStarted) ErrorMessage=TEXT("Partida ja iniciada ou retornando ao lobby.");
    else if (IsRoomProtected() && !RoomCode.Equals(UGameplayStatics::ParseOption(Options,TEXT("ShadowCode")),ESearchCase::CaseSensitive))
        ErrorMessage=TEXT("Codigo de sala incorreto.");
    else if (GetNumPlayers()>=NetworkLobbyCapacity) ErrorMessage=TEXT("Sala cheia.");
}

FString AShadowGameMode::InitNewPlayer(APlayerController* NewPlayer,const FUniqueNetIdRepl& UniqueId,
    const FString& Options,const FString& Portal)
{
    if (IsNetworkLobby() && (bMatchStarted || bResettingNetworkRound))
        return TEXT("Partida ja iniciada ou retornando ao lobby.");
    return Super::InitNewPlayer(NewPlayer,UniqueId,Options,Portal);
}

void AShadowGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    // A connection may have passed PreLogin just before the prompt opened.
    if (IsMatchConfirmationOpen())
        CancelMatchConfirmation(TEXT("Um jogador entrou. Marquem pronto novamente."));
}

bool AShadowGameMode::CollectReadyNetworkPlayers(TArray<AShadowHero*>& Players) const
{
    for (FConstPlayerControllerIterator It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        APlayerController* PC=(*It).Get();
        if (!PC) continue;
        AShadowPlayerState* PS=PC->GetPlayerState<AShadowPlayerState>();
        AShadowHero* Hero=Cast<AShadowHero>(PC->GetPawn());
        if (!PS || !PS->IsReady() || !IsValid(Hero) || Hero->bClassSelected) return false;
        Players.Add(Hero);
    }
    return Players.Num()>=MinimumHumans && Players.Num()<=NetworkLobbyCapacity;
}

void AShadowGameMode::TryStartNetworkMatch()
{
    if (!HasAuthority() || !IsNetworkLobby() || bMatchStarted || bResettingNetworkRound ||
        IsMatchConfirmationOpen() || !GetWorld()) return;
    TArray<AShadowHero*> Players;
    if (!CollectReadyNetworkPlayers(Players)) return;

    MatchConfirmationId=FGuid::NewGuid();
    MatchConfirmationDeadline=GetWorld()->GetTimeSeconds()+ShadowMatchConfirmation::Duration;
    MatchConfirmationNotice.Reset();
    for (const AShadowHero* Hero : Players)
        ConfirmationPlayers.Add(TWeakObjectPtr<APlayerController>(CastChecked<APlayerController>(Hero->GetController())),false);
    GetWorldTimerManager().SetTimer(MatchConfirmationTimer,this,&AShadowGameMode::ExpireMatchConfirmation,
        ShadowMatchConfirmation::Duration,false);
    PublishMatchConfirmation();
}

void AShadowGameMode::RespondToMatchConfirmation(APlayerController* Player,const FGuid& ConfirmationId,bool bAccept)
{
    if (!HasAuthority() || !GetWorld() ||
        !ShadowMatchConfirmation::CanRespond(MatchConfirmationId,ConfirmationId,
            GetWorld()->GetTimeSeconds(),MatchConfirmationDeadline)) return;
    bool* Accepted=ConfirmationPlayers.Find(TWeakObjectPtr<APlayerController>(Player));
    if (!Accepted || *Accepted) return;
    if (!bAccept)
    {
        CancelMatchConfirmation(TEXT("Partida recusada. Marquem pronto novamente."));
        return;
    }

    AShadowPlayerState* State=Player->GetPlayerState<AShadowPlayerState>();
    if (!State) return;
    *Accepted=true;
    State->SetAcceptedMatchConfirmation(ConfirmationId);
    ++ConfirmationAccepted;
    if (!ShadowMatchConfirmation::IsUnanimous(ConfirmationAccepted,ConfirmationPlayers.Num()))
    {
        PublishMatchConfirmation();
        return;
    }

    TArray<AShadowHero*> Players;
    if (!CollectReadyNetworkPlayers(Players) || Players.Num()!=ConfirmationPlayers.Num())
    {
        CancelMatchConfirmation(TEXT("O lobby mudou. Marquem pronto novamente."));
        return;
    }
    for (const AShadowHero* Hero : Players)
    {
        const auto Key=TWeakObjectPtr<APlayerController>(Cast<APlayerController>(Hero->GetController()));
        if (!ConfirmationPlayers.FindRef(Key))
        {
            CancelMatchConfirmation(TEXT("O lobby mudou. Marquem pronto novamente."));
            return;
        }
    }

    ResetMatchConfirmation();
    if (!StartConfirmedNetworkMatch(Players))
        CancelMatchConfirmation(TEXT("A arena nao esta pronta. Marquem pronto para tentar novamente."));
}

void AShadowGameMode::ResetMatchConfirmation()
{
    GetWorldTimerManager().ClearTimer(MatchConfirmationTimer);
    MatchConfirmationId.Invalidate();
    MatchConfirmationDeadline=0.0;
    ConfirmationAccepted=0;
    ConfirmationPlayers.Reset();
}

void AShadowGameMode::CancelMatchConfirmation(const TCHAR* Notice)
{
    ResetMatchConfirmation();
    MatchConfirmationNotice=Notice;
    for (FConstPlayerControllerIterator It=GetWorld()->GetPlayerControllerIterator();It;++It)
        if (APlayerController* PC=(*It).Get())
            if (AShadowPlayerState* State=PC->GetPlayerState<AShadowPlayerState>())
                State->ResetLobbyReady();
    PublishMatchConfirmation();
}

void AShadowGameMode::ExpireMatchConfirmation()
{
    if (IsMatchConfirmationOpen())
        CancelMatchConfirmation(TEXT("Tempo esgotado. Marquem pronto novamente."));
}

void AShadowGameMode::PublishMatchConfirmation()
{
    if (AShadowGameState* State=GetGameState<AShadowGameState>())
    {
        State->RefreshFromAuthority();
        State->ForceNetUpdate();
    }
}

bool AShadowGameMode::StartConfirmedNetworkMatch(const TArray<AShadowHero*>& Players)
{
    // Separate network arena; default deterministic geometry is rebuilt locally on each peer.
    if (!IsValid(ActiveArena))
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        ActiveArena=GetWorld()->SpawnActor<AShadowArena>(AShadowArena::StaticClass(),
            Players[0]->GetActorLocation()+FVector(AShadowArena::HalfMapSize+36000.f,0,-100),FRotator::ZeroRotator,Params);
    }
    if (!IsValid(ActiveArena)) return false;
    ActiveArena->BuildArena();
    TArray<FVector> Spots;
    for (float D : {-12000.f,-8000.f,-4000.f,4000.f,8000.f,12000.f})
    {
        Spots.Add(FVector(D,0,0));
        Spots.Add(FVector(0,D,0));
    }
    for (int32 I=Spots.Num()-1;I>0;--I) Spots.Swap(I,FMath::RandRange(0,I));
    TArray<FVector> ValidSpawns;
    for (const FVector& Site : Spots)
    {
        const FVector P=ActiveArena->GetActorTransform().TransformPosition(Site);
        FHitResult Floor;
        FCollisionQueryParams Query;
        if (!GetWorld()->LineTraceSingleByChannel(Floor,P+FVector(0,0,130),P-FVector(0,0,130),ECC_Visibility,Query)) continue;
        if (Floor.ImpactNormal.Z<.85f || FMath::Abs(Floor.ImpactPoint.Z-P.Z)>30.f) continue;
        const FVector Spawn=Floor.ImpactPoint+FVector(0,0,100);
        if (GetWorld()->OverlapBlockingTestByProfile(Spawn,FQuat::Identity,TEXT("Pawn"),FCollisionShape::MakeCapsule(42.f,96.f),Query)) continue;
        ValidSpawns.Add(Spawn);
    }
    if (ValidSpawns.Num()<Players.Num())
    {
        UE_LOG(LogTemp,Warning,TEXT("Network match: insufficient free player spawns."));
        return false;
    }
    bMatchStarted=true;
    bBattleRoyaleActive=true;
    DedicatedResetTime=0.f;
    MenuScreen=EShadowMenuScreen::Match;
    ActiveArena->ResetMatchClock();
    LobbyTransforms.Reset();
    for (int32 I=0;I<Players.Num();++I)
    {
        AShadowHero* Hero=Players[I];
        if (AController* C=Hero->GetController())
            LobbyTransforms.Add(TWeakObjectPtr<AController>(C),Hero->GetActorTransform());
        const AShadowPlayerState* PS=Hero->GetPlayerState<AShadowPlayerState>();
        Hero->StartNetworkClass(PS->GetSelectedClass());
        Hero->GetCharacterMovement()->StopMovementImmediately();
        const FRotator Facing(0,(ActiveArena->GetActorLocation()-ValidSpawns[I]).Rotation().Yaw,0);
        Hero->SetActorLocationAndRotation(ValidSpawns[I],Facing,false,nullptr,ETeleportType::TeleportPhysics);
        if (AController* PC=Hero->GetController()) PC->SetControlRotation(Facing);
        Hero->ResetGameplayCamera();
        Competitors.Add(Hero);
        Hero->ForceNetUpdate();
    }
    SpawnArenaMonsters();
    SpawnLegendaryChest();
    SpawnOrdinaryChests();
    FillWithBots(NetworkFillTarget==0?Players.Num():FMath::Max(Players.Num(),NetworkFillTarget));
    if (AShadowGameState* State=GetGameState<AShadowGameState>())
    {
        State->RefreshFromAuthority();
        State->ForceNetUpdate();
    }
    return true;
}

void AShadowGameMode::HandleLeavingPawn(AShadowHero* Hero)
{
    if (HasAuthority() && IsNetworkLobby() && bMatchStarted && IsMatchInputAllowed() &&
        IsValid(Hero) && Hero->bClassSelected)
        Hero->EliminateDisconnectedPlayer();
}

void AShadowGameMode::Logout(AController* Exiting)
{
    if (Exiting) HandleLeavingPawn(Cast<AShadowHero>(Exiting->GetPawn()));
    LobbyTransforms.Remove(TWeakObjectPtr<AController>(Exiting));
    Super::Logout(Exiting);
    if (IsMatchConfirmationOpen())
        CancelMatchConfirmation(TEXT("Um jogador saiu. Marquem pronto novamente."));
    if (!IsNetworkLobby() || !GetWorld()) return;

    // The exiting controller can still be in the world's player list during Logout.
    FTimerManager& Timers=GetWorldTimerManager();
    if (bMatchStarted)
        Timers.SetTimerForNextTick(this,&AShadowGameMode::NotifyElimination);
    else if (GetNetMode()==NM_ListenServer)
        Timers.SetTimerForNextTick(this,&AShadowGameMode::TryStartNetworkMatch);
}

void AShadowGameMode::SpawnArenaMonsters()
{
    if (!HasAuthority() || !IsValid(ActiveArena)) return;
    // Atores de treino colocados manualmente ficam intactos; evitar duplicatas proximas.
    const TArray<FVector> Sites=ActiveArena->GetEnemySpawns();
    for (int32 Index=0;Index<Sites.Num();++Index)
    {
        const FVector Candidate=Sites[Index];
        FHitResult Floor;
        FCollisionQueryParams Query;
        if (!GetWorld()->LineTraceSingleByChannel(Floor,Candidate+FVector(0,0,120),Candidate-FVector(0,0,180),ECC_Visibility,Query)) continue;
        if (Floor.ImpactNormal.Z<.85f || FMath::Abs(Floor.ImpactPoint.Z-Candidate.Z+98.f)>15.f) continue;
        const FVector Position=Floor.ImpactPoint+FVector(0,0,98);
        bool bOccupied=false;
        for (TActorIterator<AShadowTrainingTarget> It(GetWorld());It;++It)
            if (FVector::DistSquared(It->GetActorLocation(),Position)<FMath::Square(240.f)) { bOccupied=true; break; }
        if (bOccupied) continue;
        // Bosses in the fortress and exile fields; elites at six other sites.
        const EShadowMonsterRank Rank=(Index==3 || Index==7 || (Index>=25 && Index%19==0))?EShadowMonsterRank::Boss:
            (Index==4 || Index==8 || Index==11 || Index==15 || Index==21 || Index==22 || (Index>=25 && Index%4==0))?EShadowMonsterRank::Elite:EShadowMonsterRank::Common;
        const float Radius=Rank==EShadowMonsterRank::Boss?70.f:38.f;
        if (GetWorld()->OverlapBlockingTestByProfile(Position,FQuat::Identity,TEXT("Pawn"),
            FCollisionShape::MakeCapsule(Radius,96.f),Query)) continue;
        const FTransform Transform(FRotator::ZeroRotator,Position);
        if (AShadowTrainingTarget* Monster=GetWorld()->SpawnActorDeferred<AShadowTrainingTarget>(
            AShadowTrainingTarget::StaticClass(),Transform,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
        {
            Monster->Rank=Rank;
            Monster->bArenaMonster=true;
            UGameplayStatics::FinishSpawningActor(Monster,Transform);
            if (IsValid(Monster)) RoundMonsters.Add(Monster);
        }
    }
}

bool AShadowGameMode::IsAliveCompetitor(const AShadowHero* Hero) const
{
    return IsValid(Hero) && Hero->Health>0.f &&
        (!IsNetworkLobby() || Hero->bIsBot || Hero->GetController()!=nullptr);
}

int32 AShadowGameMode::GetStartingBotCount() const
{
    int32 Count=0;
    for (const auto& Hero : Competitors)
        if (IsValid(Hero.Get()) && Hero->bIsBot) ++Count;
    return Count;
}

int32 AShadowGameMode::GetAliveBotCount() const
{
    int32 Count=0;
    for (const auto& Hero : Competitors)
        if (IsAliveCompetitor(Hero.Get()) && Hero->bIsBot) ++Count;
    return Count;
}

void AShadowGameMode::ChangeNetworkFill(int32 Direction)
{
    if (!HasAuthority() || !IsNetworkLobby() || bMatchStarted || IsMatchConfirmationOpen() || Direction==0) return;
    const int32 Presets[]={0,10,20,30,40};
    int32 Index=0;
    for (int32 I=0;I<5;++I)
        if (Presets[I]==NetworkFillTarget) { Index=I; break; }
    NetworkFillTarget=Presets[FMath::Clamp(Index+(Direction>0?1:-1),0,4)];
    if (AShadowGameState* State=GetGameState<AShadowGameState>())
    {
        State->RefreshFromAuthority();
        State->ForceNetUpdate();
    }
}

void AShadowGameMode::RegisterRoundLoot(AShadowLoot* Loot)
{
    if (!HasAuthority() || !IsValid(Loot) || !IsMatchInputAllowed() || !bMatchStarted) return;
    RoundLoot.RemoveAllSwap([](const TWeakObjectPtr<AShadowLoot>& Entry){ return !Entry.IsValid(); });
    RoundLoot.AddUnique(TWeakObjectPtr<AShadowLoot>(Loot));
}

void AShadowGameMode::ReturnNetworkPlayersToLobby()
{
    if (!HasAuthority() || !IsNetworkLobby() || !bMatchFinished || bResettingNetworkRound || !GetWorld()) return;
    TGuardValue<bool> ResetGuard(bResettingNetworkRound,true);
    TArray<APlayerController*> Controllers;
    TArray<AShadowHero*> ReplacementPawns;
    for (FConstPlayerControllerIterator It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        APlayerController* PC=(*It).Get();
        if (!IsValid(PC) || !PC->GetPlayerState<AShadowPlayerState>()) continue;
        const FTransform* Saved=LobbyTransforms.Find(TWeakObjectPtr<AController>(PC));
        if (!Saved)
        {
            for (AShadowHero* Replacement : ReplacementPawns) if (IsValid(Replacement)) Replacement->Destroy();
            UE_LOG(LogTemp,Warning,TEXT("Rematch: missing lobby transform."));
            return;
        }
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
        AShadowHero* NewHero=GetWorld()->SpawnActor<AShadowHero>(AShadowHero::StaticClass(),Saved->GetLocation(),Saved->Rotator(),Params);
        if (!IsValid(NewHero))
        {
            for (AShadowHero* Replacement : ReplacementPawns) if (IsValid(Replacement)) Replacement->Destroy();
            UE_LOG(LogTemp,Warning,TEXT("Rematch: replacement spawn failed."));
            return;
        }
        Controllers.Add(PC);
        ReplacementPawns.Add(NewHero);
    }
    if (Controllers.IsEmpty() && GetNetMode()!=NM_DedicatedServer) return;

    // Retain the arena geometry and connection. Remove only the previous round actors.
    for (int32 I=0;I<Controllers.Num();++I)
    {
        APlayerController* PC=Controllers[I];
        APawn* OldPawn=PC->GetPawn();
        PC->UnPossess();
        PC->Possess(ReplacementPawns[I]);
        PC->SetControlRotation(ReplacementPawns[I]->GetActorRotation());
        PC->SetViewTarget(ReplacementPawns[I]);
        PC->ClientSetViewTarget(ReplacementPawns[I],FViewTargetTransitionParams());
        PC->GetPlayerState<AShadowPlayerState>()->ResetLobbyReady();
        if (IsValid(OldPawn)) OldPawn->Destroy();
    }
    for (const auto& Hero : Competitors)
        if (IsValid(Hero.Get())) Hero->Destroy();
    for (const auto& Chest : MatchChests)
        if (IsValid(Chest.Get())) Chest->Destroy();
    // Clean only actors spawned by this round, irrespective of current position.
    // Move the lists out before destruction to avoid invalidating iteration.
    auto OldMonsters=MoveTemp(RoundMonsters);
    auto OldLoot=MoveTemp(RoundLoot);
    RoundMonsters.Reset();
    RoundLoot.Reset();
    for (const auto& Entry : OldMonsters)
        if (AShadowTrainingTarget* Monster=Entry.Get()) Monster->Destroy();
    for (const auto& Entry : OldLoot)
        if (AShadowLoot* Item=Entry.Get()) Item->Destroy();

    Competitors.Reset();
    MatchChests.Reset();
    LobbyTransforms.Reset();
    LegendaryChest=nullptr;
    Winner=nullptr;
    bLegendaryChestSpawned=false;
    bBattleRoyaleActive=false;
    bMatchStarted=false;
    bMatchFinished=false;
    bOfflineResultRecorded=false;
    DedicatedResetTime=0.f;
    MenuScreen=EShadowMenuScreen::Main;
    if (AShadowGameState* State=GetGameState<AShadowGameState>())
    {
        State->RefreshFromAuthority();
        State->ForceNetUpdate();
    }
}


void AShadowGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (GetWorld())
    {
        GetWorldTimerManager().ClearTimer(DedicatedLifecycleTimer);
        GetWorldTimerManager().ClearTimer(MatchConfirmationTimer);
    }
    Super::EndPlay(EndPlayReason);
}

void AShadowGameMode::TickDedicatedLifecycle()
{
    if (!HasAuthority() || GetNetMode()!=NM_DedicatedServer || bResettingNetworkRound) return;
    if (!bMatchStarted)
    {
        // Also re-evaluate after a player disconnects or finishes loading.
        if (GetNumPlayers()>=MinimumHumans) TryStartNetworkMatch();
        return;
    }
    if (GetNumPlayers()==0)
    {
        // Do not leave a round of AI running with no connected humans.
        bMatchFinished=true;
        ReturnNetworkPlayersToLobby();
        return;
    }
    if (bMatchFinished && DedicatedResetTime>0.f && GetWorld()->GetTimeSeconds()>=DedicatedResetTime)
        ReturnNetworkPlayersToLobby();
}
