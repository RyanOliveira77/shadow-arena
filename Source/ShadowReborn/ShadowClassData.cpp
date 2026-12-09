#include "ShadowClassData.h"

const FShadowClassData& GetShadowClassData(EShadowHeroClass HeroClass)
{
    static const FShadowClassData Classes[]={
        {TEXT("Cavaleiro"),TEXT("Bastiao: 15% de reducao de dano"),150,420,620,18,.20f,.85f,24,900,
            {20,25,32},155,65,.56f,.18f,false,{
            {TEXT("Corte guardiao"),38,180,100,16,5,.25f,.65f},
            {TEXT("Investida"),42,245,60,20,7,.25f,.72f,.65f},
            {TEXT("Escudo atordoante"),28,145,65,14,7,.18f,.55f,1.1f},
            {TEXT("Baluarte"),65,240,150,30,15,.45f,1.05f,.8f}}},
        {TEXT("Lutador"),TEXT("Forca: +10% dano de ataques basicos"),120,490,735,28,.45f,1,22,1100,
            {25,30,38},150,70,.44f,.14f,false,{
            {TEXT("Punho ascendente"),40,165,70,15,5,.18f,.55f,.75f},
            {TEXT("Chute giratorio"),48,205,115,20,7,.25f,.7f,0,2.f},
            {TEXT("Impacto"),32,155,85,18,8,.20f,.55f,1.35f},
            {TEXT("Terremoto"),78,255,160,32,16,.45f,1.1f,1.5f}}},
        {TEXT("Assassino"),TEXT("Emboscada: +30% dano pelas costas"),85,560,840,22,.65f,1,16,1350,
            {29,34,44},145,48,.35f,.11f,false,{
            {TEXT("Corte rapido"),50,165,55,14,4,.12f,.38f},
            {TEXT("Perfuracao"),65,235,45,20,7,.16f,.48f},
            {TEXT("Tendao cortado"),38,150,55,15,8,.14f,.45f,0,3.f},
            {TEXT("Execucao"),115,185,65,34,18,.32f,.75f}}},
        {TEXT("Mago"),TEXT("Arcano: +15% dano de habilidades"),80,445,670,24,.65f,1,24,1000,
            {19,21,26},1100,35,.64f,.28f,true,{
            {TEXT("Rajada arcana"),52,1400,45,17,5,.32f,.75f,0,0,true},
            {TEXT("Gelo"),42,1050,100,21,8,.38f,.85f,0,3.f},
            {TEXT("Prisão arcana"),30,900,95,20,10,.35f,.8f,1.25f},
            {TEXT("Tempestade"),95,1000,200,36,19,.65f,1.3f}}},
        {TEXT("Arqueiro"),TEXT("Precisao: +20% dano a partir de 8 m"),90,510,765,22,.6f,1,20,1200,
            {23,25,32},1500,28,.52f,.23f,true,{
            {TEXT("Flecha perfurante"),57,1800,35,16,5,.30f,.68f,0,0,true},
            {TEXT("Tiro de dispersao"),43,900,140,18,7,.24f,.62f,0,0,false},
            {TEXT("Flecha de lentidao"),34,1400,40,17,8,.28f,.65f,0,3.f,true},
            {TEXT("Salva de flechas"),85,1450,160,32,17,.55f,1.1f}}}
    };
    return Classes[FMath::Clamp(static_cast<int32>(HeroClass),0,4)];
}
