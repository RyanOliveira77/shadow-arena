#include "ShadowHUD.h"
#include "ShadowHero.h"
#include "ShadowLoot.h"
#include "ShadowLegendaryChest.h"
#include "ShadowGameMode.h"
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
    if (!Hero->bClassSelected)
    {
        const float Left=Canvas->SizeX*.10f;
        DrawRect(FLinearColor(.025f,.025f,.04f,.94f),0,0,Canvas->SizeX,Canvas->SizeY);
        DrawText(TEXT("SHADOW REBORN - Escolha sua classe"),FLinearColor::White,Left,Canvas->SizeY*.12f,nullptr,1.5f);
        for (int32 I=0;I<5;++I)
        {
            const auto& D=GetShadowClassData(static_cast<EShadowHeroClass>(I));
            const float Y=Canvas->SizeY*(.24f+I*.12f);
            DrawText(FString::Printf(TEXT("[F%d] %s | %.0f HP"),I+1,D.Name,D.Health),FLinearColor::White,Left,Y);
            DrawText(D.Passive,FLinearColor(.75f,.76f,.82f),Left,Y+22.f);
        }
        DrawText(TEXT("A classe fica fixa durante a partida."),FLinearColor::White,Left,Canvas->SizeY*.88f);
        return;
    }
    const AShadowGameMode* MatchMode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    if (MatchMode && MatchMode->IsBattleRoyale())
    {
        const float CX=Canvas->SizeX*.5f;
        DrawText(FString::Printf(TEXT("Vivos: %d/%d | Eliminacoes: %d"),MatchMode->GetAliveCount(),MatchMode->GetStartingCount(),Hero->Eliminations),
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
            DrawText(TEXT("[T] Nova partida"),FLinearColor::White,CX-90.f,Canvas->SizeY*.62f);
            return;
        }
        if (Hero->Health<=0.f)
            DrawText(TEXT("ELIMINADO - partida continua sem ressurgimento"),FLinearColor(1.f,.4f,.25f),CX-190.f,Canvas->SizeY*.24f);
    }
    const float X = 24.f, Y = Canvas->SizeY - 140.f, W = 260.f;
    DrawRect(FLinearColor(0.03f,0.03f,0.03f,0.85f), X,Y,W,20.f);
    DrawRect(FLinearColor(0.65f,0.08f,0.08f), X,Y,W*FMath::Clamp(Hero->Health/FMath::Max(1.f,Hero->MaxHealth),0.f,1.f),20.f);
    DrawText(FString::Printf(TEXT("HP %.0f / %.0f"), Hero->Health,Hero->MaxHealth),FLinearColor::White,X+6.f,Y);
    DrawRect(FLinearColor(0.03f,0.03f,0.03f,0.85f),X,Y+27.f,W,20.f);
    DrawRect(FLinearColor(0.15f,0.7f,0.3f),X,Y+27.f,W*FMath::Clamp(Hero->Stamina/100.f,0.f,1.f),20.f);
    DrawText(FString::Printf(TEXT("Vigor %.0f / 100"),Hero->Stamina),FLinearColor::White,X+6.f,Y+27.f);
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
    DrawText(FString::Printf(TEXT("Espada: %s (+%.0f%% dano)"),*AShadowLoot::TierName(Hero->WeaponTier),AShadowLoot::WeaponBonus(Hero->WeaponTier)*100.f),AShadowLoot::TierColor(Hero->WeaponTier),X,130.f);
    DrawText(FString::Printf(TEXT("Armadura: %s (-%.0f%% dano recebido)"),*AShadowLoot::TierName(Hero->ArmorTier),AShadowLoot::ArmorReduction(Hero->ArmorTier)*100.f),AShadowLoot::TierColor(Hero->ArmorTier),X,150.f);
    DrawText(FString::Printf(TEXT("[1] Pocoes: %d/3 | %.1fs"),Hero->PotionCount,Hero->GetPotionCooldown()),FLinearColor::White,X,170.f);
    const AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>();
    const AShadowLegendaryChest* Chest=Mode ? Mode->GetLegendaryChest() : nullptr;
    if (IsValid(Chest))
    {
        DrawText(Chest->IsOpened()?TEXT("Bau lendario: aberto"):TEXT("Bau lendario: disponivel"),AShadowLoot::TierColor(5),X,190.f);
        if (Chest->CanInteract(Hero))
            DrawText(TEXT("[G] Abrir bau lendario"),AShadowLoot::TierColor(5),Canvas->SizeX*.5f-115.f,Canvas->SizeY*.5f+16.f);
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
        const float DebuffRemaining=Hero->GetFogDebuffRemaining();
        const int32 Seconds=FMath::CeilToInt(FMath::Max(0.f,AShadowArena::ClosingSeconds-Arena->GetMatchSeconds()));
        DrawText(FString::Printf(TEXT("Zona: %02d:%02d"),Seconds/60,Seconds%60),FLinearColor::White,MX,MY+Side+6.f);
        DrawText(FString::Printf(TEXT("Dano: %.0f%%"),DamagePercent),(bOutside || DebuffRemaining>0.f)?FLinearColor(1.f,.45f,.2f):FLinearColor::White,MX,MY+Side+25.f);
        if (bOutside)
            DrawText(TEXT("FORA DA ZONA - DANO REDUZIDO"),FLinearColor(1.f,.45f,.2f),24.f,102.f);
        else if (DebuffRemaining>0.f)
            DrawText(FString::Printf(TEXT("NEVOA: debuff %.1fs restantes"),DebuffRemaining),FLinearColor(1.f,.45f,.2f),24.f,102.f);
        Marker(Local,FLinearColor(.2f,.9f,1.f),6.f);
        for (TActorIterator<AShadowTrainingTarget> Enemy(GetWorld());Enemy;++Enemy)
            if (Enemy->Health>0.f) Marker(Arena->GetActorTransform().InverseTransformPosition(Enemy->GetActorLocation()),Enemy->GetMonsterColor(),Enemy->Rank==EShadowMonsterRank::Boss?7.f:Enemy->Rank==EShadowMonsterRank::Elite?5.f:3.f);
        DrawText(TEXT("N"),FLinearColor::White,MX+Side*.48f,MY+2.f);
        break;
    }
    DrawRect(FLinearColor::White,Canvas->SizeX*0.5f-2.f,Canvas->SizeY*0.5f-2.f,4.f,4.f);
}
