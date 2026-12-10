#include "ShadowLoot.h"
#include "ShadowGameMode.h"
#include "Net/UnrealNetwork.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

AShadowLoot::AShadowLoot()
{
    PrimaryActorTick.bCanEverTick=false;
    bReplicates=true;
    SetReplicateMovement(true);
    SetNetCullDistanceSquared(FMath::Square(10000.f));
    Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LootMesh"));
    SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Cube.Succeeded()) Mesh->SetStaticMesh(Cube.Object);
    Glow=CreateDefaultSubobject<UPointLightComponent>(TEXT("RarityGlow"));
    Glow->SetupAttachment(Mesh);
    Glow->SetCastShadows(false);
    Glow->SetAttenuationRadius(120.f);
    Glow->SetIntensity(90.f);
}

void AShadowLoot::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority())
    {
        if (!bInitialized) InitializeLoot(Kind,Tier);
        SetLifeSpan(90.f);
        if (AShadowGameMode* Mode=GetWorld()->GetAuthGameMode<AShadowGameMode>()) Mode->RegisterRoundLoot(this);
    }
    else OnRepLoot();
}

int32 AShadowLoot::RollTier(float Roll)
{
    return Roll<.45f ? 1 : Roll<.75f ? 2 : Roll<.90f ? 3 : Roll<.98f ? 4 : 5;
}

float AShadowLoot::WeaponBonus(int32 Value)
{
    static const float Bonus[]={0.f,.10f,.20f,.35f,.50f,.75f};
    return Bonus[FMath::Clamp(Value,0,5)];
}

float AShadowLoot::ArmorReduction(int32 Value)
{
    static const float Reduction[]={0.f,.05f,.10f,.15f,.20f,.30f};
    return Reduction[FMath::Clamp(Value,0,5)];
}

FString AShadowLoot::TierName(int32 Value)
{
    static const TCHAR* Names[]={TEXT("Inicial"),TEXT("Comum"),TEXT("Incomum"),TEXT("Raro"),TEXT("Epico"),TEXT("Lendario")};
    return Names[FMath::Clamp(Value,0,5)];
}

FLinearColor AShadowLoot::TierColor(int32 Value)
{
    static const FLinearColor Colors[]={FLinearColor::Gray,FLinearColor::White,FLinearColor(.15f,1.f,.2f),FLinearColor(.15f,.45f,1.f),FLinearColor(.65f,.2f,1.f),FLinearColor(1.f,.55f,.08f)};
    return Colors[FMath::Clamp(Value,0,5)];
}

void AShadowLoot::InitializeLoot(EShadowLootKind NewKind,int32 NewTier)
{
    if (!HasAuthority()) return;
    Kind=NewKind;
    Tier=Kind==EShadowLootKind::Potion ? 1 : FMath::Clamp(NewTier,1,5);
    Equipment=FShadowEquipment::Roll(Kind,Tier);
    bInitialized=true;
    OnRepLoot();
    ForceNetUpdate();
}

void AShadowLoot::OnRepLoot()
{
    const FVector Size=Kind==EShadowLootKind::Weapon ? FVector(.8,.08,.08) :
        Kind==EShadowLootKind::Armor ? FVector(.32,.42,.12) : FVector(.16,.16,.32);
    Mesh->SetRelativeScale3D(Size);
    Glow->SetLightColor(TierColor(Tier));
}

FString AShadowLoot::GetLootName() const
{
    if (Kind==EShadowLootKind::Potion) return TEXT("Pocao de cura");
    return FString::Printf(TEXT("%s - %s"),Kind==EShadowLootKind::Weapon?TEXT("Espada"):TEXT("Armadura"),*TierName(Tier));
}

void AShadowLoot::SpawnRandomDrop(UWorld* World,const FVector& Position)
{
    if (!World || World->GetNetMode()==NM_Client) return;
    const float Roll=FMath::FRand();
    const EShadowLootKind Type=Roll<.40f ? EShadowLootKind::Weapon : Roll<.75f ? EShadowLootKind::Armor : EShadowLootKind::Potion;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if (AShadowLoot* Item=World->SpawnActor<AShadowLoot>(AShadowLoot::StaticClass(),Position,FRotator::ZeroRotator,Params))
        Item->InitializeLoot(Type,RollTier(FMath::FRand()));
}

int32 AShadowLoot::RollMonsterTier(int32 MonsterRank,float Roll)
{
    if (MonsterRank>=2) return Roll<.90f ? 4 : 5;
    if (MonsterRank==1) return Roll<.75f ? 3 : Roll<.97f ? 4 : 5;
    return RollTier(Roll);
}

void AShadowLoot::SpawnMonsterDrop(UWorld* World,const FVector& Position,int32 MonsterRank)
{
    if (!World || World->GetNetMode()==NM_Client) return;
    if (MonsterRank<=0) { SpawnRandomDrop(World,Position); return; }
    const int32 Count=MonsterRank>=2 ? 2 : 1;
    for (int32 I=0;I<Count;++I)
    {
        const EShadowLootKind Type=FMath::RandBool()?EShadowLootKind::Weapon:EShadowLootKind::Armor;
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FVector Offset(0.f,Count==2 ? (I==0?-45.f:45.f) : 0.f,0.f);
        if (AShadowLoot* Item=World->SpawnActor<AShadowLoot>(AShadowLoot::StaticClass(),Position+Offset,FRotator::ZeroRotator,Params))
            Item->InitializeLoot(Type,RollMonsterTier(MonsterRank,FMath::FRand()));
    }
}

void AShadowLoot::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadowLoot,Kind);
    DOREPLIFETIME(AShadowLoot,Tier);
    DOREPLIFETIME(AShadowLoot,Equipment);
}


FShadowEquipment FShadowEquipment::Roll(EShadowLootKind Type,int32 Rarity)
{
    FShadowEquipment Item;
    Item.Kind=Type;
    Item.Tier=FMath::Clamp(Rarity,1,5);
    if (Type==EShadowLootKind::Potion) return Item;
    const float T=static_cast<float>(Item.Tier);
    if (Type==EShadowLootKind::Weapon)
    {
        Item.Attack=AShadowLoot::WeaponBonus(Item.Tier)*FMath::FRandRange(.75f,1.25f);
        Item.CriticalChance=T*FMath::FRandRange(.008f,.035f);
        Item.CriticalBonus=T*FMath::FRandRange(.02f,.08f);
    }
    else
    {
        Item.Armor=T*FMath::FRandRange(3.f,9.f);
        Item.Reduction=T*FMath::FRandRange(.006f,.022f);
        Item.BonusHealth=T*FMath::FRandRange(5.f,15.f);
    }
    // One variable secondary attribute on either type.
    switch (FMath::RandRange(0,3))
    {
        case 0: Item.BonusHealth+=T*FMath::FRandRange(2.f,6.f); break;
        case 1: Item.CriticalChance+=T*.012f; break;
        case 2: Item.Armor+=T*2.f; break;
        case 3: Item.Attack+=T*.018f; break;
    }
    return Item;
}

float FShadowEquipment::Protection(float ArmorValue,float ReductionValue)
{
    const float A=FMath::Max(0.f,ArmorValue);
    return FMath::Clamp(1.f-(100.f/(100.f+A))*(1.f-FMath::Clamp(ReductionValue,0.f,.65f)),0.f,.65f);
}

bool FShadowEquipment::IsValidEquipment() const
{
    return (Kind==EShadowLootKind::Weapon || Kind==EShadowLootKind::Armor) &&
        Tier>=1 && Tier<=5 &&
        FMath::IsFinite(Attack) && Attack>=0.f &&
        FMath::IsFinite(CriticalChance) && CriticalChance>=0.f &&
        FMath::IsFinite(CriticalBonus) && CriticalBonus>=0.f &&
        FMath::IsFinite(Armor) && Armor>=0.f &&
        FMath::IsFinite(Reduction) && Reduction>=0.f &&
        FMath::IsFinite(BonusHealth) && BonusHealth>=0.f;
}

float FShadowEquipment::Score() const
{
    return Attack*100.f+CriticalChance*85.f+CriticalBonus*35.f+Armor*.65f+Reduction*100.f+BonusHealth*.35f;
}

FString FShadowEquipment::Label() const
{
    return FString::Printf(TEXT("%s %s"),Kind==EShadowLootKind::Weapon?TEXT("Arma"):TEXT("Armadura"),*AShadowLoot::TierName(Tier));
}

FString FShadowEquipment::Attributes() const
{
    return FString::Printf(TEXT("ATQ +%.0f%% | CRIT +%.0f%% | D.CRIT +%.0f%% | ARM %.0f | RED %.0f%% | HP +%.0f"),
        Attack*100.f,CriticalChance*100.f,CriticalBonus*100.f,Armor,Reduction*100.f,BonusHealth);
}

bool AShadowLoot::InitializeEquipment(const FShadowEquipment& Item)
{
    if (!HasAuthority() || !Item.IsValidEquipment()) return false;
    Equipment=Item;
    // Ground loot carries stats but never an inventory selection token.
    Equipment.InventoryToken=FGuid();
    Kind=Item.Kind;
    Tier=Item.Tier;
    bInitialized=true;
    OnRepLoot();
    ForceNetUpdate();
    return true;
}
