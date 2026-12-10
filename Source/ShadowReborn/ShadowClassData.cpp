#include "ShadowClassData.h"

const FShadowClassData& GetShadowClassData(EShadowHeroClass HeroClass)
{
    static const FShadowClassData Classes[]={
        {TEXT("Cavaleiro"),TEXT("Marcha de Ferro: reduz dano frontal ao avancar"),150,420,620,.20f,1.f,
            {20,25,32},155,65,.56f,.18f,false,{
            {TEXT("Ruptura Crescente"),25,180,85,12,.23f,.58f},
            {TEXT("Investida de Ferro"),15,280,60,15,.45f,.57f,.65f,0.f,true},
            {TEXT("Grito do Bastiao"),0,380,0,19,.25f,.52f},
            {TEXT("Aco Represado"),25,250,130,40,.65f,1.02f}}},
        {TEXT("Lutador"),TEXT("Forca: +10% dano de ataques basicos"),120,490,735,.45f,1,
            {25,30,38},150,70,.44f,.14f,false,{
            {TEXT("Punho ascendente"),40,165,70,5,.18f,.55f,.75f},
            {TEXT("Chute giratorio"),48,205,115,7,.25f,.7f,0,2.f},
            {TEXT("Impacto"),32,155,85,8,.20f,.55f,1.35f},
            {TEXT("Terremoto"),78,255,160,16,.45f,1.1f,1.5f}}},
        {TEXT("Assassino"),TEXT("Emboscada: +30% dano pelas costas"),85,560,840,.65f,1,
            {29,34,44},145,48,.35f,.11f,false,{
            {TEXT("Corte rapido"),50,165,55,4,.12f,.38f},
            {TEXT("Perfuracao"),65,235,45,7,.16f,.48f},
            {TEXT("Tendao cortado"),38,150,55,8,.14f,.45f,0,3.f},
            {TEXT("Execucao"),115,185,65,18,.32f,.75f}}},
        {TEXT("Mago"),TEXT("Arcano: +15% dano de habilidades"),80,445,670,.65f,1,
            {19,21,26},1100,35,.64f,.28f,true,{
            {TEXT("Rajada arcana"),52,1400,45,5,.32f,.75f,0,0,true},
            {TEXT("Gelo"),42,1050,100,8,.38f,.85f,0,3.f},
            {TEXT("Prisão arcana"),30,900,95,10,.35f,.8f,1.25f},
            {TEXT("Tempestade"),95,1000,200,19,.65f,1.3f}}},
        {TEXT("Arqueiro"),TEXT("Precisao: +20% dano a partir de 8 m"),90,510,765,.6f,1,
            {23,25,32},1500,28,.52f,.23f,true,{
            {TEXT("Flecha perfurante"),57,1800,35,5,.30f,.68f,0,0,true},
            {TEXT("Tiro de dispersao"),43,900,140,7,.24f,.62f,0,0,false},
            {TEXT("Flecha de lentidao"),34,1400,40,8,.28f,.65f,0,3.f,true},
            {TEXT("Salva de flechas"),85,1450,160,17,.55f,1.1f}}}
    };
    return Classes[FMath::Clamp(static_cast<int32>(HeroClass),0,4)];
}
