#include "ShadowHUD.h"
#include "ShadowHero.h"
#include "ShadowInventoryLayout.h"
#include "ShadowLoot.h"
#include "ShadowLegendaryChest.h"
#include "ShadowGameMode.h"
#include "ShadowGameState.h"
#include "ShadowGameInstance.h"
#include "ShadowPlayerState.h"
#include "ShadowPlayerController.h"
#include "Engine/World.h"
#include "ShadowArena.h"
#include "ShadowTrainingTarget.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

void AShadowHUD::DrawHUD()
{
    Super::DrawHUD();
    const AShadowHero* Hero = PlayerOwner ? Cast<AShadowHero>(PlayerOwner->GetPawn()) : nullptr;
    if (!Hero || !Canvas) return;
    const AShadowGameMode* MatchMode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const AShadowGameState* PublicState=GetWorld()->GetGameState<AShadowGameState>();
    const FShadowMatchSnapshot* MatchData=PublicState?&PublicState->GetSnapshot():nullptr;
    if (GetWorld()->GetNetMode()!=NM_Standalone && MatchData && MatchData->Phase!=EShadowMatchPhase::Waiting)
    {
        const float W=Canvas->SizeX,H=Canvas->SizeY;
        const FLinearColor Gold(1.f,.8f,.35f);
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
            const AShadowTrainingTarget* NearbyMonster=nullptr;
            double BestDistance=FMath::Square(1200.f);
            for (TActorIterator<AShadowTrainingTarget> It(GetWorld());It;++It)
            {
                const double D=FVector::DistSquared(Hero->GetActorLocation(),It->GetActorLocation());
                if (It->Health>0.f && D<BestDistance) { NearbyMonster=*It; BestDistance=D; }
            }
            if (NearbyMonster)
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
        const float Radius=MatchData->SafeRadius/AShadowArena::MapSize*Side;
        for (int32 I=0;I<96;++I)
        {
            const float A=2.f*PI*I/96.f,B=2.f*PI*(I+1)/96.f;
            const FVector2D P(MX+Side*.5f+Radius*FMath::Cos(A),MY+Side*.5f+Radius*FMath::Sin(A));
            const FVector2D Q(MX+Side*.5f+Radius*FMath::Cos(B),MY+Side*.5f+Radius*FMath::Sin(B));
            if (P.X>=MX && P.X<=MX+Side && P.Y>=MY && P.Y<=MY+Side && Q.X>=MX && Q.X<=MX+Side && Q.Y>=MY && Q.Y<=MY+Side)
                DrawLine(P.X,P.Y,Q.X,Q.Y,FLinearColor(.85f,.9f,1.f),2.f);
        }
        for (TActorIterator<AShadowLegendaryChest> It(GetWorld());It;++It)
            if (!It->IsOpened() && FVector::DistSquared2D(Hero->GetActorLocation(),It->GetActorLocation())<=FMath::Square(3500.f))
                MapMarker(It->GetActorLocation(),It->GetChestColor(),7.f);
        for (TActorIterator<AShadowTrainingTarget> It(GetWorld());It;++It)
            if (It->Health>0.f && FVector::DistSquared2D(Hero->GetActorLocation(),It->GetActorLocation())<=FMath::Square(3500.f))
                MapMarker(It->GetActorLocation(),It->GetMonsterColor(),4.f);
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
        DrawRect(FLinearColor(.025f,.025f,.04f,.87f),16,16,PanelWidth,390);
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
        DrawText(FString::Printf(TEXT("Minimo %d humanos; todos prontos iniciam."),MatchData?MatchData->MinimumHumans:2),FLinearColor::White,28,342,nullptr,.85f);
        DrawText(MatchData && MatchData->bRoomProtected?TEXT("Sala com codigo de acesso | LAN"):TEXT("Sala aberta por IP | LAN"),
            FLinearColor::White,28,364,nullptr,.85f);
        return;
    }
    if (MatchMode && MatchMode->GetMenuScreen()!=EShadowMenuScreen::Match)
    {
        const auto Screen=MatchMode->GetMenuScreen();
        const float Left=Canvas->SizeX*.08f;
        const float Top=Canvas->SizeY*.09f;
        const float H=Canvas->SizeY;
        const FLinearColor Gold(1.f,.8f,.35f), Muted(.70f,.72f,.78f);
        if (Screen==EShadowMenuScreen::Lobby)
        {
            DrawRect(FLinearColor(.025f,.025f,.04f,.95f),0,0,Canvas->SizeX*.32f,H);
            DrawRect(FLinearColor(.025f,.025f,.04f,.95f),Canvas->SizeX*.69f,0,Canvas->SizeX*.31f,H);
            DrawRect(FLinearColor(.025f,.025f,.04f,.90f),0,H*.79f,Canvas->SizeX,H*.21f);
        }
        else if (Screen==EShadowMenuScreen::Main && !(Cast<AShadowPlayerController>(PlayerOwner) && Cast<AShadowPlayerController>(PlayerOwner)->IsAccountMenuOpen()))
        {
            const float W=Canvas->SizeX;
            DrawRect(FLinearColor(.012f,.016f,.026f,.96f),0,0,W*.43f,H);
            for (int32 I=0;I<8;++I)
                DrawRect(FLinearColor(.012f,.016f,.026f,.48f*(1.f-I/8.f)),W*(.43f+I*.014f),0,W*.014f,H);
            DrawRect(FLinearColor(.66f,.46f,.19f,.9f),Left,H*.17f,W*.25f,2.f);
            DrawRect(FLinearColor(.012f,.016f,.026f,.82f),W*.55f,H*.88f,W*.45f,H*.12f);
            DrawText(TEXT("SHADOW REBORN  /  PREVIA 3D"),Gold,W*.59f,H*.91f,nullptr,.85f);
        }
        else DrawRect(FLinearColor(.025f,.025f,.04f,.97f),0,0,Canvas->SizeX,H);
        DrawText(TEXT("SHADOW REBORN"),Gold,Left,Top,nullptr,1.75f);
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
            DrawText(TEXT("BATTLE ROYALE  /  PvPvE"),Muted,Left,H*.21f,nullptr,.9f);
            const float ButtonWidth=Canvas->SizeX*.30f;
            for (int32 I=0;I<3;++I)
            {
                const float Y=H*(.32f+I*.09f);
                DrawRect(I==0?FLinearColor(.23f,.16f,.07f,.95f):FLinearColor(.07f,.08f,.10f,.9f),Left-8,Y-5,ButtonWidth,H*.07f);
                DrawRect(I==0?Gold:Muted,Left-8,Y-5,2.f,H*.07f);
            }
            DrawText(TEXT("[ENTER] Jogar offline"),Gold,Left,H*.32f,nullptr,1.12f);
            DrawText(TEXT("[O] Multiplayer LAN"),FLinearColor::White,Left,H*.41f);
            DrawText(TEXT("[H] Controles  [F8] Conta"),FLinearColor::White,Left,H*.50f);
            if (const UShadowGameInstance* Instance=Cast<UShadowGameInstance>(GetWorld()->GetGameInstance()))
            {
                if (const UShadowLocalProfile* Profile=Instance->GetLocalProfile())
                {
                    DrawText(FString::Printf(TEXT("Perfil local: %s"),*Profile->DisplayName),Gold,Left,H*.65f);
                    DrawText(FString::Printf(TEXT("Partidas: %d | Vitorias: %d | Eliminacoes: %d"),Profile->Matches,Profile->Wins,Profile->Eliminations),
                        FLinearColor::White,Left,H*.71f,nullptr,.9f);
                    DrawText(Profile->BestPlacement>0?FString::Printf(TEXT("Melhor colocacao: %d"),Profile->BestPlacement):TEXT("Melhor colocacao: --"),
                        Muted,Left,H*.76f,nullptr,.9f);
                    DrawText(TEXT("Perfil offline separado"),Muted,Left,H*.82f,nullptr,.8f);
                    if (!Instance->WasProfileSaved()) DrawText(TEXT("Perfil ainda nao salvo ou indisponivel para gravacao."),Muted,Left,H*.87f,nullptr,.8f);
                }
            }
        }
        else if (Screen==EShadowMenuScreen::Lobby)
        {
            DrawText(TEXT("ESCOLHA SUA CLASSE"),Gold,Left,H*.20f);
            DrawText(TEXT("PREVIA 3D"),Gold,Canvas->SizeX*.43f,H*.08f);
            const int32 Selected=MatchMode->GetLobbyClass();
            const auto& Data=GetShadowClassData(static_cast<EShadowHeroClass>(Selected));
            for (int32 I=0;I<5;++I)
            {
                const auto& D=GetShadowClassData(static_cast<EShadowHeroClass>(I));
                const float Row=H*(.29f+I*.065f);
                if (Selected==I) DrawRect(FLinearColor(.24f,.18f,.08f,.85f),Left-8.f,Row-3.f,Canvas->SizeX*.23f,H*.058f);
                DrawText(FString::Printf(TEXT("[F%d] %s | %.0f HP"),I+1,D.Name,D.Health),Selected==I?Gold:FLinearColor::White,Left,Row);
            }
            const float Detail=Canvas->SizeX*.70f;
            DrawText(Data.Name,Gold,Detail,H*.29f,nullptr,1.2f);
            DrawText(Data.Passive,Muted,Detail,H*.36f,nullptr,.8f);
            for (int32 I=0;I<4;++I)
            {
                static const TCHAR* Keys[]={TEXT("Q"),TEXT("E"),TEXT("F"),TEXT("R")};
                DrawText(FString::Printf(TEXT("%s - %s"),Keys[I],Data.Skills[I].Name),FLinearColor::White,Detail,H*(.43f+I*.055f),nullptr,.9f);
            }
            const int32 Bots=MatchMode->GetLobbyBots();
            DrawText(Bots==0?TEXT("Modo treino solo"):TEXT("Modo Battle Royale"),Gold,Left,H*.81f);
            DrawText(FString::Printf(TEXT("Setas esquerda/direita: %d bots | %d competidores previstos"),Bots,Bots+1),FLinearColor::White,Left,H*.87f);
            DrawText(TEXT("[ENTER] Iniciar partida     [ESC] Voltar"),Gold,Left,H*.93f);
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
    if (Hero->IsStunned()) DrawText(TEXT("ATORDOADO"),FLinearColor(1.f,.5f,.2f),X,234.f);
    const AShadowTrainingTarget* Closest = nullptr;
    float BestDist = FMath::Square(1200.f);
    for (TActorIterator<AShadowTrainingTarget> It(GetWorld()); It; ++It)
    {
        const float D = FVector::DistSquared(It->GetActorLocation(),Hero->GetActorLocation());
        if (It->Health > 0.f && D < BestDist) { BestDist=D; Closest=*It; }
    }
    if (Closest)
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
        const float Radius=Arena->GetSafeRadius()/AShadowArena::MapSize*Side;
        const float CX=MX+Side*.5f, CY=MY+Side*.5f;
        constexpr int32 Segments=128;
        for (int32 I=0;I<Segments;++I)
        {
            const float A=2.f*PI*I/Segments, B=2.f*PI*(I+1)/Segments;
            const FVector2D P(CX+Radius*FMath::Cos(A),CY+Radius*FMath::Sin(A));
            const FVector2D Q(CX+Radius*FMath::Cos(B),CY+Radius*FMath::Sin(B));
            if (P.X>=MX && P.X<=MX+Side && P.Y>=MY && P.Y<=MY+Side &&
                Q.X>=MX && Q.X<=MX+Side && Q.Y>=MY && Q.Y<=MY+Side)
                DrawLine(P.X,P.Y,Q.X,Q.Y,FLinearColor(.85f,.9f,1.f),2.f);
        }
        const bool bOutside=Arena->IsOutsideSafeZone(Hero->GetActorLocation());
        const float DamagePercent=Hero->GetFogDamageMultiplier()*100.f;
        const int32 Seconds=FMath::CeilToInt(FMath::Max(0.f,AShadowArena::SecondsToNextStage(Arena->GetMatchSeconds())));
        DrawText(FString::Printf(TEXT("Fecha: %02d:%02d"),Seconds/60,Seconds%60),FLinearColor::White,MX,MY+Side+6.f);
        DrawText(FString::Printf(TEXT("Dano causado: %.0f%%"),DamagePercent),bOutside?FLinearColor(1.f,.65f,.25f):FLinearColor::White,MX,MY+Side+25.f);
        if (bOutside)
            DrawText(TEXT("FORA DA ZONA - APENAS ATAQUE REDUZIDO"),FLinearColor(1.f,.65f,.25f),24.f,102.f);
        else
            DrawText(TEXT("ZONA SEGURA"),FLinearColor::White,24.f,102.f);
        for (TActorIterator<AShadowLegendaryChest> ChestIt(GetWorld());ChestIt;++ChestIt)
        {
            const AShadowLegendaryChest* Nearby=*ChestIt;
            if (!Mode || !Mode->IsRegisteredChest(Nearby) || Nearby->IsOpened()) continue;
            if (FVector::DistSquared2D(Hero->GetActorLocation(),Nearby->GetActorLocation())>FMath::Square(3500.f)) continue;
            const FVector ChestLocal=Arena->GetActorTransform().InverseTransformPosition(Nearby->GetActorLocation());
            Marker(ChestLocal,Nearby->GetChestColor(),7.f);
        }
        Marker(Local,FLinearColor(.2f,.9f,1.f),6.f);
        for (TActorIterator<AShadowTrainingTarget> Enemy(GetWorld());Enemy;++Enemy)
            if (Enemy->Health>0.f) Marker(Arena->GetActorTransform().InverseTransformPosition(Enemy->GetActorLocation()),Enemy->GetMonsterColor(),Enemy->Rank==EShadowMonsterRank::Boss?7.f:Enemy->Rank==EShadowMonsterRank::Elite?5.f:3.f);
        DrawText(TEXT("N"),FLinearColor::White,MX+Side*.48f,MY+2.f);
        break;
    }
    DrawRect(FLinearColor::White,Canvas->SizeX*0.5f-2.f,Canvas->SizeY*0.5f-2.f,4.f,4.f);
    DrawCombatFeedback();
    DrawInventory(Hero);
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
