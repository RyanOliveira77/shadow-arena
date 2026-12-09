#include "ShadowArena.h"
#include "ShadowGameState.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AShadowArena::AShadowArena()
{
    bReplicates=true;
    bAlwaysRelevant=true;
    SetReplicateMovement(true);
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = .10f;
    ArenaRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ArenaRoot"));
    SetRootComponent(ArenaRoot);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UStaticMesh* BoxMesh = nullptr;
    UStaticMesh* ConeMesh = nullptr;
    UStaticMesh* SphereMesh = nullptr;
    if (Cube.Succeeded()) BoxMesh=Cube.Object;
    if (Cone.Succeeded()) ConeMesh=Cone.Object;
    if (Sphere.Succeeded()) SphereMesh=Sphere.Object;
    auto MakeBatch = [this](FName Name,UStaticMesh* Mesh,bool bSolid)
    {
        UInstancedStaticMeshComponent* Batch = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
        Batch->SetupAttachment(ArenaRoot);
        Batch->SetStaticMesh(Mesh);
        Batch->SetMobility(EComponentMobility::Movable);
        Batch->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
        Batch->SetCanEverAffectNavigation(bSolid);
        return Batch;
    };
    Ground=MakeBatch(TEXT("Ground"),BoxMesh,true);
    TerrainDetail=MakeBatch(TEXT("TerrainDetail"),BoxMesh,false);
    TerrainDetail->SetCastShadow(false);
    FoliageAccent=MakeBatch(TEXT("FoliageAccent"),ConeMesh,false);
    Stone=MakeBatch(TEXT("Stone"),BoxMesh,true);
    Wood=MakeBatch(TEXT("Wood"),BoxMesh,true);
    Leaves=MakeBatch(TEXT("Leaves"),ConeMesh,false);
    Roof=MakeBatch(TEXT("Roof"),BoxMesh,true);
    Path=MakeBatch(TEXT("Path"),BoxMesh,false);
    Rock=MakeBatch(TEXT("Rock"),SphereMesh,true);
    Ember=MakeBatch(TEXT("Ember"),SphereMesh,false);
    ZoneRing=MakeBatch(TEXT("ZoneRing"),BoxMesh,false);
    ZoneRing->SetCastShadow(false);
}

void AShadowArena::BeginPlay()
{
    Super::BeginPlay();
    BuildArena();
}

void AShadowArena::ColorMesh(UInstancedStaticMeshComponent* Mesh,FLinearColor Color)
{
    if (GetNetMode()!=NM_DedicatedServer && Mesh && Mesh->GetMaterial(0))
        if (UMaterialInstanceDynamic* MID=Mesh->CreateDynamicMaterialInstance(0))
            MID->SetVectorParameterValue(TEXT("Color"),Color);
}

void AShadowArena::AddBlock(UInstancedStaticMeshComponent* Mesh,FVector Position,FVector Size,FRotator Rotation)
{
    // Keep the same seeded generation; omit non-colliding decoration on dedicated servers.
    if (GetNetMode()==NM_DedicatedServer && (Mesh==TerrainDetail || Mesh==FoliageAccent || Mesh==Leaves || Mesh==Path || Mesh==Ember || Mesh==ZoneRing)) return;
    if (Mesh && Mesh->GetStaticMesh())
        Mesh->AddInstance(FTransform(Rotation,Position+LayoutOffset,Size/100.f));
}

void AShadowArena::BuildArena()
{
    if (bBuilt) return;
    bBuilt=true;
    MatchStartTime=GetWorld()->GetTimeSeconds();
    // Muted earth, not a saturated green plane.
    ColorMesh(Ground,FLinearColor(.29f,.245f,.19f));
    ColorMesh(TerrainDetail,FLinearColor(.27f,.235f,.19f));
    ColorMesh(FoliageAccent,FLinearColor(.21f,.25f,.13f));
    ColorMesh(Stone,FLinearColor(.39f,.37f,.34f));
    ColorMesh(Wood,FLinearColor(.24f,.145f,.085f));
    ColorMesh(Leaves,FLinearColor(.10f,.145f,.085f));
    ColorMesh(Roof,FLinearColor(.33f,.15f,.10f));
    ColorMesh(Path,FLinearColor(.42f,.36f,.28f));
    ColorMesh(Rock,FLinearColor(.23f,.25f,.24f));
    ColorMesh(Ember,FLinearColor(1.f,.28f,.025f));
    // Separate manageable ground tiles instead of one extremely scaled mesh.
    constexpr int32 Tiles=16;
    constexpr float TileSize=MapSize/Tiles;
    for (int32 X=0;X<Tiles;++X)
        for (int32 Y=0;Y<Tiles;++Y)
            AddBlock(Ground,FVector(-HalfMapSize+TileSize*(X+.5f),-HalfMapSize+TileSize*(Y+.5f),-80),
                FVector(TileSize,TileSize,160));
    // Sparse, deterministic earth variations; no collision or gameplay changes.
    FRandomStream TerrainRandom(WorldSeed+71);
    for (int32 I=0;I<110;++I)
    {
        const float X=TerrainRandom.FRandRange(-21600.f,21600.f);
        const float Y=TerrainRandom.FRandRange(-21600.f,21600.f);
        const float W=TerrainRandom.FRandRange(500.f,1700.f);
        const float L=TerrainRandom.FRandRange(450.f,1600.f);
        if (FMath::Abs(X)<2200.f || FMath::Abs(Y)<2200.f ||
            FMath::Abs(FMath::Abs(X)-12000.f)<1800.f || FMath::Abs(FMath::Abs(Y)-12000.f)<1800.f) continue;
        AddBlock(TerrainDetail,FVector(X,Y,.2f+I*.001f),FVector(W,L,.2f),FRotator(0,TerrainRandom.FRandRange(0.f,180.f),0));
    }
    // Estradas ligam os quatro distritos; decoracao sem alterar o piso de combate.
    AddBlock(Path,FVector(0,0,1),FVector(MapSize-1000.f,650,2));
    AddBlock(Path,FVector(0,0,2),FVector(650,MapSize-1000.f,2));
    BuildBoundary();
    BuildCourtyard();
    LayoutOffset=FVector(13500,0,0);
    BuildRuins();
    LayoutOffset=FVector(0,-13500,0);
    BuildVillage();
    LayoutOffset=FVector::ZeroVector;
    BuildOuterDistricts();
    BuildExpandedDistricts();
    BuildLighting();
    if (GetNetMode()!=NM_DedicatedServer)
        for (int32 I=0;I<Ember->GetInstanceCount();++I)
        {
            FTransform T;
            if (Ember->GetInstanceTransform(I,T,false)) EmberBaseTransforms.Add(T);
        }
    ColorMesh(ZoneRing,FLinearColor(.85f,.52f,.15f));
    UpdateZoneRing();
}

void AShadowArena::BuildBoundary()
{
    // 48 continuous segments per side, no gaps at the corners.
    constexpr float Edge=HalfMapSize-100.f;
    constexpr int32 Count=283;
    constexpr float Segment=MapSize/Count;
    for (int32 I=0;I<Count;++I)
    {
        const float P=-HalfMapSize+Segment*(I+.5f);
        AddBlock(Stone,FVector(P,-Edge,180),FVector(Segment+2.f,180,360));
        AddBlock(Stone,FVector(P,Edge,180),FVector(Segment+2.f,180,360));
        AddBlock(Stone,FVector(-Edge,P,180),FVector(180,Segment+2.f,360));
        AddBlock(Stone,FVector(Edge,P,180),FVector(180,Segment+2.f,360));
    }
    for (float X : {-Edge,Edge})
        for (float Y : {-Edge,Edge})
            AddBlock(Stone,FVector(X,Y,300),FVector(480,480,600));
}

void AShadowArena::BuildCourtyard()
{
    AddBlock(Path,FVector(0,0,4),FVector(1800,1800,4));
    for (float X : {-850.f,850.f})
        for (float Y : {-850.f,850.f})
        {
            AddBlock(Stone,FVector(X,Y,80),FVector(135,135,160));
            AddBlock(Stone,FVector(X,Y,170),FVector(180,180,35));
            AddBlock(Ember,FVector(X,Y,204),FVector(60,60,45));
        }
    for (int32 I=-3;I<=3;++I)
        if (I!=0)
        {
            AddBlock(Stone,FVector(I*230.f,-1030,42),FVector(220,90,84));
            AddBlock(Stone,FVector(I*230.f,1030,42),FVector(220,90,84));
        }
}

void AShadowArena::BuildRuins()
{
    // Fortaleza ao norte (+X): portao central e torres quebradas.
    for (int32 I=-3;I<=3;++I)
        if (I!=0)
        {
            const float H=I%2==0?440.f:620.f;
            AddBlock(Stone,FVector(2500,I*330.f,H*.5f),FVector(180,330,H));
        }
    AddBlock(Stone,FVector(2500,0,470),FVector(180,340,120));
    for (float Y : {-1200.f,1200.f})
    {
        AddBlock(Stone,FVector(2500,Y,400),FVector(480,480,800));
        AddBlock(Stone,FVector(3500,Y,250),FVector(180,900,500),FRotator(0,90,0));
        AddBlock(Stone,FVector(4000,Y,220),FVector(340,340,440));
    }
    AddBlock(Path,FVector(3300,0,4),FVector(1600,1600,5));
    FRandomStream R(WorldSeed+7);
    for (int32 I=0;I<14;++I)
    {
        const float Y=(I%2==0?-1.f:1.f)*R.FRandRange(650,1050);
        AddBlock(Rock,FVector(R.FRandRange(2850,4100),Y,60),FVector(130,110,115),FRotator(0,R.FRandRange(0,360),0));
    }
}

void AShadowArena::BuildVillage()
{
    // Casas a oeste (-Y), com corredores livres entre construcoes.
    for (float X : {-1550.f,0.f,1550.f})
        for (float Y : {-2800.f,-3950.f})
        {
            AddBlock(Stone,FVector(X,Y,45),FVector(660,560,90));
            AddBlock(Wood,FVector(X-300,Y,235),FVector(60,560,380));
            AddBlock(Wood,FVector(X+300,Y,235),FVector(60,560,380));
            AddBlock(Wood,FVector(X,Y-250,235),FVector(660,60,380));
            for (float DX : {-230.f,230.f})
                AddBlock(Wood,FVector(X+DX,Y+250,235),FVector(200,60,380));
            AddBlock(Wood,FVector(X,Y+250,385),FVector(260,60,80));
            AddBlock(Roof,FVector(X,Y-150,480),FVector(720,350,75),FRotator(0,0,-28));
            AddBlock(Roof,FVector(X,Y+150,480),FVector(720,350,75),FRotator(0,0,28));
        }
}

void AShadowArena::BuildForest()
{
    FRandomStream R(WorldSeed);
    for (int32 X=0;X<9;++X)
        for (int32 Y=0;Y<6;++Y)
        {
            const float PX=-3800.f+X*920.f+R.FRandRange(-130,130);
            const float PY=1650.f+Y*480.f+R.FRandRange(-80,80);
            if (FMath::Abs(PX)<550.f || (FMath::Abs(PX+1750.f)<400.f && FMath::Abs(PY-3000.f)<400.f)) continue;
            const float H=R.FRandRange(380,650);
            AddBlock(Wood,FVector(PX,PY,H*.5f),FVector(65,65,H));
            AddBlock(Wood,FVector(PX+22,PY,H*.65f),FVector(36,36,H*.36f),FRotator(25,0,0));
            AddBlock(Leaves,FVector(PX,PY,H*.78f),FVector(300,300,H*.72f));
            AddBlock((X+Y)%3==0?FoliageAccent.Get():Leaves.Get(),FVector(PX,PY,H*1.12f),FVector(215,215,H*.60f));
            if ((X+Y)%4==0) AddBlock(FoliageAccent,FVector(PX+145,PY-110,38),FVector(125,115,75));
        }
    // Campos ao sul (-X), com pedras esparsas nas laterais.
    for (int32 I=0;I<12;++I)
    {
        const float Y=(I%2==0?-1.f:1.f)*R.FRandRange(700,1400);
        AddBlock(Rock,FVector(R.FRandRange(-4200,-2100),Y,45),FVector(150,130,95));
    }
}

void AShadowArena::BuildOuterDistricts()
{
    // Forest groves and exile fields at human scale, not enlarged meshes.
    for (const FVector& Offset : {FVector(-13000,7000,0),FVector(0,7000,0),FVector(13000,7000,0),
        FVector(-13000,17500,0),FVector(0,17500,0),FVector(13000,17500,0)})
    {
        LayoutOffset=Offset;
        BuildForest();
    }
    LayoutOffset=FVector::ZeroVector;
    FRandomStream R(WorldSeed+29);
    // Scattered cover. Reserve both main roads and spawn corridors.
    for (int32 I=0;I<180;++I)
    {
        const float X=R.FRandRange(-22500,22500),Y=R.FRandRange(-22500,22500);
        if (FMath::Abs(X)<1100 || FMath::Abs(Y)<1100) continue;
        if (X>12500 && FMath::Abs(Y)<2600) continue;
        if (Y<-14500 && FMath::Abs(X)<3200) continue;
        if (Y>7500) continue;
        const float H=R.FRandRange(70,210);
        AddBlock(Rock,FVector(X,Y,H*.45f),FVector(H*1.5f,H,H),FRotator(0,R.FRandRange(0,360),0));
    }
    // Eight small outposts, with gaps for entry and combat.
    for (const FVector& C : {FVector(6500,6500,0),FVector(6500,-6500,0),
        FVector(-6500,6500,0),FVector(-6500,-6500,0),FVector(19000,6500,0),
        FVector(-19000,6500,0),FVector(12000,-12000,0),FVector(-12000,-12000,0)})
    {
        AddBlock(Path,C+FVector(0,0,2),FVector(1500,1500,2));
        for (float X : {-650.f,650.f})
            for (float Y : {-650.f,650.f})
                AddBlock(Stone,C+FVector(X,Y,200),FVector(140,140,400));
        for (float Y : {-650.f,650.f})
            for (float X : {-450.f,450.f})
                AddBlock(Stone,C+FVector(X,Y,65),FVector(260,100,130));
    }
    // Secondary cross roads connect the outer sectors.
    for (float Offset : {-12000.f,12000.f})
    {
        AddBlock(Path,FVector(Offset,0,1),FVector(400,45000,2));
        AddBlock(Path,FVector(0,Offset,1),FVector(45000,400,2));
    }
}

void AShadowArena::BuildExpandedDistricts()
{
    // Sparse settlements at real character scale, not enlarged primitive buildings.
    FRandomStream R(WorldSeed+90);
    for (int32 X=-2;X<=2;++X)
        for (int32 Y=-2;Y<=2;++Y)
        {
            if (X==0 && Y==0) continue;
            const FVector C(X*52000.f,Y*52000.f,0);
            LayoutOffset=C+FVector(1800,2200,0);
            if ((X+Y)%3==0) BuildRuins();
            else if ((X-Y)%3==0) BuildVillage();
            else BuildForest();
            LayoutOffset=FVector::ZeroVector;
            AddBlock(Path,C+FVector(0,0,2),FVector(16000,650,2));
            AddBlock(Path,C+FVector(0,0,3),FVector(650,16000,2));
            for (int32 I=0;I<14;++I)
            {
                const float PX=R.FRandRange(-18000.f,18000.f),PY=R.FRandRange(-18000.f,18000.f);
                if (FMath::Abs(PX)<1200.f || FMath::Abs(PY)<1200.f) continue;
                const float Size=R.FRandRange(150.f,380.f);
                AddBlock(Rock,C+FVector(PX,PY,Size*.4f),FVector(Size*1.4f,Size,Size));
            }
            for (int32 I=0;I<20;++I)
            {
                const float PX=R.FRandRange(-22000.f,22000.f),PY=R.FRandRange(-22000.f,22000.f);
                if (FMath::Abs(PX)<1000.f || FMath::Abs(PY)<1000.f) continue;
                AddBlock(TerrainDetail,C+FVector(PX,PY,.5f+I*.002f),FVector(R.FRandRange(1200.f,4200.f),R.FRandRange(1200.f,4200.f),.3f),FRotator(0,R.FRandRange(0.f,180.f),0));
            }
        }
    for (float Offset : {-104000.f,-52000.f,52000.f,104000.f})
    {
        AddBlock(Path,FVector(Offset,0,1),FVector(500,MapSize-1000.f,2));
        AddBlock(Path,FVector(0,Offset,1),FVector(MapSize-1000.f,500,2));
    }
    LayoutOffset=FVector::ZeroVector;
}

void AShadowArena::BuildLighting()
{
    UWorld* World=GetWorld();
    if (!World || GetNetMode()==NM_DedicatedServer) return;
    bool bHasSun=false;
    for (TActorIterator<ADirectionalLight> It(World);It;++It) { bHasSun=true; break; }
    if (!bHasSun)
        if (ADirectionalLight* Sun=World->SpawnActor<ADirectionalLight>(GetActorLocation(),FRotator(-38,-35,0)))
        {
            Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
            Sun->GetLightComponent()->SetIntensity(4.f);
            Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f,.96f,.89f));
        }
    bool bHasSky=false;
    for (TActorIterator<ASkyLight> It(World);It;++It) { bHasSky=true; break; }
    if (!bHasSky)
        if (ASkyLight* Sky=World->SpawnActor<ASkyLight>(GetActorLocation(),FRotator::ZeroRotator))
        {
            Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
            Sky->GetLightComponent()->SetIntensity(.7f);
        }
    // No atmospheric fog while the visibility issue is investigated.
    // The zone is communicated by its ground boundary and HUD instead.
    for (float X : {-850.f,850.f})
        for (float Y : {-850.f,850.f})
            if (APointLight* Light=World->SpawnActor<APointLight>(GetActorTransform().TransformPosition(FVector(X,Y,260)),FRotator::ZeroRotator))
            {
                UPointLightComponent* C=Cast<UPointLightComponent>(Light->GetLightComponent());
                if (!C) continue;
                C->SetMobility(EComponentMobility::Movable);
                C->SetIntensity(1100.f);
                C->SetAttenuationRadius(650.f);
                C->SetLightColor(FLinearColor(1.f,.38f,.12f));
                C->SetCastShadows(false);
                BrazierLights.Add(C);
            }
}

FVector AShadowArena::GetPlayerSpawn() const
{
    return GetActorTransform().TransformPosition(FVector(-300,0,102));
}

TArray<FVector> AShadowArena::GetEnemySpawns() const
{
    TArray<FVector> Result;
    for (const FVector& Local : {
        FVector(800,0,98), FVector(4500,0,98), FVector(9500,0,98), FVector(16950,0,98), FVector(21500,0,98),
        FVector(-4500,0,98), FVector(-9500,0,98), FVector(-15000,0,98), FVector(-21500,0,98),
        FVector(0,4500,98), FVector(0,9500,98), FVector(0,15500,98), FVector(0,21500,98),
        FVector(0,-4500,98), FVector(0,-9500,98), FVector(0,-15550,98), FVector(0,-21500,98),
        FVector(6500,6500,98), FVector(6500,-6500,98), FVector(-6500,6500,98), FVector(-6500,-6500,98),
        FVector(19000,6500,98), FVector(-19000,6500,98), FVector(12000,-12000,98), FVector(-12000,-12000,98)})
        Result.Add(GetActorTransform().TransformPosition(Local));
    for (int32 X=-2;X<=2;++X)
        for (int32 Y=-2;Y<=2;++Y)
            if (X!=0 || Y!=0)
                for (const FVector& Offset : {FVector(1400,0,98),FVector(-1400,0,98),FVector(0,2200,98)})
                    Result.Add(GetActorTransform().TransformPosition(FVector(X*52000.f,Y*52000.f,0)+Offset));
    return Result;
}

FString AShadowArena::GetDistrict(const FVector& WorldPosition) const
{
    const FVector P=GetActorTransform().InverseTransformPosition(WorldPosition);
    if (P.Y>3500) return TEXT("Bosque Sombrio");
    if (P.Y<-3500) return TEXT("Vila Abandonada");
    if (P.X>3500) return TEXT("Fortaleza em Ruinas");
    if (P.X<-3500) return TEXT("Campos do Exilio");
    return TEXT("Patio das Cinzas");
}

float AShadowArena::RadiusAtTime(float Seconds)
{
    const float Radii[]={StartRadius,130000.f,75000.f,30000.f,8000.f,EndRadius};
    const int32 Stage=FMath::Clamp(FMath::FloorToInt(FMath::Clamp(Seconds,0.f,ClosingSeconds)/StageSeconds),0,ClosingStages);
    return Radii[Stage];
}

float AShadowArena::OutsideDamageAtTime(float Seconds)
{
    const int32 Stage=FMath::Clamp(FMath::FloorToInt(FMath::Clamp(Seconds,0.f,ClosingSeconds)/StageSeconds),0,ClosingStages);
    if (Stage==ClosingStages) return MinOutsideDamage;
    return FMath::Lerp(1.f,MinOutsideDamage,static_cast<float>(Stage)/ClosingStages);
}

float AShadowArena::SecondsToNextStage(float Seconds)
{
    if (Seconds>=ClosingSeconds) return 0.f;
    return StageSeconds-FMath::Fmod(FMath::Max(0.f,Seconds),StageSeconds);
}

bool AShadowArena::IsOutsideRadius(const FVector& Offset,float Radius)
{
    return Offset.SizeSquared2D()>FMath::Square(static_cast<double>(Radius));
}

float AShadowArena::DamageMultiplierAtPosition(const FVector& Offset,float Seconds)
{
    return IsOutsideRadius(Offset,RadiusAtTime(Seconds)) ? OutsideDamageAtTime(Seconds) : 1.f;
}

float AShadowArena::GetMatchSeconds() const
{
    if (const AShadowGameState* State=GetWorld()->GetGameState<AShadowGameState>())
        if (GetNetMode()==NM_Client || State->GetSnapshot().Phase==EShadowMatchPhase::Finished)
            return State->GetSnapshot().MatchSeconds;
    return bBuilt && GetWorld() ? FMath::Max(0.f,GetWorld()->GetTimeSeconds()-MatchStartTime) : 0.f;
}

float AShadowArena::GetSafeRadius() const { return RadiusAtTime(GetMatchSeconds()); }

bool AShadowArena::IsOutsideSafeZone(const FVector& Position) const
{
    if (!bBuilt) return false;
    const FVector Local=GetActorTransform().InverseTransformPosition(Position);
    return IsOutsideRadius(Local,GetSafeRadius());
}

float AShadowArena::GetOutgoingDamageMultiplier(const FVector& Position) const
{
    if (!bBuilt) return 1.f;
    return DamageMultiplierAtPosition(GetActorTransform().InverseTransformPosition(Position),GetMatchSeconds());
}

void AShadowArena::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bBuilt) { UpdateZoneRing(); UpdateSceneryAnimation(); }
}

void AShadowArena::UpdateSceneryAnimation()
{
    if (GetNetMode()==NM_DedicatedServer || !GetWorld()) return;
    const float T=GetWorld()->GetTimeSeconds();
    for (int32 I=0;I<BrazierLights.Num();++I)
        if (UPointLightComponent* Light=BrazierLights[I].Get())
            Light->SetIntensity(1100.f*(1.f+.12f*FMath::Sin(T*6.f+I)+.06f*FMath::Sin(T*11.f+I*2.f)));
    for (int32 I=0;I<EmberBaseTransforms.Num();++I)
    {
        FTransform Pose=EmberBaseTransforms[I];
        const float Pulse=1.f+.13f*FMath::Sin(T*7.f+I*2.f);
        FVector Scale=Pose.GetScale3D();
        Scale.Z*=Pulse;
        Pose.SetScale3D(Scale);
        Ember->UpdateInstanceTransform(I,Pose,false,I==EmberBaseTransforms.Num()-1,true);
    }
}

void AShadowArena::UpdateZoneRing()
{
    if (GetNetMode()==NM_DedicatedServer || !ZoneRing || !ZoneRing->GetStaticMesh()) return;
    constexpr int32 Segments=512;
    const float R=GetSafeRadius();
    if (R==LastRingRadius) return;
    LastRingRadius=R;
    for (int32 I=0;I<Segments;++I)
    {
        const float A=2.f*PI*I/Segments, B=2.f*PI*(I+1)/Segments;
        const FVector P(R*FMath::Cos(A),R*FMath::Sin(A),30.f);
        const FVector Q(R*FMath::Cos(B),R*FMath::Sin(B),30.f);
        const FVector Center=(P+Q)*.5f;
        const FTransform T((Q-P).Rotation(),Center,FVector((Q-P).Size()/100.f+.04f,.36f,.12f));
        if (ZoneRing->GetInstanceCount()<=I) ZoneRing->AddInstance(T);
        else ZoneRing->UpdateInstanceTransform(I,T,false,I==Segments-1,true);
    }
}

void AShadowArena::ResetMatchClock()
{
    if (!HasAuthority() || !GetWorld()) return;
    MatchStartTime=GetWorld()->GetTimeSeconds();
    UpdateZoneRing();
}
