#include "ShadowHUD.h"
#include "ShadowHero.h"
#include "ShadowTrainingTarget.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

void AShadowHUD::DrawHUD()
{
    Super::DrawHUD();
    const AShadowHero* Hero = PlayerOwner ? Cast<AShadowHero>(PlayerOwner->GetPawn()) : nullptr;
    if (!Hero || !Canvas) return;
    const float X = 24.f, Y = Canvas->SizeY - 140.f, W = 260.f;
    DrawRect(FLinearColor(0.03f,0.03f,0.03f,0.85f), X,Y,W,20.f);
    DrawRect(FLinearColor(0.65f,0.08f,0.08f), X,Y,W*FMath::Clamp(Hero->Health/100.f,0.f,1.f),20.f);
    DrawText(FString::Printf(TEXT("HP %.0f / 100"), Hero->Health),FLinearColor::White,X+6.f,Y);
    DrawRect(FLinearColor(0.03f,0.03f,0.03f,0.85f),X,Y+27.f,W,20.f);
    DrawRect(FLinearColor(0.15f,0.7f,0.3f),X,Y+27.f,W*FMath::Clamp(Hero->Stamina/100.f,0.f,1.f),20.f);
    DrawText(FString::Printf(TEXT("Vigor %.0f / 100"),Hero->Stamina),FLinearColor::White,X+6.f,Y+27.f);
    DrawText(TEXT("LMB combo | RMB guarda | Space salto | Alt esquiva | Shift corrida"),FLinearColor::White,X,Y+54.f);
    FString Skills;
    for (int32 Index=0; Index<4; ++Index)
    {
        static const TCHAR* Names[] = {TEXT("Q Corte"), TEXT("E Estocada"), TEXT("F Escudo"), TEXT("R Ruptura")};
        Skills += FString::Printf(TEXT("%s %.1fs   "),Names[Index],Hero->GetSkillCooldown(Index));
    }
    DrawText(Skills,FLinearColor::White,X,Y+80.f);
    DrawText(FString::Printf(TEXT("Combo: %d | %s"),Hero->GetComboStep(),Hero->Health <= 0.f ? TEXT("Derrotado - T reinicia") : Hero->IsGuarding() ? TEXT("Guardando") : TEXT("Treino")),FLinearColor::White,X,24.f);
    const AShadowTrainingTarget* Closest = nullptr;
    float BestDist = FMath::Square(600.f);
    for (TActorIterator<AShadowTrainingTarget> It(GetWorld()); It; ++It)
    {
        const float D = FVector::DistSquared(It->GetActorLocation(),Hero->GetActorLocation());
        if (It->Health > 0.f && D < BestDist) { BestDist=D; Closest=*It; }
    }
    if (Closest)
    {
        DrawText(FString::Printf(TEXT("Inimigo: %.0f / 180 HP"),Closest->Health),FLinearColor::White,X,48.f);
        if (Closest->IsWindingUp()) DrawText(TEXT("ATAQUE INIMIGO - defenda ou esquive!"),FLinearColor(1.f,.55f,.1f),X,72.f);
        else if (Closest->IsStaggered()) DrawText(TEXT("Inimigo desequilibrado"),FLinearColor::White,X,72.f);
    }
    DrawRect(FLinearColor::White,Canvas->SizeX*0.5f-2.f,Canvas->SizeY*0.5f-2.f,4.f,4.f);
}
