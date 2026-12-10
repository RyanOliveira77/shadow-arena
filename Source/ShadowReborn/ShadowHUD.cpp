#include "ShadowHUD.h"
#include "ShadowHero.h"
#include "ShadowKnightRules.h"
#include "ShadowInventoryLayout.h"
#include "ShadowLoot.h"
#include "ShadowLegendaryChest.h"
#include "ShadowGameMode.h"
#include "ShadowGameState.h"
#include "ShadowMatchConfirmation.h"
#include "ShadowOfflineMenuLayout.h"
#include "ShadowGameInstance.h"
#include "ShadowPlayerState.h"
#include "ShadowPlayerController.h"
#include "Engine/World.h"
#include "ShadowArena.h"
#include "ShadowTrainingTarget.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

namespace
{
    template<int32 Segments>
    TArray<FVector2D> MakeUnitCircle()
    {
        TArray<FVector2D> Points;
        Points.Reserve(Segments+1);
        for (int32 Index=0;Index<=Segments;++Index)
        {
            const float Angle=2.f*PI*Index/Segments;
            Points.Emplace(FMath::Cos(Angle),FMath::Sin(Angle));
        }
        return Points;
    }
}

void AShadowHUD::RefreshMapActors()
{
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now<NextMapActorRefresh) return;
    NextMapActorRefresh=Now+.25;
    MapChests.Reset();
    MapMonsters.Reset();
    for (TActorIterator<AShadowLegendaryChest> It(GetWorld());It;++It)
        MapChests.Emplace(*It);
    for (TActorIterator<AShadowTrainingTarget> It(GetWorld());It;++It)
        MapMonsters.Emplace(*It);
}

const AShadowTrainingTarget* AShadowHUD::FindNearbyMonster(const FVector& Position) const
{
    const AShadowTrainingTarget* Closest=nullptr;
    double BestDistance=FMath::Square(1200.f);
    for (const auto& Entry : MapMonsters)
    {
        const AShadowTrainingTarget* Monster=Entry.Get();
        if (!Monster || Monster->Health<=0.f) continue;
        const double Distance=FVector::DistSquared(Position,Monster->GetActorLocation());
        if (Distance<BestDistance)
        {
            BestDistance=Distance;
            Closest=Monster;
        }
    }
    return Closest;
}

void AShadowHUD::DrawSafeZoneRing(float X,float Y,float Side,float Radius,bool bNetwork)
{
    static const TArray<FVector2D> NetworkCircle=MakeUnitCircle<96>();
    static const TArray<FVector2D> OfflineCircle=MakeUnitCircle<128>();
    const TArray<FVector2D>& Circle=bNetwork?NetworkCircle:OfflineCircle;
    const FVector2D Center(X+Side*.5f,Y+Side*.5f);
    const auto IsOnMap=[X,Y,Side](const FVector2D& Point)
    {
        return Point.X>=X && Point.X<=X+Side && Point.Y>=Y && Point.Y<=Y+Side;
    };
    for (int32 Index=1;Index<Circle.Num();++Index)
    {
        const FVector2D P=Center+Circle[Index-1]*Radius;
        const FVector2D Q=Center+Circle[Index]*Radius;
        if (IsOnMap(P) && IsOnMap(Q))
            DrawLine(P.X,P.Y,Q.X,Q.Y,FLinearColor(.85f,.9f,1.f),2.f);
    }
}

void AShadowHUD::DrawHUD()
{
    Super::DrawHUD();
    const AShadowHero* Hero = PlayerOwner ? Cast<AShadowHero>(PlayerOwner->GetPawn()) : nullptr;
    if (!Hero || !Canvas)
    {
        NextMapActorRefresh=0.0;
        return;
    }
    const AShadowGameMode* MatchMode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const AShadowGameState* PublicState=GetWorld()->GetGameState<AShadowGameState>();
    const FShadowMatchSnapshot* MatchData=PublicState?&PublicState->GetSnapshot():nullptr;
    const bool bNetwork=GetWorld()->GetNetMode()!=NM_Standalone;
    if ((bNetwork && MatchData && MatchData->Phase==EShadowMatchPhase::Active) ||
        (!bNetwork && Hero->bClassSelected && MatchMode && MatchMode->IsMatchInputAllowed()))
        RefreshMapActors();
    else
        NextMapActorRefresh=0.0;

    if (bNetwork && MatchData && MatchData->Phase!=EShadowMatchPhase::Waiting)
    {
        const float W=Canvas->SizeX,H=Canvas->SizeY;
        const FLinearColor Gold(1.f,.8f,.35f);
        if (MatchData->Phase==EShadowMatchPhase::Confirming)
        {
            const FBox2D Panel=ShadowMatchConfirmation::Panel(W,H);
            const float X=Panel.Min.X,Y=Panel.Min.Y;
            const double Remaining=FMath::Clamp(MatchData->ConfirmationDeadline-PublicState->GetServerWorldTimeSeconds(),
                0.0,static_cast<double>(ShadowMatchConfirmation::Duration));
            const AShadowPlayerState* Local=Hero->GetPlayerState<AShadowPlayerState>();
            const bool bAccepted=Local && Local->HasAcceptedMatchConfirmation(MatchData->ConfirmationId);
            const float InnerWidth=Panel.GetSize().X-48.f;
            DrawRect(FLinearColor(.015f,.02f,.035f,.68f),0,0,W,H);
            DrawRect(FLinearColor(.035f,.045f,.07f,.98f),X,Y,Panel.GetSize().X,Panel.GetSize().Y);
            DrawRect(Gold,X,Y,Panel.GetSize().X,2.f);
            DrawText(TEXT("PARTIDA ENCONTRADA"),Gold,X+24,Y+24,nullptr,1.35f);
            DrawText(FString::Printf(TEXT("%d/%d aceitaram  |  %ds"),MatchData->ConfirmationAccepted,
                MatchData->ConfirmationTotal,FMath::CeilToInt(Remaining)),FLinearColor::White,X+24,Y+67);
            DrawRect(FLinearColor(.16f,.19f,.24f),X+24,Y+100,InnerWidth,5.f);
            DrawRect(Gold,X+24,Y+100,InnerWidth*(Remaining/ShadowMatchConfirmation::Duration),5.f);
            DrawText(bAccepted?TEXT("Aguardando os outros jogadores."):TEXT("Todos precisam aceitar para entrar."),
                FLinearColor::White,X+24,Y+121,nullptr,.95f);
            for (const bool bAccept : {true,false})
            {
                const FBox2D Button=ShadowMatchConfirmation::Button(Panel,bAccept);
                const FLinearColor Color=bAccepted || Remaining<=0.0?FLinearColor(.16f,.18f,.22f):
                    bAccept?FLinearColor(.12f,.34f,.24f):FLinearColor(.34f,.16f,.19f);
                DrawRect(Color,Button.Min.X,Button.Min.Y,Button.GetSize().X,Button.GetSize().Y);
                DrawText(bAccept?(bAccepted?TEXT("ACEITO"):TEXT("ACEITAR  [ENTER]")):TEXT("RECUSAR  [ESC]"),
                    FLinearColor::White,Button.Min.X+12,Button.Min.Y+12,nullptr,.9f);
            }
            return;
        }
        if (MatchData->Phase==EShadowMatchPhase::Finished)
        {
            DrawRect(FLinearColor(.02f,.02f,.035f,.94f),0,0,W,H);
            DrawText(TEXT("FIM DA PARTIDA LAN"),Gold,W*.29f,H*.32f,nullptr,1.5f);
            DrawText(FString::Printf(TEXT("Vencedor: %s"),MatchData->WinnerName.IsEmpty()?TEXT("Nenhum"):*MatchData->WinnerName),
                FLinearColor::White,W*.29f,H*.43f);
            DrawText(FString::Printf(TEXT("Suas eliminacoes: %d"),Hero->Eliminations),FLinearColor::White,W*.29f,H*.51f);
            if (MatchData->bDedicatedRoom && PublicState)
            {
                const int32 Remaining=FMath::Max(0,FMath::CeilToInt(MatchData->DedicatedResetTime-static_cast<float>(PublicState->GetServerWorldTimeSeconds())));
                DrawText(FString::Printf(TEXT("Retorno automatico ao lobby em %ds"),Remaining),Gold,W*.29f,H*.62f);
            }
            else DrawText(GetWorld()->GetNetMode()==NM_ListenServer?TEXT("[ENTER] Retornar todos ao lobby"):TEXT("Aguarde o anfitriao iniciar a revanche."),
                Gold,W*.29f,H*.62f);
            DrawText(TEXT("[ESC] Sair da sala"),FLinearColor::White,W*.29f,H*.70f);
            return;
        }
        DrawText(FString::Printf(TEXT("LAN PvPvE | Vivos: %d/%d | Eliminacoes: %d"),MatchData->AliveCompetitors,MatchData->StartingCompetitors,Hero->Eliminations),
            Gold,24,24);
        const int32 Seconds=FMath::CeilToInt(FMath::Max(0.f,AShadowArena::SecondsToNextStage(MatchData->MatchSeconds)));
        DrawText(FString::Printf(TEXT("Proximo fechamento: %02d:%02d | Raio: %.0f m"),Seconds/60,Seconds%60,MatchData->SafeRadius/100.f),FLinearColor::White,24,48);
        DrawText(FString::Printf(TEXT("%s | Nivel %d | XP %d | Pontos %d"),Hero->ClassData().Name,Hero->HeroLevel,Hero->Experience,Hero->SkillPoints),
            FLinearColor::White,24,72);
        const float BarWidth=FMath::Min(300.f,W*.40f),Y=H-138.f;
        DrawRect(FLinearColor(.12f,.12f,.12f),24,Y,BarWidth,20);
        DrawRect(FLinearColor(.75f,.12f,.15f),24,Y,BarWidth*FMath::Clamp(Hero->Health/FMath::Max(1.f,Hero->MaxHealth),0.f,1.f),20);
        DrawText(FString::Printf(TEXT("Vida %.0f / %.0f"),Hero->Health,Hero->MaxHealth),FLinearColor::White,30,Y);
        DrawText(TEXT("[ALT] Esquiva | [I] Inventario"),FLinearColor::White,24,Y+25);
        DrawKnightStatus(Hero,24.f,Y-34.f);
        static const TCHAR* Keys[]={TEXT("Q"),TEXT("E"),TEXT("F"),TEXT("R")};
        for (int32 I=0;I<4;++I)
        {
            const float Cooldown=Hero->GetSkillCooldown(I);
            const FString Status=Hero->GetSkillRank(I)<=0?TEXT("Bloqueada"):Cooldown>0.f?FString::Printf(TEXT("%.1fs"),Cooldown):TEXT("Pronta");
            DrawText(FString::Printf(TEXT("%s: %s"),Keys[I],*Status),Gold,24+I*110.f,Y+55,nullptr,.9f);
        }
        DrawText(TEXT("LMB ataque | RMB guarda | G coletar | 1 pocao | 2-5 evoluir"),FLinearColor::White,24,Y+82,nullptr,.9f);
        const bool bOutside=Hero->IsInFog();
        DrawText(FString::Printf(TEXT("%s | Dano causado: %.0f%%"),bOutside?TEXT("FORA DA ZONA"):TEXT("ZONA SEGURA"),Hero->GetFogDamageMultiplier()*100.f),
            bOutside?FLinearColor(1.f,.65f,.25f):FLinearColor::White,24,96);
        DrawText(FString::Printf(TEXT("Baus fechados: %d comuns | %d raros | %d lendarios"),
            MatchData->CommonChests,MatchData->RareChests,MatchData->LegendaryChests),Gold,24,120,nullptr,.9f);
        DrawText(FString::Printf(TEXT("Arma: %s | Armadura: %s | Pocoes: %d"),*AShadowLoot::TierName(Hero->WeaponTier),
            *AShadowLoot::TierName(Hero->ArmorTier),Hero->PotionCount),FLinearColor::White,24,142,nullptr,.9f);
        if (Hero->Health>0.f)
        {
            if (const AShadowLegendaryChest* Chest=Hero->FindNearbyChest())
                DrawText(FString::Printf(TEXT("[G] Abrir %s"),*Chest->GetChestName()),Chest->GetChestColor(),W*.5f-100.f,H*.5f+20.f);
            if (const AShadowLoot* Item=Hero->FindNearbyLoot())
                DrawText(FString::Printf(TEXT("[G] Coletar %s"),*Item->GetLootName()),AShadowLoot::TierColor(Item->Tier),W*.5f-100.f,H*.5f+42.f);
            if (const AShadowTrainingTarget* NearbyMonster=FindNearbyMonster(Hero->GetActorLocation()))
            {
                DrawText(FString::Printf(TEXT("%s: %.0f / %.0f HP"),*NearbyMonster->GetMonsterName(),
                    NearbyMonster->Health,NearbyMonster->MaxHealth),NearbyMonster->GetMonsterColor(),W*.4f,24);
                if (NearbyMonster->IsWindingUp())
                    DrawText(NearbyMonster->IsHeavyAttack()?TEXT("ATAQUE EM AREA!"):TEXT("ATAQUE INIMIGO!"),
                        FLinearColor(1.f,.4f,.1f),W*.4f,48);
            }
        }
        const float Side=FMath::Min(160.f,W*.23f),MX=W-Side-20.f,MY=45.f;
        DrawRect(FLinearColor(.08f,.10f,.075f,.9f),MX,MY,Side,Side);
        auto MapMarker=[this,MX,MY,Side,MatchData](const FVector& WorldPosition,FLinearColor Color,float Size)
        {
            const FVector P=WorldPosition-MatchData->ZoneCenter;
            if (FMath::Abs(P.X)>AShadowArena::HalfMapSize || FMath::Abs(P.Y)>AShadowArena::HalfMapSize) return;
            DrawRect(Color,MX+Side*(P.Y/AShadowArena::MapSize+.5f)-Size*.5f,
                MY+Side*(.5f-P.X/AShadowArena::MapSize)-Size*.5f,Size,Size);
        };
        DrawSafeZoneRing(MX,MY,Side,MatchData->SafeRadius/AShadowArena::MapSize*Side,true);
        const FVector HeroPosition=Hero->GetActorLocation();
        for (const auto& Entry : MapChests)
        {
            const AShadowLegendaryChest* Chest=Entry.Get();
            if (Chest && !Chest->IsOpened() && FVector::DistSquared2D(HeroPosition,Chest->GetActorLocation())<=FMath::Square(3500.f))
                MapMarker(Chest->GetActorLocation(),Chest->GetChestColor(),7.f);
        }
        for (const auto& Entry : MapMonsters)
        {
            const AShadowTrainingTarget* Monster=Entry.Get();
            if (Monster && Monster->Health>0.f && FVector::DistSquared2D(HeroPosition,Monster->GetActorLocation())<=FMath::Square(3500.f))
                MapMarker(Monster->GetActorLocation(),Monster->GetMonsterColor(),4.f);
        }
        MapMarker(Hero->GetActorLocation(),FLinearColor(.2f,.9f,1.f),6.f);
        DrawText(FString::Printf(TEXT("Humanos vivos: %d | Bots vivos: %d"),FMath::Max(0,MatchData->AliveCompetitors-MatchData->AliveBots),
            MatchData->AliveBots),FLinearColor::White,MX,MY+Side+8.f,nullptr,.8f);
        if (Hero->Health<=0.f)
            DrawText(TEXT("ELIMINADO - aguarde o resultado ou ESC para sair"),Gold,W*.18f,H*.24f);
        DrawRect(FLinearColor::White,W*.5f-2.f,H*.5f-2.f,4,4);
        DrawCombatFeedback();
        DrawInventory(Hero);
        return;
    }
    if (GetWorld()->GetNetMode()!=NM_Standalone)
    {
        const FLinearColor Gold(1.f,.8f,.35f);
        const float PanelWidth=FMath::Min(470.f,Canvas->SizeX*.65f);
        const bool bHasNotice=MatchData && !MatchData->ConfirmationNotice.IsEmpty();
        DrawRect(FLinearColor(.025f,.025f,.04f,.87f),16,16,PanelWidth,bHasNotice?412.f:390.f);
        DrawText(MatchData && MatchData->bDedicatedRoom?TEXT("SHADOW REBORN - SERVIDOR DEDICADO"):TEXT("SHADOW REBORN - SALA LAN"),Gold,28,28,nullptr,1.15f);
        if (PublicState)
        {
            int32 Total=0,Ready=0;
            for (const auto& Entry : PublicState->PlayerArray)
            {
                if (const AShadowPlayerState* State=Cast<AShadowPlayerState>(Entry.Get()))
                {
                    ++Total;
                    if (State->IsReady()) ++Ready;
                }
            }
            DrawText(FString::Printf(TEXT("Jogadores: %d/8 | Prontos: %d/%d"),Total,Ready,Total),FLinearColor::White,28,54);
            int32 Row=0;
            for (const auto& Entry : PublicState->PlayerArray)
            {
                const AShadowPlayerState* State=Cast<AShadowPlayerState>(Entry.Get());
                if (!State || Row>=8) continue;
                const FString Name=State->GetPlayerName().Left(18);
                const bool bLocal=State==Hero->GetPlayerState<AShadowPlayerState>();
                DrawText(FString::Printf(TEXT("%s%s | %s | %s"),bLocal?TEXT("> "):TEXT(""),*Name,
                    GetShadowClassData(State->GetSelectedClass()).Name,State->IsReady()?TEXT("PRONTO"):TEXT("AGUARDANDO")),
                    State->IsReady()?FLinearColor(.35f,1.f,.45f):FLinearColor::White,28,78+Row*20.f,nullptr,.85f);
                ++Row;
            }
        }
        else DrawText(TEXT("Sincronizando sala..."),FLinearColor::White,28,54);
        DrawText(TEXT("F1-F5: classe | ENTER: pronto / cancelar"),Gold,28,252,nullptr,.9f);
        DrawText(TEXT("WASD: mover | Mouse: camera | ESC: sair"),FLinearColor::White,28,274,nullptr,.9f);
        const int32 Fill=MatchData?MatchData->NetworkFillTarget:10;
        const int32 Humans=PublicState?PublicState->PlayerArray.Num():0;
        const FString FillText=Fill==0?TEXT("Somente humanos"):FString::Printf(TEXT("Meta: %d competidores | %d bots previstos"),Fill,FMath::Max(0,Fill-Humans));
        DrawText(FillText,Gold,28,298,nullptr,.9f);
        DrawText(MatchData && MatchData->bDedicatedRoom?TEXT("Meta definida pelo servidor"):
            GetWorld()->GetNetMode()==NM_ListenServer?TEXT("Anfitriao: setas esquerda/direita mudam a meta"):
            TEXT("O anfitriao escolhe a quantidade de competidores"),FLinearColor::White,28,320,nullptr,.85f);
        DrawText(FString::Printf(TEXT("Minimo %d humanos. Todos prontos abrem a confirmacao."),MatchData?MatchData->MinimumHumans:2),FLinearColor::White,28,342,nullptr,.85f);
        DrawText(MatchData && MatchData->bRoomProtected?TEXT("Sala com codigo de acesso | LAN"):TEXT("Sala aberta por IP | LAN"),
            FLinearColor::White,28,364,nullptr,.85f);
        if (bHasNotice) DrawText(MatchData->ConfirmationNotice,Gold,28,389,nullptr,.85f);
        return;
    }
    if (MatchMode && MatchMode->GetMenuScreen()!=EShadowMenuScreen::Match)
    {
        const auto Screen=MatchMode->GetMenuScreen();
        const float Left=Canvas->SizeX*.08f;
        const float Top=Canvas->SizeY*.09f;
        const float H=Canvas->SizeY;
        const FLinearColor Gold(1.f,.8f,.35f), Muted(.70f,.72f,.78f);
        float MouseX=0.f,MouseY=0.f;
        const bool bHasMouse=PlayerOwner->GetMousePosition(MouseX,MouseY);
        const auto DrawMenuButton=[&](const FBox2D& Bounds,const FString& Label,bool bSelected)
        {
            const bool bHovered=bHasMouse && Bounds.IsInside(FVector2D(MouseX,MouseY));
            const FLinearColor Fill=bHovered?FLinearColor(.31f,.23f,.10f,.96f):
                bSelected?FLinearColor(.24f,.18f,.08f,.95f):FLinearColor(.07f,.08f,.10f,.9f);
            DrawRect(Fill,Bounds.Min.X,Bounds.Min.Y,Bounds.GetSize().X,Bounds.GetSize().Y);
            DrawRect(bHovered || bSelected?Gold:Muted,Bounds.Min.X,Bounds.Min.Y,2.f,Bounds.GetSize().Y);
            DrawText(Label,bHovered || bSelected?Gold:FLinearColor::White,Bounds.Min.X+8.f,
                Bounds.GetCenter().Y-9.f,nullptr,.95f);
        };
        if (Screen==EShadowMenuScreen::Lobby)
        {
            const float W=Canvas->SizeX;
            DrawRect(FLinearColor(.018f,.045f,.048f,.96f),0,H*.79f,W,H*.21f);
            DrawRect(FLinearColor(.055f,.12f,.12f,.95f),W*.715f,H*.19f,W*.25f,H*.53f);
            DrawRect(FLinearColor(.69f,.38f,.21f,.95f),W*.715f,H*.19f,W*.25f,2.f);
            DrawRect(FLinearColor(.69f,.38f,.21f,.85f),W*.045f,H*.79f,W*.91f,1.f);
        }
        else if (Screen==EShadowMenuScreen::Main && !(Cast<AShadowPlayerController>(PlayerOwner) && Cast<AShadowPlayerController>(PlayerOwner)->IsAccountMenuOpen()))
        {
            const float W=Canvas->SizeX;
            const UShadowGameInstance* Instance=GetWorld()->GetGameInstance<UShadowGameInstance>();
            if (UTexture2D* Art=Instance?Instance->GetMainMenuArt():nullptr)
            {
                const float ImageAspect=static_cast<float>(Art->GetSizeX())/FMath::Max(1,Art->GetSizeY());
                const float ScreenAspect=W/FMath::Max(1.f,H);
                const float U=FMath::Min(1.f,ScreenAspect/ImageAspect);
                const float V=FMath::Min(1.f,ImageAspect/ScreenAspect);
                // Anchor horizontal cropping on the Guardian side of the image.
                DrawTexture(Art,0,0,W,H,1.f-U,(1.f-V)*.5f,U,V,FLinearColor::White);
            }
            DrawRect(FLinearColor(.012f,.016f,.026f,.97f),0,0,W*.39f,H);
            for (int32 I=0;I<12;++I)
                DrawRect(FLinearColor(.016f,.038f,.042f,.66f*(1.f-I/12.f)),W*(.39f+I*.012f),0,W*.012f,H);
            DrawRect(FLinearColor(.69f,.38f,.21f,.9f),W*.07f,H*.322f,W*.15f,2.f);
        }
        else DrawRect(FLinearColor(.025f,.025f,.04f,.97f),0,0,Canvas->SizeX,H);
        const AShadowPlayerController* MenuPC=Cast<AShadowPlayerController>(PlayerOwner);
        const bool bHome=Screen==EShadowMenuScreen::Main && (!MenuPC || !MenuPC->IsAccountMenuOpen());
        if (!bHome) DrawText(TEXT("SHADOW REBORN"),Gold,Left,Top,nullptr,1.75f);
        if (Screen==EShadowMenuScreen::Main)
        {
            const AShadowPlayerController* PC=Cast<AShadowPlayerController>(PlayerOwner);
            const UShadowGameInstance* Auth=Cast<UShadowGameInstance>(GetWorld()->GetGameInstance());
            if (PC && Auth && PC->IsAccountMenuOpen())
            {
                DrawText(TEXT("CONTA - SERVICO LOCAL"),Gold,Left,H*.20f,nullptr,1.2f);
                if (Auth->HasAuthSession())
                {
                    DrawText(FString::Printf(TEXT("Perfil: %s"),*Auth->GetAccountName()),FLinearColor::White,Left,H*.34f);
                    DrawText(FString::Printf(TEXT("Partidas: %d | Vitorias: %d | Eliminacoes: %d"),
                        Auth->GetAccountMatches(),Auth->GetAccountWins(),Auth->GetAccountEliminations()),Muted,Left,H*.43f);
                    DrawText(TEXT("[F3] Atualizar perfil   [F4] Sair da conta"),Gold,Left,H*.57f);
                }
                else
                {
                    DrawText(PC->IsRegisterMode()?TEXT("[F1] Login   > [F2] Cadastro"):TEXT("> [F1] Login   [F2] Cadastro"),Gold,Left,H*.27f);
                    const FString Fields[]={PC->GetAccountUsername(),FString::ChrN(PC->GetAccountPasswordLength(),TEXT('*')),PC->GetAccountDisplayName()};
                    const TCHAR* Labels[]={TEXT("Usuario"),TEXT("Senha"),TEXT("Apelido")};
                    for (int32 I=0;I<(PC->IsRegisterMode()?3:2);++I)
                    {
                        const float Y=H*(.35f+I*.105f);
                        const bool bSelected=PC->GetAccountField()==I;
                        DrawRect(bSelected?FLinearColor(.22f,.16f,.08f,.95f):FLinearColor(.09f,.09f,.12f,.95f),
                            Left,Y,Canvas->SizeX*.80f,H*.085f);
                        DrawText(FString::Printf(TEXT("%s%s: %s"),bSelected?TEXT("> "):TEXT(""),Labels[I],*Fields[I].Left(48)),
                            bSelected?Gold:FLinearColor::White,Left+12,Y+8);
                    }
                    DrawText(TEXT("TAB: campo | ENTER: confirmar | Backspace: apagar"),Muted,Left,H*.70f,nullptr,.9f);
                    DrawText(TEXT("Senha de teste: 12-128 letras/numeros/hifen/sublinhado."),Muted,Left,H*.75f,nullptr,.8f);
                }
                DrawText(Auth->GetAuthStatus(),Gold,Left,H*.83f,nullptr,.9f);
                DrawText(TEXT("[ESC] Voltar | Use apenas credenciais descartaveis."),Muted,Left,H*.91f,nullptr,.8f);
                return;
            }
            const float W=Canvas->SizeX;
            const float TitleScale=FMath::Clamp(FMath::Min(W/520.f,H/300.f),.92f,2.8f);
            DrawText(TEXT("SHADOW"),FLinearColor(.96f,.88f,.72f),W*.07f,H*.16f,nullptr,TitleScale);
            DrawText(TEXT("REBORN"),FLinearColor(.82f,.53f,.32f),W*.07f,H*.222f,nullptr,TitleScale);
            const TCHAR* Options[]={TEXT("Jogar offline"),TEXT("Multiplayer LAN"),TEXT("Controles"),TEXT("Conta")};
            const TCHAR* Keys[]={TEXT("Enter"),TEXT("O"),TEXT("H"),TEXT("F8")};
            for (int32 I=0;I<UE_ARRAY_COUNT(Options);++I)
            {
                const FBox2D Bounds=ShadowOfflineMenuLayout::MainButton(W,H,I);
                const bool bHovered=bHasMouse && Bounds.IsInside(FVector2D(MouseX,MouseY));
                const FLinearColor Fill=I==0?(bHovered?FLinearColor(.83f,.54f,.32f):FLinearColor(.69f,.38f,.21f)):
                    bHovered?FLinearColor(.12f,.25f,.24f,.97f):FLinearColor(.045f,.12f,.13f,.95f);
                DrawRect(Fill,Bounds.Min.X,Bounds.Min.Y,Bounds.GetSize().X,Bounds.GetSize().Y);
                DrawRect(I<2 || bHovered?Gold:Muted,Bounds.Min.X,Bounds.Min.Y,2.f,Bounds.GetSize().Y);
                DrawText(Options[I],I==0?FLinearColor(.035f,.025f,.018f):FLinearColor::White,
                    Bounds.Min.X+10.f,Bounds.GetCenter().Y-9.f,nullptr,I<2?1.12f:.85f);
                const float KeyWidth=I==0?40.f:22.f;
                DrawText(Keys[I],I==0?FLinearColor(.035f,.025f,.018f):Muted,
                    Bounds.Max.X-KeyWidth,Bounds.GetCenter().Y-7.f,nullptr,.76f);
            }
            if (const UShadowGameInstance* Instance=Cast<UShadowGameInstance>(GetWorld()->GetGameInstance()))
            {
                if (const UShadowLocalProfile* Profile=Instance->GetLocalProfile())
                {
                    DrawText(FString::Printf(TEXT("Perfil local: %s"),*Profile->DisplayName),Muted,W*.07f,H*.805f,nullptr,.87f);
                    DrawText(FString::Printf(TEXT("%d partidas  /  %d vitorias  /  %d eliminacoes"),
                        Profile->Matches,Profile->Wins,Profile->Eliminations),Muted,W*.07f,H*.845f,nullptr,.78f);
                    if (Profile->BestPlacement>0)
                        DrawText(FString::Printf(TEXT("Melhor colocacao: %d"),Profile->BestPlacement),Muted,W*.07f,H*.88f,nullptr,.78f);
                    if (!Instance->WasProfileSaved())
                        DrawText(TEXT("Perfil indisponivel para gravacao."),Muted,W*.07f,H*.915f,nullptr,.76f);
                }
            }
        }
        else if (Screen==EShadowMenuScreen::Lobby)
        {
            const float W=Canvas->SizeX;
            const float TextScale=FMath::Clamp(W/1280.f,.65f,1.f);
            const FLinearColor Copper(.80f,.50f,.31f);
            const FLinearColor Ivory(.96f,.88f,.72f);
            DrawText(TEXT("ESCOLHA SUA CLASSE"),Ivory,W*.045f,H*.20f,nullptr,1.05f*TextScale);
            const int32 Selected=MatchMode->GetLobbyClass();
            const auto& Data=GetShadowClassData(static_cast<EShadowHeroClass>(Selected));
            for (int32 I=0;I<5;++I)
            {
                const auto& Class=GetShadowClassData(static_cast<EShadowHeroClass>(I));
                const FBox2D Card=ShadowOfflineMenuLayout::ClassButton(W,H,I);
                const bool bSelected=Selected==I;
                const bool bHovered=bHasMouse && Card.IsInside(FVector2D(MouseX,MouseY));
                const FLinearColor Fill=bSelected?FLinearColor(.28f,.16f,.10f):
                    bHovered?FLinearColor(.13f,.24f,.22f):FLinearColor(.048f,.11f,.11f);
                DrawRect(Fill,Card.Min.X,Card.Min.Y,Card.GetSize().X,Card.GetSize().Y);
                if (bSelected || bHovered)
                    DrawRect(Copper,Card.Min.X,Card.Min.Y,Card.GetSize().X,2.f);
                DrawText(Class.Name,bSelected?Ivory:FLinearColor::White,Card.Min.X+8.f,
                    Card.Min.Y+H*.021f,nullptr,TextScale);
                DrawText(FString::Printf(TEXT("F%d  /  %.0f HP"),I+1,Class.Health),Muted,Card.Min.X+8.f,
                    Card.Min.Y+H*.058f,nullptr,.79f*TextScale);
            }
            const float Detail=W*.728f;
            DrawText(Data.Name,Ivory,Detail,H*.225f,nullptr,1.38f*TextScale);
            DrawText(FString::Printf(TEXT("%.0f HP  /  %s"),Data.Health,Data.bRanged?TEXT("A distancia"):TEXT("Corpo a corpo")),
                Copper,Detail,H*.27f,nullptr,.82f*TextScale);
            DrawText(Data.Passive,Muted,Detail,H*.31f,nullptr,.72f*TextScale);
            static const TCHAR* Keys[]={TEXT("Q"),TEXT("E"),TEXT("F"),TEXT("R")};
            for (int32 I=0;I<4;++I)
            {
                const float Y=H*(.37f+I*.072f);
                DrawRect(FLinearColor(.018f,.045f,.048f,.82f),Detail,Y,W*.223f,H*.052f);
                DrawText(Keys[I],Copper,Detail+7.f,Y+H*.012f,nullptr,.95f*TextScale);
                DrawText(Data.Skills[I].Name,Ivory,Detail+31.f*TextScale,Y+H*.012f,nullptr,.88f*TextScale);
                DrawText(FString::Printf(TEXT("%.0fs"),Data.Skills[I].Cooldown),Muted,
                    Detail+W*.223f-30.f*TextScale,Y+H*.012f,nullptr,.78f*TextScale);
            }
            const int32 Bots=MatchMode->GetLobbyBots();
            DrawText(Bots==0?TEXT("Treino solo"):FString::Printf(TEXT("%d bots"),Bots),
                Ivory,Detail,H*.675f,nullptr,.82f*TextScale);
            DrawText(TEXT("<  >  Ajustar bots"),Muted,W*.852f,H*.675f,nullptr,.72f*TextScale);
            DrawMenuButton(ShadowOfflineMenuLayout::LobbyButton(W,H,0),TEXT("Iniciar [Enter]"),true);
            DrawMenuButton(ShadowOfflineMenuLayout::LobbyButton(W,H,1),TEXT("Voltar [Esc]"),false);
        }
        else if (Screen==EShadowMenuScreen::Online)
        {
            const AShadowPlayerController* PC=Cast<AShadowPlayerController>(PlayerOwner);
            DrawText(TEXT("SALAS LAN"),Gold,Left,H*.19f,nullptr,1.3f);
            DrawText(TEXT("[H] Criar sala aberta   [P] Criar sala com codigo   [R] Atualizar"),FLinearColor::White,Left,H*.27f);
            if (PC)
            {
                DrawText(PC->GetRoomBrowserStatus(),Muted,Left,H*.33f);
                const auto& Rooms=PC->GetDiscoveredRooms();
                const int32 Selected=PC->GetSelectedRoomIndex();
                const int32 First=FMath::Max(0,Selected-5);
                for (int32 I=First;I<Rooms.Num() && I<First+6;++I)
                {
                    const auto& Room=Rooms[I];
                    const float Y=H*(.40f+(I-First)*.055f);
                    if (I==Selected) DrawRect(FLinearColor(.24f,.18f,.08f,.9f),Left-8,Y-4,Canvas->SizeX*.82f,H*.05f);
                    const FString Fill=Room.FillTarget==0?TEXT("Somente humanos"):FString::Printf(TEXT("Meta %d"),Room.FillTarget);
                    DrawText(FString::Printf(TEXT("%s %s | %d/8 humanos | %s | %s"),I==Selected?TEXT(">"):TEXT(" "),
                        *Room.Address,Room.Humans,*Fill,Room.bProtected?TEXT("CODIGO"):TEXT("ABERTA")),I==Selected?Gold:FLinearColor::White,Left,Y);
                }
                if (PC->GetCodeEntry()!=EShadowCodeEntry::None)
                {
                    DrawRect(FLinearColor(.025f,.025f,.045f,.98f),Left,H*.39f,Canvas->SizeX*.82f,H*.36f);
                    DrawText(PC->GetCodeEntry()==EShadowCodeEntry::Host?TEXT("CRIAR CODIGO DE ACESSO"):TEXT("DIGITE O CODIGO DA SALA"),Gold,Left+18,H*.43f);
                    DrawText(FString::ChrN(PC->GetCodeLength(),TEXT('*')),FLinearColor::White,Left+18,H*.50f,nullptr,1.25f);
                    DrawText(TEXT("6-32 caracteres | Shift para maiusculas | Backspace apaga"),Muted,Left+18,H*.59f);
                    DrawText(TEXT("[ENTER] Confirmar   [ESC] Cancelar"),Gold,Left+18,H*.66f);
                }
            }
            DrawText(TEXT("Setas cima/baixo: selecionar | ENTER: entrar | ESC: voltar"),Gold,Left,H*.80f);
            DrawText(TEXT("Busca local experimental; conexao direta por IP continua disponivel."),Muted,Left,H*.87f);
        }
        else if (Screen==EShadowMenuScreen::Controls)
        {
            DrawText(TEXT("CONTROLES"),Gold,Left,H*.22f);
            DrawText(TEXT("WASD: movimento | Mouse: camera | Espaco: salto"),FLinearColor::White,Left,H*.33f);
            DrawText(TEXT("LMB: ataque | RMB: guarda | Alt: esquiva | Shift: corrida"),FLinearColor::White,Left,H*.40f);
            DrawText(TEXT("Q/E/F/R: habilidades | G: coletar / abrir bau"),FLinearColor::White,Left,H*.47f);
            DrawText(TEXT("1: pocao | 2/3/4/5: melhorar Q/E/F/R"),FLinearColor::White,Left,H*.54f);
            DrawText(TEXT("ESC: menu de saida | T: nova partida apos resultado"),FLinearColor::White,Left,H*.61f);
            DrawText(TEXT("[ESC] Voltar"),Gold,Left,H*.82f);
        }
        else if (Screen==EShadowMenuScreen::LeaveConfirm)
        {
            DrawText(TEXT("ABANDONAR PARTIDA?"),Gold,Left,H*.35f,nullptr,1.4f);
            DrawText(TEXT("Seu progresso nesta partida sera perdido."),FLinearColor::White,Left,H*.46f);
            DrawText(TEXT("[ENTER] Voltar ao lobby     [ESC] Continuar"),Gold,Left,H*.61f);
        }
        if (const UShadowGameInstance* Instance=Cast<UShadowGameInstance>(GetWorld()->GetGameInstance()))
            if (!Instance->GetConnectionNotice().IsEmpty())
                DrawText(Instance->GetConnectionNotice(),FLinearColor(1.f,.55f,.2f),Left,H*.94f,nullptr,.8f);
        return;
    }
    if (!Hero->bClassSelected) return;
    if (MatchMode && MatchMode->IsBattleRoyale())
    {
        const float CX=Canvas->SizeX*.5f;
        DrawText(FString::Printf(TEXT("Vivos: %d/%d | Eliminacoes: %d"),MatchData && MatchData->bBattleRoyale?MatchData->AliveCompetitors:MatchMode->GetAliveCount(),MatchData && MatchData->bBattleRoyale?MatchData->StartingCompetitors:MatchMode->GetStartingCount(),Hero->Eliminations),
            FLinearColor::White,CX-130.f,24.f);
        if (MatchMode->IsMatchFinished())
        {
            const AShadowHero* Winner=MatchMode->GetWinner();
            DrawRect(FLinearColor(.02f,.02f,.035f,.94f),0,0,Canvas->SizeX,Canvas->SizeY);
            DrawText(Winner==Hero?TEXT("VITORIA - ULTIMO SOBREVIVENTE"):TEXT("FIM DA PARTIDA"),
                FLinearColor(1.f,.8f,.35f),CX-180.f,Canvas->SizeY*.35f,nullptr,1.35f);
            DrawText(FString::Printf(TEXT("Vencedor: %s"),Winner?*Winner->GetCompetitorName():TEXT("Nenhum")),
                FLinearColor::White,CX-140.f,Canvas->SizeY*.45f);
            DrawText(FString::Printf(TEXT("Suas eliminacoes: %d | Nivel: %d"),Hero->Eliminations,Hero->HeroLevel),
                FLinearColor::White,CX-140.f,Canvas->SizeY*.51f);
            DrawText(TEXT("[ENTER ou T] Voltar ao lobby"),FLinearColor::White,CX-90.f,Canvas->SizeY*.62f);
            return;
        }
        if (Hero->Health<=0.f)
            DrawText(TEXT("ELIMINADO - partida continua sem ressurgimento"),FLinearColor(1.f,.4f,.25f),CX-190.f,Canvas->SizeY*.24f);
    }
    const float X = 24.f, Y = Canvas->SizeY - 140.f, W = 260.f;
    DrawRect(FLinearColor(0.03f,0.03f,0.03f,0.85f), X,Y,W,20.f);
    DrawRect(FLinearColor(0.65f,0.08f,0.08f), X,Y,W*FMath::Clamp(Hero->Health/FMath::Max(1.f,Hero->MaxHealth),0.f,1.f),20.f);
    DrawText(FString::Printf(TEXT("HP %.0f / %.0f"), Hero->Health,Hero->MaxHealth),FLinearColor::White,X+6.f,Y);
    DrawText(TEXT("[ALT] Esquiva | [I] Inventario"),FLinearColor::White,X,Y+27.f);
    DrawText(TEXT("LMB combo | RMB guarda | Space salto | Alt esquiva | Shift corrida"),FLinearColor::White,X,Y+54.f);
    for (int32 Index=0;Index<4;++Index)
    {
        static const TCHAR* Keys[]={TEXT("Q"),TEXT("E"),TEXT("F"),TEXT("R")};
        const int32 Rank=Hero->GetSkillRank(Index);
        const FString State=Rank==0 ? FString(TEXT("bloq. ate Nv4")) : FString::Printf(TEXT("Nv%d %.1fs"),Rank,Hero->GetSkillCooldown(Index));
        const FString Upgrade=Hero->CanUpgradeSkill(Index)?FString::Printf(TEXT(" [+%d]"),Index+2):FString();
        const float SX=X+(Index%2)*FMath::Min(280.f,Canvas->SizeX*.42f);
        DrawText(FString::Printf(TEXT("%s %s | %s%s"),Keys[Index],Hero->ClassData().Skills[Index].Name,*State,*Upgrade),
            Hero->CanUpgradeSkill(Index)?FLinearColor(1.f,.8f,.35f):FLinearColor::White,SX,Y+80.f+(Index/2)*20.f,nullptr,.85f);
    }
    const int32 NextXP=Hero->GetXPToNextLevel();
    const float XPFraction=NextXP>0?FMath::Clamp(static_cast<float>(Hero->Experience)/NextXP,0.f,1.f):1.f;
    DrawRect(FLinearColor(.04f,.04f,.07f,.9f),X,Y-25.f,W,15.f);
    DrawRect(FLinearColor(.66f,.45f,.12f),X,Y-25.f,W*XPFraction,15.f);
    const FString XPLabel=NextXP>0?FString::Printf(TEXT("Nv %d | XP %d/%d | Pontos %d"),Hero->HeroLevel,Hero->Experience,NextXP,Hero->SkillPoints):
        FString::Printf(TEXT("Nv %d MAX | Pontos %d"),Hero->HeroLevel,Hero->SkillPoints);
    DrawText(XPLabel,FLinearColor::White,X+4.f,Y-27.f,nullptr,.85f);
    if (Hero->SkillPoints>0)
        DrawText(TEXT("2: Q | 3: E | 4: F | 5: R - melhorar"),FLinearColor(1.f,.8f,.35f),X,Y-47.f,nullptr,.85f);
    DrawText(FString::Printf(TEXT("Combo: %d | %s"),Hero->GetComboStep(),Hero->Health <= 0.f ? (MatchMode && MatchMode->IsBattleRoyale()?TEXT("Eliminado"):TEXT("Derrotado - T reinicia")) : Hero->IsGuarding() ? TEXT("Guardando") : TEXT("Treino")),FLinearColor::White,X,24.f);
    const FShadowEquipment Stats=Hero->GetEquipmentStats();
    DrawText(FString::Printf(TEXT("Arma: %s (+%.0f%% ATQ)"),*AShadowLoot::TierName(Hero->WeaponTier),Stats.Attack*100.f),AShadowLoot::TierColor(Hero->WeaponTier),X,130.f);
    DrawText(FString::Printf(TEXT("Armadura: %s (-%.0f%% dano recebido)"),*AShadowLoot::TierName(Hero->ArmorTier),FShadowEquipment::Protection(Stats.Armor,Stats.Reduction)*100.f),AShadowLoot::TierColor(Hero->ArmorTier),X,150.f);
    DrawText(FString::Printf(TEXT("[1] Pocoes: %d/3 | %.1fs"),Hero->PotionCount,Hero->GetPotionCooldown()),FLinearColor::White,X,170.f);
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (Mode && Mode->GetActiveArena())
    {
        DrawText(FString::Printf(TEXT("Baus fechados: %d comuns | %d raros | %d lendarios"),
            Mode->GetChestCount(1),Mode->GetChestCount(3),Mode->GetChestCount(5)),FLinearColor(1.f,.8f,.4f),X,190.f);
        if (const AShadowLegendaryChest* NearChest=Hero->FindNearbyChest())
            DrawText(FString::Printf(TEXT("[G] Abrir %s"),*NearChest->GetChestName()),NearChest->GetChestColor(),
                Canvas->SizeX*.5f-115.f,Canvas->SizeY*.5f+16.f);
    }
    if (const AShadowLoot* Item=Hero->FindNearbyLoot())
        DrawText(FString::Printf(TEXT("[G] Coletar %s"),*Item->GetLootName()),AShadowLoot::TierColor(Item->Tier),Canvas->SizeX*.5f-115.f,Canvas->SizeY*.5f+38.f);
    DrawText(FString::Printf(TEXT("Classe: %s"),Hero->ClassData().Name),FLinearColor::White,X,212.f);
    DrawKnightStatus(Hero,Canvas->SizeX*.5f-120.f,Y-12.f);
    if (Hero->IsStunned()) DrawText(TEXT("ATORDOADO"),FLinearColor(1.f,.5f,.2f),X,234.f);
    if (const AShadowTrainingTarget* Closest=FindNearbyMonster(Hero->GetActorLocation()))
    {
        DrawText(FString::Printf(TEXT("%s: %.0f / %.0f HP"),*Closest->GetMonsterName(),Closest->Health,Closest->MaxHealth),Closest->GetMonsterColor(),X,48.f);
        if (Closest->IsHeavyAttack()) DrawText(TEXT("ATAQUE EM AREA - saia do alcance!"),FLinearColor(1.f,.15f,.1f),X,72.f);
        else if (Closest->IsWindingUp()) DrawText(TEXT("ATAQUE INIMIGO - defenda ou esquive!"),FLinearColor(1.f,.55f,.1f),X,72.f);
        else if (Closest->IsStaggered()) DrawText(TEXT("Inimigo desequilibrado"),FLinearColor::White,X,72.f);
    }
    for (TActorIterator<AShadowArena> It(GetWorld());It;++It)
    {
        const AShadowArena* Arena=*It;
        const FVector Local=Arena->GetActorTransform().InverseTransformPosition(Hero->GetActorLocation());
        if (FMath::Abs(Local.X)>AShadowArena::HalfMapSize+200.f || FMath::Abs(Local.Y)>AShadowArena::HalfMapSize+200.f) continue;
        const float Side=FMath::Min(160.f,Canvas->SizeX*.23f);
        const float MX=Canvas->SizeX-Side-20.f, MY=45.f;
        DrawText(Arena->GetDistrict(Hero->GetActorLocation()),FLinearColor::White,MX,MY-22.f);
        DrawRect(FLinearColor(.08f,.10f,.075f,.9f),MX,MY,Side,Side);
        DrawRect(FLinearColor(.34f,.30f,.22f),MX+Side*.47f,MY,Side*.06f,Side);
        DrawRect(FLinearColor(.34f,.30f,.22f),MX,MY+Side*.47f,Side,Side*.06f);
        auto Marker=[this,MX,MY,Side](FVector P,FLinearColor Color,float Size)
        {
            if (FMath::Abs(P.X)>AShadowArena::HalfMapSize || FMath::Abs(P.Y)>AShadowArena::HalfMapSize) return;
            DrawRect(Color,MX+Side*(P.Y/AShadowArena::MapSize+.5f)-Size*.5f,
                MY+Side*(.5f-P.X/AShadowArena::MapSize)-Size*.5f,Size,Size);
        };
        for (float Offset : {-.25f,.25f})
        {
            DrawRect(FLinearColor(.29f,.26f,.19f),MX+Side*(.5f+Offset)-1.f,MY,2.f,Side);
            DrawRect(FLinearColor(.29f,.26f,.19f),MX,MY+Side*(.5f+Offset)-1.f,Side,2.f);
        }
        DrawSafeZoneRing(MX,MY,Side,Arena->GetSafeRadius()/AShadowArena::MapSize*Side,false);
        const bool bOutside=Arena->IsOutsideSafeZone(Hero->GetActorLocation());
        const float DamagePercent=Hero->GetFogDamageMultiplier()*100.f;
        const int32 Seconds=FMath::CeilToInt(FMath::Max(0.f,AShadowArena::SecondsToNextStage(Arena->GetMatchSeconds())));
        DrawText(FString::Printf(TEXT("Fecha: %02d:%02d"),Seconds/60,Seconds%60),FLinearColor::White,MX,MY+Side+6.f);
        DrawText(FString::Printf(TEXT("Dano causado: %.0f%%"),DamagePercent),bOutside?FLinearColor(1.f,.65f,.25f):FLinearColor::White,MX,MY+Side+25.f);
        if (bOutside)
            DrawText(TEXT("FORA DA ZONA - APENAS ATAQUE REDUZIDO"),FLinearColor(1.f,.65f,.25f),24.f,102.f);
        else
            DrawText(TEXT("ZONA SEGURA"),FLinearColor::White,24.f,102.f);
        for (const auto& Entry : MapChests)
        {
            const AShadowLegendaryChest* Nearby=Entry.Get();
            if (!Nearby || !Mode || !Mode->IsRegisteredChest(Nearby) || Nearby->IsOpened()) continue;
            if (FVector::DistSquared2D(Hero->GetActorLocation(),Nearby->GetActorLocation())>FMath::Square(3500.f)) continue;
            const FVector ChestLocal=Arena->GetActorTransform().InverseTransformPosition(Nearby->GetActorLocation());
            Marker(ChestLocal,Nearby->GetChestColor(),7.f);
        }
        Marker(Local,FLinearColor(.2f,.9f,1.f),6.f);
        for (const auto& Entry : MapMonsters)
        {
            const AShadowTrainingTarget* Enemy=Entry.Get();
            if (Enemy && Enemy->Health>0.f)
                Marker(Arena->GetActorTransform().InverseTransformPosition(Enemy->GetActorLocation()),
                    Enemy->GetMonsterColor(),Enemy->Rank==EShadowMonsterRank::Boss?7.f:Enemy->Rank==EShadowMonsterRank::Elite?5.f:3.f);
        }
        DrawText(TEXT("N"),FLinearColor::White,MX+Side*.48f,MY+2.f);
        break;
    }
    DrawRect(FLinearColor::White,Canvas->SizeX*0.5f-2.f,Canvas->SizeY*0.5f-2.f,4.f,4.f);
    DrawCombatFeedback();
    DrawInventory(Hero);
}


void AShadowHUD::DrawKnightStatus(const AShadowHero* Hero,float X,float Y)
{
    if (Hero->HeroClass!=EShadowHeroClass::Knight || Hero->Health<=0.f) return;
    const int32 Step=Hero->GetKnightQStep();
    DrawText(FString::Printf(TEXT("R %.0f%%    Escudo %.0f%s"),Hero->GetKnightCharge(),Hero->GetKnightShield(),
        Hero->IsKnightLungeReady()?TEXT("    Marcha pronta"):TEXT("")),
        FLinearColor(.93f,.65f,.37f),X,Y,nullptr,.85f);
    if (Step>0)
        DrawText(FString::Printf(TEXT("Ruptura %d/3%s"),Step,
            Hero->GetSkillCooldown(0)<=0.f?TEXT("   [Q]"):TEXT("")),
            FLinearColor::White,X,Y+16.f,nullptr,.8f);
}

void AShadowHUD::DrawInventory(const AShadowHero* Hero)
{
    const AShadowPlayerController* PC=Cast<AShadowPlayerController>(PlayerOwner);
    if (!PC || !PC->IsInventoryOpen() || !Hero->CanManageInventory()) return;
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const FShadowInventoryLayout Layout(W,H);
    const float X=Layout.X,Y=Layout.Y,Width=Layout.Width,Height=Layout.Height;
    const float Scale=FMath::Clamp(W/1280.f,.55f,1.f);
    const FLinearColor Gold(1.f,.80f,.40f),White=FLinearColor::White;
    DrawRect(FLinearColor(.018f,.020f,.030f,.96f),X,Y,Width,Height);
    DrawText(FString::Printf(TEXT("INVENTARIO %d/%d | NIVEL %d/20"),Hero->Inventory.Num(),AShadowHero::InventoryCapacity,Hero->HeroLevel),Gold,X+12,Y+8,nullptr,Scale*1.15f);
    const FShadowEquipment Total=Hero->GetEquipmentStats();
    DrawText(FString::Printf(TEXT("HP %.0f/%.0f | ATQ +%.0f%% | CRIT %.0f%% | PROTECAO %.0f%%"),
        Hero->Health,Hero->MaxHealth,Total.Attack*100.f,FMath::Min(60.f,5.f+Total.CriticalChance*100.f),
        FShadowEquipment::Protection(Total.Armor,Total.Reduction)*100.f),White,X+12,Y+Height*.09f,nullptr,Scale);
    const int32 Selected=FMath::Clamp(PC->GetInventorySelection(),0,FMath::Max(0,Hero->Inventory.Num()-1));
    const float RowHeight=Layout.RowHeight;
    float MouseX=0.f,MouseY=0.f;
    const bool bMouse=PC->GetMousePosition(MouseX,MouseY);
    const int32 HoverRow=bMouse?Layout.HitRow(MouseX,MouseY,Hero->Inventory.Num()):INDEX_NONE;
    for (int32 I=0;I<Hero->Inventory.Num();++I)
    {
        const FShadowEquipment& Item=Hero->Inventory[I];
        const float RowY=Layout.RowY(I);
        if (I==HoverRow && I!=Selected) DrawRect(FLinearColor(.13f,.14f,.17f,.9f),X+6,RowY,Width-12,RowHeight-2);
        if (I==Selected) DrawRect(FLinearColor(.22f,.16f,.07f,.9f),X+6,RowY,Width-12,RowHeight-2);
        const bool bEquipped=I==Hero->EquippedWeapon || I==Hero->EquippedArmor;
        DrawText(FString::Printf(TEXT("%s%s%s"),I==Selected?TEXT("> "):TEXT(""),*Item.Label(),bEquipped?TEXT(" [EQUIPADO]"):TEXT("")),
            AShadowLoot::TierColor(Item.Tier),X+12,RowY+2,nullptr,Scale);
        DrawText(Item.Attributes(),White,X+20,RowY+RowHeight*.46f,nullptr,Scale*.82f);
    }
    if (Hero->Inventory.IsEmpty()) DrawText(TEXT("Mochila vazia. G coleta itens e abre baus."),White,X+12,Y+Height*.24f,nullptr,Scale);
    const TCHAR* Labels[]={TEXT("EQUIPAR [ENTER]"),TEXT("SOLTAR [X]"),TEXT("FECHAR [ESC]")};
    const int32 HoverButton=bMouse?Layout.HitButton(MouseX,MouseY):INDEX_NONE;
    for (int32 I=0;I<3;++I)
    {
        const float BX=Layout.ButtonX(I),BY=Layout.ButtonY();
        const bool bEnabled=I==2 || Hero->Inventory.IsValidIndex(Selected);
        DrawRect(!bEnabled?FLinearColor(.08f,.08f,.09f):I==HoverButton?FLinearColor(.34f,.24f,.10f):FLinearColor(.17f,.15f,.11f),BX,BY,Layout.ButtonWidth(),Layout.ButtonHeight());
        DrawText(Labels[I],bEnabled?Gold:FLinearColor(.5f,.5f,.5f),BX+8,BY+5,nullptr,Scale);
    }
    DrawText(TEXT("Clique: selecionar | Botao direito: equipar | Partida continua"),White,X+12,Y+Height*.95f,nullptr,Scale*.85f);
}

void AShadowHUD::DrawCombatFeedback()
{
    const AShadowPlayerController* PC=Cast<AShadowPlayerController>(PlayerOwner);
    if (!PC || !Canvas || !GetWorld() || PC->IsInventoryOpen()) return;
    const float Now=static_cast<float>(GetWorld()->GetTimeSeconds());
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const auto OnScreen=[W,H](const FVector2D& P)
    { return P.X>=0 && P.X<W && P.Y>=0 && P.Y<H; };
    for (const FShadowCombatFeedback& Event : PC->GetCombatFeedback())
    {
        const float Age=FMath::Max(0.f,Now-Event.CreatedAt);
        if (Age>=ShadowFeedbackRules::Lifetime) continue;
        FVector2D P;
        if (!PC->ProjectWorldLocationToScreen(Event.Position,P,true) || !OnScreen(P)) continue;
        const float Fade=1.f-Age/ShadowFeedbackRules::Lifetime;
        FLinearColor Color=Event.bIncoming?FLinearColor(1.f,.24f,.20f):
            Event.bCritical?FLinearColor(1.f,.69f,.14f):FLinearColor::White;
        Color.A=Fade;
        if (Age<ShadowFeedbackRules::EffectLifetime && !Event.bIncoming)
        {
            FLinearColor Effect=ShadowFeedbackRules::ClassColor(Event.ClassIndex,Event.Style>=3);
            const float Progress=Age/ShadowFeedbackRules::EffectLifetime;
            Effect.A=1.f-Progress;
            const float R=(Event.Style>=3?19.f:11.f)*(1.f+Progress);
            if (Event.Amount>0.f)
                for (int32 I=0;I<6;++I)
                {
                    const float Angle=I*PI/3.f;
                    const FVector2D D(FMath::Cos(Angle),FMath::Sin(Angle));
                    DrawLine(P.X+D.X*R*.4f,P.Y+D.Y*R*.4f,P.X+D.X*R,P.Y+D.Y*R,Effect,2.f);
                }
            if (Event.ClassIndex>=3)
            {
                FVector2D O;
                if (PC->ProjectWorldLocationToScreen(Event.Origin,O,true) && OnScreen(O))
                    DrawLine(O.X,O.Y,P.X,P.Y,Effect,Event.Style>=3?3.f:1.5f);
            }
        }
        if (Event.Amount<=0.f) continue;
        const FString Label=Event.bIncoming?FString::Printf(TEXT("-%.0f"),Event.Amount):
            Event.bCritical?FString::Printf(TEXT("%.0f CRIT"),Event.Amount):FString::Printf(TEXT("%.0f"),Event.Amount);
        const float X=P.X-20.f,Y=P.Y-18.f-55.f*Age;
        const float Scale=Event.bCritical?1.30f:1.f;
        DrawText(Label,FLinearColor(0,0,0,Fade*.85f),X+1,Y+1,nullptr,Scale);
        DrawText(Label,Color,X,Y,nullptr,Scale);
    }
}
