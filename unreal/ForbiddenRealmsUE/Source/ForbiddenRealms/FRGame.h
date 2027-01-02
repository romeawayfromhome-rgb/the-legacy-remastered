#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Components/StaticMeshComponent.h"
#include "FRGame.generated.h"

// Forbidden Realms v0.3.3 - first UNREAL build (browser builds were prototype only)
// Vision: Alexander "Legendary Godking" Lerbakken. Build: Clifford.
// Original world/characters. Pure C++ procedural world in Entry map.

UCLASS()
class AFRHero : public ACharacter
{
	GENERATED_BODY()
public:
	AFRHero();
	UPROPERTY() class UCameraComponent* Camera;
	UPROPERTY() class USpringArmComponent* Arm;
	UPROPERTY() TArray<UStaticMeshComponent*> Parts;
	void BuildBody(int32 TeamColorIdx,int32 HeroClassIdx=0,bool bFemaleVariant=false);
};

struct FREnemy { AActor* Actor=nullptr; float HP=30; float Speed=220; float AtkCd=0; float Bob=0; bool bDying=false; float DeathT=0; float Dmg=8.f; int32 RouteIdx=-1; bool bMiniBoss=false; };
struct FRGen { AActor* Actor=nullptr; AActor* Light=nullptr; FVector Pos; float HP=78; float MaxHP=78; float Timer=2; bool bAlive=true; int32 Kind=0; };
struct FRPickup { AActor* Actor=nullptr; FVector Pos; FString Type; bool bTaken=false; float Bob=0; };
struct FRProj { AActor* Actor=nullptr; FVector Vel; float Life=0; float Dmg=20; bool bPierce=false; bool bBomb=false; };
struct FREffect { AActor* Actor=nullptr; float Life=0; float MaxLife=0.5f; float Grow=600; };

UCLASS()
class AFRGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AFRGameMode();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;

	bool bInHub = true;
	bool bDebug = false;
	bool bGod = false;
	bool bTestMode = false;
	float TestTimer = 0; int32 TestStep = 0;
	float TimeNow = 0;
	// hero state
	float HP = 100, MaxHP = 100, Turbo = 50, XP = 0;
	int32 Level = 1, Keys = 0, Potions = 1, Gold = 300, TeamColor = 2; // green
	float AtkCd = 0, HurtCd = 0;
	bool bDead=false; float DeathTimer=0; int32 Deaths=0;
	float AnimT=0, AtkAnimT=0;
	FVector AimDir=FVector(1,0,0); // twin-stick aim, independent of movement
	float TestAttackT=0; int32 TestAttacks=0; bool bTestPassLogged=false; FVector TestTwinStart=FVector::ZeroVector;
	bool bForsaken1Done = false; bool bForsaken2Done = false; int32 CurrentLevel = 1; // v0.8.0 Forsaken L2
	bool bMountain1Done = false; bool bMountain2Done = false; bool bCastle1Done = false; bool bCastle2Done = false; bool bSky1Done = false; bool bSky2Done = false; bool bForest1Done = false; bool bForest2Done = false; bool bDesert1Done = false; bool bIce1Done = false; bool bDream1Done = false; int32 CurrentRealm = 0; // 0 Forsaken, 1 Mountain, 2 Castle, 3 Sky, 4 Forest, 5 Desert, 6 Ice, 7 Dream (v0.7.9)
	bool bForsaken2TestLogged=false; bool bMountainTestLogged=false; bool bMountain2TestLogged=false; bool bCastleTestLogged=false; bool bCastle2TestLogged=false; bool bSkyTestLogged=false; bool bSky2TestLogged=false; bool bForestTestLogged=false; bool bForest2TestLogged=false; bool bDesertTestLogged=false; bool bIceTestLogged=false; bool bDreamTestLogged=false; int32 TestAttacksMountain=0;
	FString EventText; float EventTimer = 0;
	FString LogPath;
	float DbgSpeed = 1.f, DbgDamage = 1.f, DbgSpawn = 1.f;
	// v1.0.0 rebuild state
	int32 FlowState=0; float FlowTimer=0; // v1.2.0 flow: 0 intro video, 1 main menu, 2 game, 3 ending credits
	bool bPaused=false; bool bBlocking=false; float IntroTimer=14.f; float StoryTimer=0; FString StoryText;
	int32 RuneMask=0, SealMask=0; bool bWarlockUnlocked=false; bool bSeedLock=true, bDiabloBeaten=false; int32 Combo=0, BestCombo=0; float ComboTimer=0;
	float DbgExposure=0.f, DbgZoom=1.f; bool bSecretDoorOpen=false;

	UPROPERTY() TArray<AActor*> WorldActors;
	UPROPERTY() TArray<AActor*> Corpses; int32 CorpsesSpawned=0; // v1.2.0 ragdoll corpses, never removed during level
	UPROPERTY() TArray<AActor*> FlickerLights;
	TArray<FREnemy> Enemies;
	TArray<FRGen> Gens;
	TArray<FRPickup> Pickups;
	TArray<FRProj> Projs;
	TArray<FREffect> Effects;
	UPROPERTY() AActor* ExitDoor = nullptr;
	UPROPERTY() AActor* TreasureDoor = nullptr;
	FVector ExitPos = FVector(1500,0,0);
	bool bExitOpen = false;

	void Log(const FString& Msg);
	void SetEvent(const FString& S);
	void ClearWorld();
	void BuildHub();
	void BuildLevel1(int32 Realm=0,int32 LevelNum=1);
	void EnterLevel1();
	void EnterForsaken2();
	void EnterMountain1();
	void EnterMountain2();
	void EnterCastle1();
	void EnterCastle2();
	void EnterSky1();
	void EnterSky2();
	void EnterForest1();
	void EnterForest2();
	void EnterDesert1();
	void EnterIce1();
	void EnterDream1();
	void ReturnHub(bool bComplete);
	AFRHero* Hero() const;
	void Attack(bool bTurbo);
	void DamageHero(float Dmg);
	void AnnounceNeedsHealth();
	float LastAnnounceT=-99.f; int32 WallBlockCount=0;
	void UsePotion();
	int32 UpgradeTier=0, WeaponTier=0, HeroClass=0; bool bFemaleVariant=false; // v0.7.2 male/female variant, V toggles
	float StoreDmgMul() const { return 1.f+0.25f*UpgradeTier+0.35f*WeaponTier; }
	float ClassDmgMul() const;
	void ApplyClass(bool bLogIt);
	int32 NearestStation() const;
	bool SpendGold(int32 Cost,const TCHAR* What);
	void InteractStore();
	void DamageEnemy(int32 Idx, float Dmg);
	void DamageGenerator(int32 Idx, float Dmg);
	void Shot(const FString& Name);
	void TickTest(float Dt);
	int32 RuneCount() const; int32 SealCount() const;
	void SaveProgress(); void LoadProgress(); FString SerializeProgress() const; void ApplyProgress(const FString& Txt);
	void SetStory(const FString& S); void BuildV100Layer(int32 Realm,int32 LevelNum,FLinearColor Green);
	// v1.1.0 unique route worlds
	TArray<FVector> RouteNodes; FVector RouteStart=FVector::ZeroVector; FVector RouteEnd=FVector::ZeroVector;
	FVector MiniBossPos=FVector::ZeroVector; bool bMiniBossSpawned=false;
	void BuildRouteLayer(int32 Realm,int32 LevelNum,FLinearColor Accent); float RouteHeightAt(FVector P) const; int32 NearestRouteNode(FVector P) const;
};

UCLASS()
class AFRPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float Dt) override;
	bool KeyDown(FKey K) const;
	bool KeyPressed(FKey K);
	TMap<FName,bool> PrevKeys;
};

UCLASS()
class AFRHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
	void Text(const FString& S, float X, float Y, FColor C, float Scale=1.f);
	void Panel(float X, float Y, float W, float H, FColor C);
	void Bar(float X, float Y, float W, float H, float Frac, FColor Fill);
};
