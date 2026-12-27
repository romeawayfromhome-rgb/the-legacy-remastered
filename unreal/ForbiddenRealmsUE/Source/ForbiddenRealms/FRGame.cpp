#include "FRGame.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/PointLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/DateTime.h"
#include "HAL/PlatformApplicationMisc.h"
#include "UnrealClient.h"

static const TCHAR* VERSION = TEXT("0.3.3");
static const TCHAR* REALMS[] = {TEXT("FORSAKEN PROVINCE"),TEXT("MOUNTAIN KINGDOM"),TEXT("CASTLE STRONGHOLD"),TEXT("SKY DOMINION"),TEXT("FOREST REALM"),TEXT("DESERT LANDS"),TEXT("ICE DOMAIN"),TEXT("DREAM WORLD")};
static const TCHAR* BOSSES[] = {TEXT("BONE KING"),TEXT("FROST GIANT"),TEXT("ARMORED WARLORD"),TEXT("VERMILION-EYES OBSIDIAN DRAGON"),TEXT("VIOLET-HEART BLACKWOOD OAK"),TEXT("SPIDER QUEEN"),TEXT("LICH KING"),TEXT("VESPERINE THE WEAVER")};
static FLinearColor RealmCol(int32 i){ static FLinearColor C[]={{0.15f,1.f,0.55f},{0.4f,0.9f,1.f},{1.f,0.75f,0.2f},{1.f,0.25f,0.15f},{0.7f,0.2f,1.f},{1.f,0.65f,0.1f},{0.55f,0.95f,1.f},{0.65f,0.7f,1.f}}; return C[i&7]; }
static FLinearColor TeamCol(int32 i){ static FLinearColor C[]={{0.85f,0.1f,0.1f},{0.1f,0.35f,0.95f},{0.1f,0.85f,0.25f},{0.95f,0.8f,0.1f},{0.6f,0.2f,0.95f},{0.95f,0.5f,0.08f},{0.95f,0.95f,0.97f}}; return C[FMath::Clamp(i,0,6)]; }
static const TCHAR* TeamName(int32 i){ static const TCHAR* N[]={TEXT("Red"),TEXT("Blue"),TEXT("Green"),TEXT("Yellow"),TEXT("Purple"),TEXT("Orange"),TEXT("White")}; return N[FMath::Clamp(i,0,6)]; }

static UStaticMesh* Shape(const FString& N){ return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),*N,*N)); }
// Material kinds (v0.3.3): PBR response differs by surface, not one flat value.
// NOTE: Roughness/Metallic/EmissiveColor only take effect if the master material
// exposes those parameters. /Engine/BasicShapes/BasicShapeMaterial is only
// guaranteed to expose "Color"; M_FR_Master (see V033-IMPORT-PLAN.md) must
// expose BaseColor/Roughness/Metallic/EmissiveColor for full PBR. Setting a
// parameter the material lacks is a harmless no-op in UE, never a crash.
enum class EFRMat : uint8 { Stone, Metal, Cloth, Bone, Wood, Flesh, Glow };
static void SetColor(UStaticMeshComponent* C,FLinearColor Col,EFRMat Mat=EFRMat::Stone){
	if(!C) return;
	static UMaterialInterface* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInstanceDynamic* D=UMaterialInstanceDynamic::Create(M,C);
	// values >1 stay HDR-bright for bloom on glow pieces
	FLinearColor V(Col.R,Col.G,Col.B,1.f);
	float Mx=FMath::Max3(V.R,V.G,V.B);
	bool bGlow=(Mat==EFRMat::Glow||Mx>=1.2f);
	if(!bGlow){ // deterministic per-part mottling; scale in hash so stacked parts differ
		FVector L=C->GetComponentLocation(); FVector Sc=C->GetRelativeScale3D();
		float H=FMath::Frac(FMath::Sin(L.X*0.013f+L.Y*0.017f+L.Z*0.019f+Sc.X*3.1f+Sc.Y*5.3f+Sc.Z*7.7f)*43758.5453f);
		float K=0.60f+H*0.58f; // wider value spread than v0.3.2 (0.78..1.20) for worn stone
		V=FLinearColor(V.R*K,V.G*K*(0.94f+H*0.12f),V.B*(0.78f+H*0.40f),1.f); }
	float Rough=0.93f, Metal=0.0f; // Stone: matte, non-metal
	switch(Mat){
		case EFRMat::Metal: Rough=0.38f; Metal=0.85f; break;
		case EFRMat::Cloth: Rough=0.96f; Metal=0.0f; break;
		case EFRMat::Bone:  Rough=0.72f; Metal=0.0f; break;
		case EFRMat::Wood:  Rough=0.88f; Metal=0.0f; break;
		case EFRMat::Flesh: Rough=0.62f; Metal=0.0f; break;
		case EFRMat::Glow:  Rough=0.40f; Metal=0.0f; break;
		default: break;
	}
	if(D){ D->SetVectorParameterValue(TEXT("Color"),V); D->SetVectorParameterValue(TEXT("BaseColor"),V);
		D->SetScalarParameterValue(TEXT("Roughness"),Rough);
		D->SetScalarParameterValue(TEXT("Metallic"),Metal);
		// True emissive for glow/HDR pieces once M_FR_Master exists; black otherwise.
		D->SetVectorParameterValue(TEXT("EmissiveColor"),bGlow?V:FLinearColor(0.f,0.f,0.f,1.f));
		C->SetMaterial(0,D); }
}
static UStaticMeshComponent* AddPart(AActor* Owner,USceneComponent* Parent,const FString& S,FVector Loc,FRotator Rot,FVector Scale,FLinearColor Col,bool bCollide=false,EFRMat Mat=EFRMat::Stone){
	UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Owner);
	C->SetStaticMesh(Shape(S));
	C->SetCollisionEnabled(bCollide?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
	if(bCollide) C->SetCollisionProfileName(TEXT("BlockAll"));
	C->SetCastShadow(true);
	C->RegisterComponent();
	if(Parent) C->AttachToComponent(Parent,FAttachmentTransformRules::KeepRelativeTransform);
	C->SetRelativeLocation(Loc); C->SetRelativeRotation(Rot); C->SetRelativeScale3D(Scale);
	SetColor(C,Col,Mat);
	return C;
}
static AActor* SpawnProp(UWorld* W,const FString& S,FVector Loc,FRotator Rot,FVector Scale,FLinearColor Col,bool bCollide=false,EFRMat Mat=EFRMat::Stone){
	AActor* A=W->SpawnActor<AActor>(AActor::StaticClass(),Loc,Rot);
	USceneComponent* R=NewObject<USceneComponent>(A); R->RegisterComponent(); A->SetRootComponent(R);
	A->SetActorLocation(Loc); A->SetActorRotation(Rot);
	AddPart(A,R,S,FVector::ZeroVector,FRotator::ZeroRotator,Scale,Col,bCollide,Mat);
	return A;
}
static void AddText(AActor* Owner,USceneComponent* Parent,const FString& S,FVector Loc,float Size,FLinearColor Col,float Yaw=180.f){
	UTextRenderComponent* T=NewObject<UTextRenderComponent>(Owner);
	T->RegisterComponent(); if(Parent) T->AttachToComponent(Parent,FAttachmentTransformRules::KeepRelativeTransform);
	T->SetRelativeLocation(Loc); T->SetRelativeRotation(FRotator(0,Yaw,0));
	T->SetText(FText::FromString(S)); T->SetTextRenderColor(Col.ToFColor(true));
	T->SetWorldSize(Size); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
}
static FVector Cyl(float R,float H){ return FVector(R*2.f/100.f,R*2.f/100.f,H/100.f); }
static FVector Box(float X,float Y,float Z){ return FVector(X/100.f,Y/100.f,Z/100.f); }
// v0.3.3 palette: darker, colder stone (was 0.16/0.17/0.20, read flat light-grey
// under the dusk sun). Zones tint the stone so areas read apart at a glance --
// Alexander scored v0.3.2 level 0/10 for no color differentiation.
static FLinearColor Stone(float v=1.f){ return FLinearColor(0.070f*v,0.078f*v,0.098f*v); }
// Zone stone: 0 hub neutral cold, 1 Forsaken spawn (warm ash), 2 Forsaken mid
// (sickly green-grey), 3 Forsaken exit (deep green + gold trim), 4 finale (blood-dark)
static FLinearColor ZoneStone(int32 Zone,float v=1.f){
	static FLinearColor Z[]={{0.070f,0.078f,0.098f},{0.105f,0.082f,0.062f},{0.058f,0.088f,0.066f},{0.042f,0.092f,0.058f},{0.092f,0.048f,0.055f}};
	FLinearColor C=Z[FMath::Clamp(Zone,0,4)]; return FLinearColor(C.R*v,C.G*v,C.B*v);
}
// Realm-tinted lane stone for the hub: dark stone pulled 35% toward realm color.
static FLinearColor RealmStone(int32 Realm,float v=1.f){
	FLinearColor S=Stone(v), C=RealmCol(Realm);
	return FLinearColor(S.R+C.R*0.045f,S.G+C.G*0.045f,S.B+C.B*0.045f);
}
static FLinearColor GoldCol(){ return FLinearColor(0.85f,0.62f,0.18f); }

// ---------------- Hero (placeholder skeleton-proportioned mesh, team trim) ----------------
AFRHero::AFRHero(){
	PrimaryActorTick.bCanEverTick=false;
	GetCapsuleComponent()->InitCapsuleSize(36.f,92.f);
	bUseControllerRotationYaw=false;
	GetCharacterMovement()->bOrientRotationToMovement=true;
	GetCharacterMovement()->RotationRate=FRotator(0,720,0);
	GetCharacterMovement()->MaxWalkSpeed=620.f;
	GetCharacterMovement()->JumpZVelocity=620.f;
	Arm=CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(GetCapsuleComponent());
	// FIX v0.3.1: spring arm defaults to pawn-control rotation, which flattened the
	// camera to horizontal (sky-only hub shot, wall-blocked level shot).
	// Fixed Gauntlet camera: absolute pitch, no inherit, no controller override.
	Arm->TargetArmLength=1780.f;
	Arm->bUsePawnControlRotation=false;
	Arm->bInheritPitch=false; Arm->bInheritYaw=false; Arm->bInheritRoll=false;
	Arm->SetUsingAbsoluteRotation(true);
	Arm->SetWorldRotation(FRotator(-47,0,0));
	Arm->SocketOffset=FVector(0,0,60);
	Arm->bDoCollisionTest=false;
	Arm->bEnableCameraLag=true; Arm->CameraLagSpeed=8.f; Arm->CameraLagMaxDistance=220.f;
	Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm,USpringArmComponent::SocketName);
	Camera->FieldOfView=54.f;
	// post-process: PS5-bar bloom/vignette/grade on RTX 2080
	Camera->PostProcessSettings.bOverride_BloomIntensity=true; Camera->PostProcessSettings.BloomIntensity=0.85f;
	Camera->PostProcessSettings.bOverride_BloomThreshold=true; Camera->PostProcessSettings.BloomThreshold=0.55f;
	Camera->PostProcessSettings.bOverride_VignetteIntensity=true; Camera->PostProcessSettings.VignetteIntensity=0.42f;
	Camera->PostProcessSettings.bOverride_ColorSaturation=true; Camera->PostProcessSettings.ColorSaturation=FVector4(1.12f,1.12f,1.12f,1.f);
	Camera->PostProcessSettings.bOverride_ColorContrast=true; Camera->PostProcessSettings.ColorContrast=FVector4(1.06f,1.06f,1.06f,1.f);
	Camera->PostProcessSettings.bOverride_AutoExposureMinBrightness=true; Camera->PostProcessSettings.AutoExposureMinBrightness=0.35f;
	Camera->PostProcessSettings.bOverride_AutoExposureMaxBrightness=true; Camera->PostProcessSettings.AutoExposureMaxBrightness=1.05f;
}
void AFRHero::BuildBody(int32 Team){
	for(auto* P:Parts) if(P) P->DestroyComponent(); Parts.Empty();
	USceneComponent* R=GetCapsuleComponent();
	FLinearColor TC=TeamCol(Team), Armor(0.15f,0.17f,0.22f), Dark(0.045f,0.045f,0.06f), Skin(0.62f,0.44f,0.32f);
	// legs / torso / pauldrons / head / helm crest / cape / sword+shield (rig-proportioned placeholder)
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,-16,-58),FRotator::ZeroRotator,Cyl(13,62),Dark,false,EFRMat::Cloth));
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,16,-58),FRotator::ZeroRotator,Cyl(13,62),Dark,false,EFRMat::Cloth));
	Parts.Add(AddPart(this,R,"Cube",FVector(6,-16,-90),FRotator::ZeroRotator,Box(34,20,12),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cube",FVector(6,16,-90),FRotator::ZeroRotator,Box(34,20,12),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,0,-2),FRotator::ZeroRotator,Cyl(30,72),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,0,8),FRotator::ZeroRotator,Cyl(31,14),TC*1.6f,false,EFRMat::Glow));
	Parts.Add(AddPart(this,R,"Sphere",FVector(0,-38,34),FRotator::ZeroRotator,Cyl(21,21),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Sphere",FVector(0,38,34),FRotator::ZeroRotator,Cyl(21,21),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,-46,-6),FRotator(0,0,12),Cyl(11,58),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,46,-6),FRotator(0,0,-12),Cyl(11,58),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Sphere",FVector(0,0,62),FRotator::ZeroRotator,Cyl(20,22),Skin,false,EFRMat::Flesh));
	Parts.Add(AddPart(this,R,"Sphere",FVector(-2,0,72),FRotator::ZeroRotator,Cyl(22,16),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cube",FVector(-2,0,92),FRotator::ZeroRotator,Box(44,6,20),TC*1.8f,false,EFRMat::Glow)); // crest
	Parts.Add(AddPart(this,R,"Cube",FVector(-30,0,-8),FRotator(10,0,0),Box(6,54,105),TC*0.55f,false,EFRMat::Cloth)); // cape
	Parts.Add(AddPart(this,R,"Cube",FVector(34,52,-16),FRotator(0,0,0),Box(8,52,68),Armor,false,EFRMat::Metal)); // shield
	Parts.Add(AddPart(this,R,"Sphere",FVector(40,52,-16),FRotator::ZeroRotator,Cyl(12,12),TC*2.f,false,EFRMat::Glow));
	Parts.Add(AddPart(this,R,"Cube",FVector(52,-52,6),FRotator(0,-35,0),Box(95,7,16),FLinearColor(0.75f,0.82f,0.95f)*1.3f,false,EFRMat::Metal)); // sword
	Parts.Add(AddPart(this,R,"Cube",FVector(12,-52,6),FRotator::ZeroRotator,Box(10,26,10),GoldCol(),false,EFRMat::Metal));
}

// ---------------- GameMode ----------------
AFRGameMode::AFRGameMode(){
	PrimaryActorTick.bCanEverTick=true;
	DefaultPawnClass=AFRHero::StaticClass();
	PlayerControllerClass=AFRPlayerController::StaticClass();
	HUDClass=AFRHUD::StaticClass();
}
AFRHero* AFRGameMode::Hero() const{
	if(APlayerController* PC=GetWorld()->GetFirstPlayerController()) return Cast<AFRHero>(PC->GetPawn());
	return nullptr;
}
void AFRGameMode::Log(const FString& Msg){
	FString Line=FString::Printf(TEXT("[%s] v%s %s\n"),*FDateTime::Now().ToString(),VERSION,*Msg);
	UE_LOG(LogTemp,Log,TEXT("FR %s"),*Msg);
	if(!LogPath.IsEmpty()) FFileHelper::SaveStringToFile(Line,*LogPath,FFileHelper::EEncodingOptions::ForceUTF8,&IFileManager::Get(),FILEWRITE_Append);
}
void AFRGameMode::SetEvent(const FString& S){ EventText=S; EventTimer=4.f; Log(S); }

void AFRGameMode::BeginPlay(){
	Super::BeginPlay();
	LogPath=FPaths::ProjectSavedDir()/TEXT("ForbiddenRealms.log");
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("Forbidden Realms v%s log start %s\n"),VERSION,*FDateTime::Now().ToString()),*LogPath);
	bTestMode=FParse::Param(FCommandLine::Get(),TEXT("FRTest"));
	UWorld* W=GetWorld();
	// Lighting rig: dusk sun + sky + atmosphere + fog (Lumen/VSM via DefaultEngine.ini)
	ADirectionalLight* Sun=W->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-48,32,0));
	if(Sun&&Sun->GetLightComponent()){ Sun->GetLightComponent()->SetIntensity(2.4f); Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f,0.82f,0.62f)); Sun->GetLightComponent()->SetCastShadows(true); }
	ASkyLight* Sky=W->SpawnActor<ASkyLight>(FVector::ZeroVector,FRotator::ZeroRotator);
	if(Sky&&Sky->GetLightComponent()){ Sky->GetLightComponent()->SetIntensity(0.55f); Sky->GetLightComponent()->SetLightColor(FLinearColor(0.45f,0.55f,0.85f)); }
	AActor* Atm=W->SpawnActor<AActor>(AActor::StaticClass(),FVector::ZeroVector,FRotator::ZeroRotator);
	USceneComponent* AR=NewObject<USceneComponent>(Atm); AR->RegisterComponent(); Atm->SetRootComponent(AR);
	USkyAtmosphereComponent* SA=NewObject<USkyAtmosphereComponent>(Atm); SA->RegisterComponent(); SA->AttachToComponent(AR,FAttachmentTransformRules::KeepRelativeTransform);
	AExponentialHeightFog* Fog=W->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector,FRotator::ZeroRotator);
	if(Fog&&Fog->GetComponent()){ Fog->GetComponent()->SetFogDensity(0.0016f); Fog->GetComponent()->SetFogInscatteringColor(FLinearColor(0.05f,0.07f,0.14f)); Fog->GetComponent()->SetFogHeightFalloff(0.12f); }
	if(AFRHero* H=Hero()){ H->BuildBody(TeamColor); H->SetActorLocation(FVector(0,0,140)); }
	BuildHub();
	SetEvent(TEXT("FORBIDDEN REALMS - Walk to the glowing Forsaken pad 1"));
	Log(TEXT("BeginPlay hub built"));
}

void AFRGameMode::ClearWorld(){
	for(AActor* A:WorldActors) if(A) A->Destroy(); WorldActors.Empty();
	for(auto& E:Enemies) if(E.Actor) E.Actor->Destroy(); Enemies.Empty();
	for(auto& G:Gens) if(G.Actor) G.Actor->Destroy(); Gens.Empty();
	for(auto& P:Pickups) if(P.Actor) P.Actor->Destroy(); Pickups.Empty();
	for(auto& P:Projs) if(P.Actor) P.Actor->Destroy(); Projs.Empty();
	for(auto& E:Effects) if(E.Actor) E.Actor->Destroy(); Effects.Empty();
	FlickerLights.Empty(); ExitDoor=nullptr; TreasureDoor=nullptr;
}
static AActor* Prop(AFRGameMode* GM,const FString& S,FVector L,FRotator R,FVector Sc,FLinearColor C,bool Coll=false,EFRMat Mat=EFRMat::Stone){
	AActor* A=SpawnProp(GM->GetWorld(),S,L,R,Sc,C,Coll,Mat); GM->WorldActors.Add(A); return A;
}
static void Brazier(AFRGameMode* GM,FVector P,FLinearColor Flame){
	Prop(GM,"Cylinder",P+FVector(0,0,55),FRotator::ZeroRotator,Cyl(16,110),Stone(0.7f),true);
	Prop(GM,"Cylinder",P+FVector(0,0,118),FRotator::ZeroRotator,Cyl(30,18),GoldCol(),false,EFRMat::Metal);
	AActor* F=Prop(GM,"Sphere",P+FVector(0,0,150),FRotator::ZeroRotator,Cyl(24,36),Flame*2.6f,false,EFRMat::Glow);
	APointLight* L=GM->GetWorld()->SpawnActor<APointLight>(P+FVector(0,0,175),FRotator::ZeroRotator);
	if(L&&L->PointLightComponent){ L->PointLightComponent->SetIntensity(9000.f); L->PointLightComponent->SetAttenuationRadius(950.f); L->PointLightComponent->SetLightColor(Flame); L->PointLightComponent->SetCastShadows(false); }
	GM->WorldActors.Add(L); GM->FlickerLights.Add(L); (void)F;
}
static void Arch(AFRGameMode* GM,FVector Center,float YawDeg,FLinearColor Col,const FString& Label,float H=620.f,float Wd=520.f){
	FVector Dir(FMath::Cos(FMath::DegreesToRadians(YawDeg)),FMath::Sin(FMath::DegreesToRadians(YawDeg)),0);
	FVector Side(-Dir.Y,Dir.X,0);
	for(int s=-1;s<=1;s+=2){
		FVector P=Center+Side*(s*Wd*0.5f);
		Prop(GM,"Cube",P+FVector(0,0,H*0.5f),FRotator(0,YawDeg,0),Box(90,90,H),Stone(0.85f),true);
		Prop(GM,"Cube",P+FVector(0,0,H+28),FRotator(0,YawDeg,0),Box(130,130,56),GoldCol(),false,EFRMat::Metal);
		Prop(GM,"Sphere",P+FVector(0,0,H+95),FRotator::ZeroRotator,Cyl(34,34),Col*2.4f,false,EFRMat::Glow);
	}
	Prop(GM,"Cube",Center+FVector(0,0,H+70),FRotator(0,YawDeg,0),Box(95,Wd+190,85),Stone(0.95f),true);
	Prop(GM,"Cube",Center+FVector(0,0,H+22),FRotator(0,YawDeg,0),Box(100,Wd+60,20),Col*1.9f,false,EFRMat::Glow);
	// portal sheet
	Prop(GM,"Cube",Center+FVector(0,0,H*0.46f),FRotator(0,YawDeg,0),Box(14,Wd-70,H*0.88f),Col*1.35f,false,EFRMat::Glow);
	AActor* T=GM->GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),Center+FVector(0,0,H+185),FRotator::ZeroRotator);
	USceneComponent* R=NewObject<USceneComponent>(T); R->RegisterComponent(); T->SetRootComponent(R);
	AddText(T,R,Label,FVector::ZeroVector,42,Col*1.4f,180.f);
	GM->WorldActors.Add(T);
	APointLight* L=GM->GetWorld()->SpawnActor<APointLight>(Center+FVector(0,0,320),FRotator::ZeroRotator);
	if(L&&L->PointLightComponent){ L->PointLightComponent->SetIntensity(14000.f); L->PointLightComponent->SetAttenuationRadius(1300.f); L->PointLightComponent->SetLightColor(Col); }
	GM->WorldActors.Add(L); GM->FlickerLights.Add(L);
}

void AFRGameMode::BuildHub(){
	ClearWorld(); bInHub=true;
	// circular platform + rim + seal rings
	Prop(this,"Cylinder",FVector(0,0,-30),FRotator::ZeroRotator,Cyl(3050,60),Stone(1.f),true);
	Prop(this,"Cylinder",FVector(0,0,4),FRotator::ZeroRotator,Cyl(2850,10),Stone(1.25f),true);
	Prop(this,"Cylinder",FVector(0,0,12),FRotator::ZeroRotator,Cyl(620,14),Stone(0.75f),true);
	Prop(this,"Cylinder",FVector(0,0,22),FRotator::ZeroRotator,Cyl(520,8),FLinearColor(0.9f,0.7f,0.25f)*1.5f,false,EFRMat::Metal);
	Prop(this,"Cylinder",FVector(0,0,24),FRotator::ZeroRotator,Cyl(430,8),Stone(0.6f));
	for(int i=0;i<24;i++){ float A=i*15.f; FVector P(FMath::Cos(FMath::DegreesToRadians(A))*472,FMath::Sin(FMath::DegreesToRadians(A))*472,34);
		Prop(this,"Cube",P,FRotator(0,A,0),Box(70,26,18),FLinearColor(0.4f,0.85f,1.f)*1.8f); }
	// detail pass: radial tile seams, worn patches, rubble (deterministic, no RNG drift)
	for(int i=0;i<16;i++){ float A=i*22.5f; FVector D(FMath::Cos(FMath::DegreesToRadians(A)),FMath::Sin(FMath::DegreesToRadians(A)),0);
		Prop(this,"Cube",D*1650+FVector(0,0,16),FRotator(0,A,0),Box(2050,14,7),Stone(0.55f)); }
	for(int i=0;i<48;i++){ float A=i*137.5f; float R=750+((i*389)%2050);
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*R,FMath::Sin(FMath::DegreesToRadians(A))*R,18);
		Prop(this,"Cylinder",P,FRotator::ZeroRotator,Cyl(20+(i%5)*9,5),Stone(0.72f+(i%4)*0.13f)); }
	for(int i=0;i<36;i++){ float A=i*97.3f; float R=900+((i*613)%1900);
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*R,FMath::Sin(FMath::DegreesToRadians(A))*R,26);
		Prop(this,"Cube",P,FRotator(0,i*41%180,i*17%24-12),Box(46+(i%4)*20,38,30+(i%3)*14),Stone(0.8f),true); }
	// title monolith south of center, facing spawn camera
	{ AActor* T=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),FVector(700,0,300),FRotator::ZeroRotator);
	  USceneComponent* R=NewObject<USceneComponent>(T); R->RegisterComponent(); T->SetRootComponent(R);
	  AddText(T,R,TEXT("FORBIDDEN REALMS"),FVector::ZeroVector,64,GoldCol()*1.5f,180.f);
	  AddText(T,R,TEXT("THE WORLD HUB"),FVector(0,0,-105),44,FLinearColor(0.75f,0.85f,1.f),180.f);
	  WorldActors.Add(T); }
	// 8 realm lanes (north = +X left open for finale)
	const float Angles[8]={38,76,114,152,208,246,284,322};
	for(int r=0;r<8;r++){
		float A=Angles[r]; FVector Dir(FMath::Cos(FMath::DegreesToRadians(A)),FMath::Sin(FMath::DegreesToRadians(A)),0);
		FLinearColor C=RealmCol(r);
		// lane strip
		Prop(this,"Cube",Dir*1780+FVector(0,0,14),FRotator(0,A,0),Box(2250,300,12),RealmStone(r,1.15f),true);
		Prop(this,"Cube",Dir*1780+FVector(0,0,22),FRotator(0,A,0),Box(2250,26,8),C*1.7f,false,EFRMat::Glow);
		for(int p=0;p<5;p++){
			FVector P=Dir*(950+p*360);
			bool bUnlocked=(r==0&&p==0);
			bool bDone=(r==0&&p==0&&bForsaken1Done);
			FLinearColor PC=bDone?FLinearColor(0.3f,1.f,0.4f)*2.f:(bUnlocked?C*2.4f:C*0.45f);
			Prop(this,"Cylinder",P+FVector(0,0,20),FRotator::ZeroRotator,Cyl(132,26),RealmStone(r,1.3f),true);
			Prop(this,"Cylinder",P+FVector(0,0,36),FRotator::ZeroRotator,Cyl(108,10),PC,false,EFRMat::Glow);
			AActor* T=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P+FVector(0,0,120),FRotator::ZeroRotator);
			USceneComponent* R=NewObject<USceneComponent>(T); R->RegisterComponent(); T->SetRootComponent(R);
			AddText(T,R,bDone?TEXT("DONE"):FString::Printf(TEXT("%d"),p+1),FVector::ZeroVector,40,PC,180.f);
			WorldActors.Add(T);
		}
		Arch(this,Dir*2780,A,C,FString::Printf(TEXT("%s\n%s"),REALMS[r],BOSSES[r]));
		if(r%2==0) Brazier(this,Dir*760+FVector(-Dir.Y,Dir.X,0)*330,C);
	}
	// finale lane north: 2 pads -> ARES -> 2 pads -> DIABLO
	Prop(this,"Cube",FVector(2050,0,14),FRotator::ZeroRotator,Box(3300,380,12),ZoneStone(4,1.1f),true);
	Prop(this,"Cube",FVector(2050,0,22),FRotator::ZeroRotator,Box(3300,30,8),FLinearColor(1.f,0.2f,0.35f)*1.8f,false,EFRMat::Glow);
	const float FP[4]={950,1360,2380,2790};
	for(int p=0;p<4;p++){
		Prop(this,"Cylinder",FVector(FP[p],0,20),FRotator::ZeroRotator,Cyl(132,26),ZoneStone(4,1.35f),true);
		Prop(this,"Cylinder",FVector(FP[p],0,36),FRotator::ZeroRotator,Cyl(108,10),FLinearColor(1.f,0.25f,0.4f)*0.7f,false,EFRMat::Glow);
	}
	Arch(this,FVector(1880,0,0),0,FLinearColor(1.f,0.2f,0.45f),TEXT("FALLEN ANGEL ARES"),700,560);
	Arch(this,FVector(3350,0,0),0,FLinearColor(1.f,0.32f,0.02f),TEXT("DIABLO"),860,680);
	Brazier(this,FVector(760,-430,0),FLinearColor(1.f,0.45f,0.1f));
	Brazier(this,FVector(760,430,0),FLinearColor(1.f,0.45f,0.1f));
	Log(TEXT("Hub built: 8 lanes x5+boss, finale 2-Ares-2-Diablo"));
}

static AActor* EnemyActor(AFRGameMode* GM,FVector P,FLinearColor Bone){
	AActor* A=GM->GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P,FRotator::ZeroRotator);
	USceneComponent* R=NewObject<USceneComponent>(A); R->RegisterComponent(); A->SetRootComponent(R);
	AddPart(A,R,"Cylinder",FVector(0,-15,42),FRotator::ZeroRotator,Cyl(10,84),Bone);
	AddPart(A,R,"Cylinder",FVector(0,15,42),FRotator::ZeroRotator,Cyl(10,84),Bone);
	AddPart(A,R,"Cylinder",FVector(0,0,118),FRotator::ZeroRotator,Cyl(26,66),Bone);
	for(int i=0;i<3;i++) AddPart(A,R,"Cylinder",FVector(0,0,100+i*20),FRotator::ZeroRotator,Cyl(30,7),Bone*0.85f);
	AddPart(A,R,"Cylinder",FVector(0,-42,108),FRotator(0,0,18),Cyl(9,66),Bone);
	AddPart(A,R,"Cylinder",FVector(0,42,108),FRotator(0,0,-18),Cyl(9,66),Bone);
	AddPart(A,R,"Sphere",FVector(0,0,178),FRotator::ZeroRotator,Cyl(24,27),Bone*1.15f);
	AddPart(A,R,"Sphere",FVector(20,-10,182),FRotator::ZeroRotator,Cyl(5,5),FLinearColor(0.3f,1.f,0.6f)*2.6f);
	AddPart(A,R,"Sphere",FVector(20,10,182),FRotator::ZeroRotator,Cyl(5,5),FLinearColor(0.3f,1.f,0.6f)*2.6f);
	AddPart(A,R,"Cube",FVector(44,-52,92),FRotator(0,-30,0),Box(80,6,13),FLinearColor(0.7f,0.75f,0.85f),false,EFRMat::Metal);
	return A;
}
static void PickupProp(AFRGameMode* GM,const FString& Type,FVector P){
	AActor* A=GM->GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P,FRotator::ZeroRotator);
	USceneComponent* R=NewObject<USceneComponent>(A); R->RegisterComponent(); A->SetRootComponent(R);
	if(Type=="Key"){ AddPart(A,R,"Sphere",FVector(0,0,70),FRotator::ZeroRotator,Cyl(20,20),GoldCol()*2.f,false,EFRMat::Metal); AddPart(A,R,"Cube",FVector(0,0,28),FRotator::ZeroRotator,Box(12,12,62),GoldCol()*1.7f,false,EFRMat::Metal); }
	else if(Type=="Potion"){ AddPart(A,R,"Sphere",FVector(0,0,44),FRotator::ZeroRotator,Cyl(26,30),FLinearColor(0.2f,0.7f,1.f)*1.9f,false,EFRMat::Glow); AddPart(A,R,"Cylinder",FVector(0,0,84),FRotator::ZeroRotator,Cyl(10,28),GoldCol(),false,EFRMat::Metal); }
	else if(Type=="Food"){ AddPart(A,R,"Sphere",FVector(0,0,42),FRotator::ZeroRotator,Cyl(34,30),FLinearColor(0.62f,0.34f,0.14f),false,EFRMat::Flesh); AddPart(A,R,"Cylinder",FVector(38,0,42),FRotator(0,0,90),Cyl(8,44),FLinearColor(0.85f,0.80f,0.70f),false,EFRMat::Bone); }
	else { AddPart(A,R,"Cube",FVector(0,0,34),FRotator::ZeroRotator,Box(74,52,52),FLinearColor(0.30f,0.18f,0.08f),false,EFRMat::Wood); AddPart(A,R,"Cube",FVector(0,0,64),FRotator::ZeroRotator,Box(78,56,14),GoldCol()*1.4f,false,EFRMat::Metal); }
	FRPickup PK; PK.Actor=A; PK.Pos=P; PK.Type=Type; GM->Pickups.Add(PK);
}

void AFRGameMode::BuildLevel1(){
	ClearWorld(); bInHub=false; bExitOpen=false;
	FLinearColor Green(0.2f,1.f,0.55f);
	Prop(this,"Cube",FVector(0,0,-30),FRotator::ZeroRotator,Box(3900,3900,60),ZoneStone(2,0.85f),true);
	Prop(this,"Cube",FVector(0,0,3),FRotator::ZeroRotator,Box(3700,3700,8),ZoneStone(2,1.1f),true);
	// zone floor slabs (visual only, sit above seams): west spawn warm ash,
	// center sickly green-grey, east exit deep green -- read the room by color
	Prop(this,"Cube",FVector(-1250,0,12),FRotator::ZeroRotator,Box(1400,3680,5),ZoneStone(1,1.25f));
	Prop(this,"Cube",FVector(0,0,12),FRotator::ZeroRotator,Box(1100,3680,5),ZoneStone(2,1.3f));
	Prop(this,"Cube",FVector(1250,0,12),FRotator::ZeroRotator,Box(1400,3680,5),ZoneStone(3,1.35f));
	// gold threshold strips at the two zone borders
	Prop(this,"Cube",FVector(-550,0,16),FRotator::ZeroRotator,Box(22,3680,6),GoldCol(),false,EFRMat::Metal);
	Prop(this,"Cube",FVector(550,0,16),FRotator::ZeroRotator,Box(22,3680,6),GoldCol(),false,EFRMat::Metal);
	// floor inlay cross + rings
	Prop(this,"Cube",FVector(0,0,10),FRotator::ZeroRotator,Box(3600,34,6),Green*1.2f);
	Prop(this,"Cube",FVector(0,0,10),FRotator::ZeroRotator,Box(34,3600,6),Green*1.2f);
	// detail pass: flagstone seams, cracks, moss, rubble, wall-base trim
	for(int i=-4;i<=4;i++){ Prop(this,"Cube",FVector(i*420,0,9),FRotator::ZeroRotator,Box(12,3680,6),Stone(0.6f));
		Prop(this,"Cube",FVector(0,i*420,9),FRotator::ZeroRotator,Box(3680,12,6),Stone(0.6f)); }
	for(int i=0;i<64;i++){ float X=-1750+((i*521)%3500), Y=-1750+((i*733)%3500);
		Prop(this,"Cylinder",FVector(X,Y,11),FRotator::ZeroRotator,Cyl(16+(i%6)*8,4),
			(i%3==0)?FLinearColor(0.08f,0.16f,0.09f):Stone(0.7f+(i%5)*0.12f)); }
	for(int i=0;i<40;i++){ float X=-1700+((i*457)%3400), Y=-1700+((i*659)%3400);
		Prop(this,"Cube",FVector(X,Y,14),FRotator(0,i*53%180,0),Box(55+(i%4)*26,6,4),Stone(0.5f)); }
	for(int i=0;i<30;i++){ float X=-1650+((i*587)%3300), Y=(i%2?-1680:1680)+((i*71)%120-60);
		Prop(this,"Cube",FVector(X,Y,30),FRotator(0,i*37%180,i*13%20-10),Box(58+(i%4)*24,48,42),Stone(0.85f),true); }
	// perimeter walls with battlements
	for(int s=0;s<4;s++){
		float A=s*90.f; FVector Dir(FMath::Cos(FMath::DegreesToRadians(A)),FMath::Sin(FMath::DegreesToRadians(A)),0);
		Prop(this,"Cube",Dir*1880+FVector(0,0,260),FRotator(0,A,0),Box(120,3900,520),ZoneStone(2,0.8f),true);
		for(int i=-8;i<=8;i++){ FVector Side(-Dir.Y,Dir.X,0);
			Prop(this,"Cube",Dir*1880+Side*(i*220)+FVector(0,0,565),FRotator(0,A,0),Box(150,130,95),ZoneStone(2,1.15f),true); }
	}
	// pillars + braziers + dead trees / tombstones dressing
	const FVector Pillars[]={{-900,-900,0},{-900,900,0},{500,-1100,0},{500,1100,0},{1300,-700,0},{1300,700,0}};
	for(auto& P:Pillars){
		Prop(this,"Cylinder",P+FVector(0,0,300),FRotator::ZeroRotator,Cyl(85,600),ZoneStone(P.X>900?3:(P.X<-550?1:2),1.2f),true);
		Prop(this,"Cube",P+FVector(0,0,625),FRotator::ZeroRotator,Box(240,240,60),GoldCol(),false,EFRMat::Metal);
		Prop(this,"Cube",P+FVector(0,0,35),FRotator::ZeroRotator,Box(250,250,70),Stone(0.7f),true);
	}
	Brazier(this,FVector(-1400,-500,0),Green); Brazier(this,FVector(-1400,500,0),Green);
	Brazier(this,FVector(200,-1500,0),Green); Brazier(this,FVector(200,1500,0),Green);
	Brazier(this,FVector(1550,-1250,0),Green); Brazier(this,FVector(1550,1250,0),Green);
	for(int i=0;i<14;i++){
		float X=-1600+ (i*263)%3200, Y=(i%2? -1620:1620)+((i*97)%160-80);
		Prop(this,"Cube",FVector(X,Y,70),FRotator(0,(i*37)%50-25,6),Box(28,95,140),Stone(1.15f),true);
	}
	// mid wall with two doors: treasure door north gap, exit gate east room
	Prop(this,"Cube",FVector(850,-1150,240),FRotator::ZeroRotator,Box(90,1400,480),ZoneStone(3,0.95f),true);
	Prop(this,"Cube",FVector(850,1150,240),FRotator::ZeroRotator,Box(90,1400,480),ZoneStone(3,0.95f),true);
	// door actors (destroyed on unlock)
	auto MakeDoor=[&](FVector P,FLinearColor C,const FString& Label)->AActor*{
		AActor* A=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P,FRotator::ZeroRotator);
		USceneComponent* R=NewObject<USceneComponent>(A); R->RegisterComponent(); A->SetRootComponent(R);
		AddPart(A,R,"Cube",FVector(0,0,230),FRotator::ZeroRotator,Box(70,820,460),FLinearColor(0.16f,0.10f,0.05f),true,EFRMat::Wood);
		for(int i=-3;i<=3;i++) AddPart(A,R,"Cube",FVector(-42,i*115,230),FRotator::ZeroRotator,Box(18,34,470),GoldCol(),false,EFRMat::Metal);
		AddPart(A,R,"Sphere",FVector(-55,0,230),FRotator::ZeroRotator,Cyl(42,42),C*2.2f,false,EFRMat::Glow);
		AddText(A,R,Label,FVector(-70,0,545),52,C*1.5f,180.f);
		WorldActors.Add(A); return A;
	};
	ExitDoor=MakeDoor(FVector(850,0,0),Green,TEXT("EXIT GATE - KEY"));
	// generators: bone piles with green soul-fire cores
	const FVector GP[]={{-500,-1250,0},{-200,1250,0},{1250,0,0}};
	for(int i=0;i<3;i++){
		AActor* A=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),GP[i],FRotator::ZeroRotator);
		USceneComponent* R=NewObject<USceneComponent>(A); R->RegisterComponent(); A->SetRootComponent(R);
		AddPart(A,R,"Cylinder",FVector(0,0,45),FRotator::ZeroRotator,Cyl(150,90),ZoneStone(2,0.8f),true);
		for(int b=0;b<8;b++){ float A2=b*45.f;
			AddPart(A,R,"Cylinder",FVector(FMath::Cos(FMath::DegreesToRadians(A2))*105,FMath::Sin(FMath::DegreesToRadians(A2))*105,150),FRotator(24,A2,0),Cyl(15,230),FLinearColor(0.80f,0.76f,0.64f),false,EFRMat::Bone); }
		AddPart(A,R,"Sphere",FVector(0,0,205),FRotator::ZeroRotator,Cyl(62,72),Green*2.5f,false,EFRMat::Glow);
		AddPart(A,R,"Sphere",FVector(0,0,330),FRotator::ZeroRotator,Cyl(34,40),FLinearColor(0.80f,0.76f,0.64f),false,EFRMat::Bone);
		AddText(A,R,TEXT("GENERATOR"),FVector(0,0,455),46,Green*1.6f,180.f);
		APointLight* L=GetWorld()->SpawnActor<APointLight>(GP[i]+FVector(0,0,260),FRotator::ZeroRotator);
		if(L&&L->PointLightComponent){ L->PointLightComponent->SetIntensity(12000.f); L->PointLightComponent->SetAttenuationRadius(1150.f); L->PointLightComponent->SetLightColor(Green); }
		WorldActors.Add(L); FlickerLights.Add(L);
		FRGen G; G.Actor=A; G.Pos=GP[i]; Gens.Add(G);
	}
	// exit pad east
	ExitPos=FVector(1520,0,0);
	Prop(this,"Cylinder",ExitPos+FVector(0,0,18),FRotator::ZeroRotator,Cyl(170,24),ZoneStone(3,1.3f),true);
	Prop(this,"Cylinder",ExitPos+FVector(0,0,34),FRotator::ZeroRotator,Cyl(140,10),Green*0.7f,false,EFRMat::Glow);
	Arch(this,FVector(1740,0,0),0,Green,TEXT("EXIT"),560,460);
	// pickups
	PickupProp(this,"Key",FVector(-1250,-1250,0));
	PickupProp(this,"Key",FVector(250,1450,0));
	PickupProp(this,"Potion",FVector(-1050,650,0));
	PickupProp(this,"Potion",FVector(1150,-1050,0));
	PickupProp(this,"Food",FVector(-650,0,0));
	PickupProp(this,"Food",FVector(1050,950,0));
	PickupProp(this,"Treasure",FVector(-1550,1450,0));
	PickupProp(this,"Treasure",FVector(1450,1450,0));
	PickupProp(this,"Treasure",FVector(1450,-1450,0));
	// title
	{ AActor* T=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),FVector(-950,0,430),FRotator::ZeroRotator);
	  USceneComponent* R=NewObject<USceneComponent>(T); R->RegisterComponent(); T->SetRootComponent(R);
	  AddText(T,R,TEXT("FORSAKEN PROVINCE - LEVEL 1"),FVector::ZeroVector,72,Green*1.5f,180.f);
	  AddText(T,R,TEXT("Destroy 3 generators"),FVector(0,0,-95),42,FLinearColor(0.9f,0.95f,0.9f),180.f);
	  WorldActors.Add(T); }
	Log(TEXT("Level1 built: 3 generators, exit gate, pickups"));
}
void AFRGameMode::EnterLevel1(){
	BuildLevel1();
	if(AFRHero* H=Hero()){ H->SetActorLocation(FVector(-1180,0,140)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("FORSAKEN PROVINCE 1 - Destroy the 3 bone generators"));
}
void AFRGameMode::ReturnHub(bool bComplete){
	if(bComplete){ bForsaken1Done=true; Gold+=300; XP+=100; }
	BuildHub();
	if(AFRHero* H=Hero()) H->SetActorLocation(FVector(0,0,140));
	SetEvent(bComplete?TEXT("LEVEL COMPLETE - Forsaken pad 1 cleared"):TEXT("Returned to World Hub"));
}

void AFRGameMode::DamageEnemy(int32 Idx,float Dmg){
	if(!Enemies.IsValidIndex(Idx)) return;
	Enemies[Idx].HP-=Dmg;
	if(Enemies[Idx].HP<=0 && !Enemies[Idx].bDying){
		// death animation placeholder: tip over + sink (ragdoll replaces this with skinned mesh)
		Enemies[Idx].bDying=true; Enemies[Idx].DeathT=0;
		FVector P=Enemies[Idx].Actor?Enemies[Idx].Actor->GetActorLocation():FVector::ZeroVector;
		XP+=15; Turbo=FMath::Min(100.f,Turbo+6);
		AActor* E=SpawnProp(GetWorld(),"Sphere",P+FVector(0,0,110),FRotator::ZeroRotator,Cyl(60,60),FLinearColor(0.3f,1.f,0.6f)*2.f);
		FREffect Ef; Ef.Actor=E; Ef.MaxLife=0.45f; Ef.Grow=900; Effects.Add(Ef);
		if(XP>=Level*100){ Level++; MaxHP+=10; HP=MaxHP; SetEvent(FString::Printf(TEXT("LEVEL UP - %d"),Level)); }
	}
}
void AFRGameMode::DamageHero(float Dmg){
	if(bDead||bGod) return;
	HP-=Dmg;
	if(HP<=0){ HP=0; bDead=true; DeathTimer=2.6f; Deaths++;
		SetEvent(FString::Printf(TEXT("%s hero DOWNED - respawn in 3"),TeamName(TeamColor)));
		Log(FString::Printf(TEXT("Hero died deaths=%d"),Deaths)); }
	else SetEvent(FString::Printf(TEXT("%s hero needs help - HP %.0f"),TeamName(TeamColor),HP));
}
void AFRGameMode::Attack(bool bTurbo){
	AFRHero* H=Hero(); if(!H||AtkCd>0) return;
	if(bTurbo){ if(Turbo<30){ SetEvent(TEXT("Turbo needs 30")); return; } Turbo-=30; AtkCd=0.55f; }
	else AtkCd=0.34f;
	FVector F=H->GetActorForwardVector(); F.Z=0; F=F.GetSafeNormal();
	FVector Start=H->GetActorLocation()+F*90+FVector(0,0,20);
	AActor* A=SpawnProp(GetWorld(),"Sphere",Start,FRotator::ZeroRotator,Cyl(bTurbo?42:22,bTurbo?42:22),TeamCol(TeamColor)*(bTurbo?3.f:2.2f));
	FRProj P; P.Actor=A; P.Vel=F*(bTurbo?1900:1350); P.Life=bTurbo?1.4f:0.8f; P.Dmg=(bTurbo?70:26)*DbgDamage; P.bPierce=bTurbo; Projs.Add(P);
	AtkAnimT=0.28f; Log(bTurbo?TEXT("Turbo attack"):TEXT("Attack"));
}
void AFRGameMode::UsePotion(){
	AFRHero* H=Hero(); if(!H) return;
	if(Potions<=0){ SetEvent(TEXT("No potions")); return; }
	Potions--; FVector C=H->GetActorLocation();
	SetEvent(FString::Printf(TEXT("%s hero used a potion"),TeamName(TeamColor)));
	AActor* E=SpawnProp(GetWorld(),"Sphere",C+FVector(0,0,60),FRotator::ZeroRotator,Cyl(80,80),FLinearColor(0.25f,0.75f,1.f)*2.f);
	FREffect Ef; Ef.Actor=E; Ef.MaxLife=0.6f; Ef.Grow=1500; Effects.Add(Ef);
	for(int i=Enemies.Num()-1;i>=0;i--)
		if(Enemies[i].Actor&&FVector::Dist2D(Enemies[i].Actor->GetActorLocation(),C)<620) DamageEnemy(i,90*DbgDamage);
	for(auto& G:Gens) if(G.bAlive&&FVector::Dist2D(G.Pos,C)<620){ G.HP-=60; }
}
void AFRGameMode::Shot(const FString& Name){
	FString Path=FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name;
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
	FScreenshotRequest::RequestScreenshot(Path,false,false);
	Log(TEXT("Screenshot ")+Path);
}
void AFRGameMode::TickTest(float Dt){
	TestTimer+=Dt;
	auto At=[&](float T){ return TestTimer>=T&&TestTimer-Dt<T; };
	AFRHero* H=Hero();
	if(At(2.5f)) Shot(TEXT("fr-01-hub.png"));
	if(At(4.f)&&H){ // stand on Forsaken pad1 direction 322deg r950
		float A=FMath::DegreesToRadians(322.f);
		H->SetActorLocation(FVector(FMath::Cos(A)*950,FMath::Sin(A)*950,160)); Shot(TEXT("fr-02-pad.png")); }
	if(At(5.5f)) EnterLevel1();
	if(At(7.5f)) Shot(TEXT("fr-03-level1.png"));
	if(At(9.f)&&H){ H->SetActorLocation(FVector(-500,-950,160)); H->SetActorRotation(FRotator(0,-90,0)); Attack(true); }
	if(At(10.5f)) Shot(TEXT("fr-04-combat.png"));
	if(At(11.5f)){ HP=5; DamageHero(999.f); Shot(TEXT("fr-05-death.png")); }
	if(At(14.5f)){ Log(FString::Printf(TEXT("TEST DONE hub=%d enemies=%d gens=%d hp=%.0f deaths=%d dead=%d"),bInHub?1:0,Enemies.Num(),Gens.Num(),HP,Deaths,bDead?1:0)); Shot(TEXT("fr-06-final.png")); }
}

void AFRGameMode::Tick(float Dt){
	Super::Tick(Dt); TimeNow+=Dt;
	if(EventTimer>0) EventTimer-=Dt;
	AtkCd=FMath::Max(0.f,AtkCd-Dt); HurtCd=FMath::Max(0.f,HurtCd-Dt);
	Turbo=FMath::Min(100.f,Turbo+Dt*3.2f);
	// flicker
	for(int i=0;i<FlickerLights.Num();i++) if(APointLight* L=Cast<APointLight>(FlickerLights[i]))
		if(L->PointLightComponent) L->PointLightComponent->SetIntensity(10500.f+3500.f*FMath::Sin(TimeNow*9.f+i*1.7f));
	AFRHero* H=Hero(); if(!H) return;
	FVector HP0=H->GetActorLocation();
	if(bTestMode) TickTest(Dt);
	// ---- animation placeholder (shared-skeleton stand-in: limb swing/bob/attack/death tip) ----
	AnimT+=Dt; AtkAnimT=FMath::Max(0.f,AtkAnimT-Dt);
	if(H->Parts.Num()>=18){
		float Sp=H->GetVelocity().Size2D(); float Sw=FMath::Sin(AnimT*11.f)*FMath::Clamp(Sp/620.f,0.f,1.f)*38.f;
		float Bob=FMath::Abs(FMath::Sin(AnimT*11.f))*FMath::Clamp(Sp/620.f,0.f,1.f)*7.f;
		if(bDead){ H->SetActorRotation(FRotator(0,H->GetActorRotation().Yaw,82.f)); }
		else{
			H->Parts[0]->SetRelativeRotation(FRotator(Sw,0,0));   // leg L
			H->Parts[1]->SetRelativeRotation(FRotator(-Sw,0,0));  // leg R
			H->Parts[8]->SetRelativeRotation(FRotator(-Sw,0,12)); // arm L
			float Atk=AtkAnimT>0?FMath::Sin((0.28f-AtkAnimT)/0.28f*PI)*-105.f:0.f;
			H->Parts[9]->SetRelativeRotation(FRotator(Sw+Atk,0,-12)); // arm R + attack swing
			H->Parts[16]->SetRelativeRotation(FRotator(Atk*0.7f,-35,0)); // sword
			H->Parts[13]->SetRelativeRotation(FRotator(10+FMath::Sin(AnimT*5.f)*5.f,0,0)); // cape sway
			(void)Bob;
		}
	}
	// ---- death mechanic: downed timer, then respawn at level start / hub center ----
	if(bDead){
		DeathTimer-=Dt;
		if(DeathTimer<=0){ bDead=false; HP=MaxHP; HurtCd=1.5f;
			H->SetActorRotation(FRotator(0,0,0));
			H->SetActorLocation(bInHub?FVector(0,0,140):FVector(-1180,0,140));
			SetEvent(FString::Printf(TEXT("%s hero respawned - deaths %d"),TeamName(TeamColor),Deaths));
			Log(TEXT("Hero respawned")); }
		return;
	}
	if(bInHub){
		float A=FMath::DegreesToRadians(322.f);
		FVector Pad(FMath::Cos(A)*950,FMath::Sin(A)*950,0);
		if(FVector::Dist2D(HP0,Pad)<150 && !bTestMode) EnterLevel1();
		else if(FVector::Dist2D(HP0,Pad)<150 && bTestMode && TestTimer>5.f && TestTimer<5.4f) { /* test drives */ }
		return;
	}
	// generators spawn
	int32 AliveGens=0;
	for(auto& G:Gens){
		if(!G.bAlive) continue;
		if(G.HP<=0){ G.bAlive=false; if(G.Actor) G.Actor->Destroy(); G.Actor=nullptr; XP+=50; Gold+=75;
			int32 Left=0; for(auto& X:Gens) if(X.bAlive) Left++;
			SetEvent(FString::Printf(TEXT("Generator destroyed - %d left"),Left));
			if(Left==0) SetEvent(TEXT("All generators destroyed - exit pad open (key for gate)"));
			continue; }
		AliveGens++;
		G.Timer-=Dt*DbgSpawn;
		float Weak=G.HP/G.MaxHP;
		if(G.Timer<=0 && Enemies.Num()<26){
			G.Timer=FMath::Lerp(5.2f,3.0f,Weak);
			FVector P=G.Pos+FVector(FMath::RandRange(-220,220),FMath::RandRange(-220,220),10);
			FREnemy E; E.Actor=EnemyActor(this,P,FLinearColor(0.80f,0.76f,0.64f));
			E.HP=Weak<0.4f?18:32; E.Speed=Weak<0.4f?175:235; E.Bob=FMath::RandRange(0.f,6.f);
			Enemies.Add(E);
		}
	}
	// enemies chase + hit hero
	for(int i=Enemies.Num()-1;i>=0;i--){
		auto& E=Enemies[i]; if(!E.Actor){ Enemies.RemoveAt(i); continue; }
		if(E.bDying){ E.DeathT+=Dt; FVector P=E.Actor->GetActorLocation();
			P.Z=6-E.DeathT*55.f; E.Actor->SetActorLocation(P);
			E.Actor->SetActorRotation(FRotator(0,E.Actor->GetActorRotation().Yaw,FMath::Min(88.f,E.DeathT*260.f)));
			if(E.DeathT>0.85f){ E.Actor->Destroy(); Enemies.RemoveAt(i); } continue; }
		FVector P=E.Actor->GetActorLocation(); E.Bob+=Dt*7.f; E.AtkCd-=Dt;
		FVector To=HP0-P; To.Z=0; float D=To.Size();
		if(D>95){ FVector N=To/D; P+=N*E.Speed*Dt; P.Z=6+FMath::Abs(FMath::Sin(E.Bob))*7;
			E.Actor->SetActorLocation(P); E.Actor->SetActorRotation(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(N.Y,N.X)),0)); }
		else if(E.AtkCd<=0){ E.AtkCd=0.9f;
			if(!bGod&&HurtCd<=0){ HurtCd=0.35f; DamageHero(8.f); } }
	}
	// projectiles
	for(int i=Projs.Num()-1;i>=0;i--){
		auto& P=Projs[i]; P.Life-=Dt;
		if(!P.Actor||P.Life<=0){ if(P.Actor) P.Actor->Destroy(); Projs.RemoveAt(i); continue; }
		FVector Loc=P.Actor->GetActorLocation()+P.Vel*Dt; P.Actor->SetActorLocation(Loc);
		bool bConsumed=false;
		for(int e=Enemies.Num()-1;e>=0;e--)
			if(Enemies[e].Actor&&FVector::Dist2D(Enemies[e].Actor->GetActorLocation(),Loc)<95){ DamageEnemy(e,P.Dmg); if(!P.bPierce){ bConsumed=true; break; } }
		if(!bConsumed) for(auto& G:Gens)
			if(G.bAlive&&FVector::Dist2D(G.Pos,Loc)<190){ G.HP-=P.Dmg; if(!P.bPierce) bConsumed=true; break; }
		if(bConsumed){ P.Actor->Destroy(); Projs.RemoveAt(i); }
	}
	// effects grow/fade (scale up, then remove)
	for(int i=Effects.Num()-1;i>=0;i--){
		auto& E=Effects[i]; E.Life+=Dt;
		if(!E.Actor||E.Life>=E.MaxLife){ if(E.Actor) E.Actor->Destroy(); Effects.RemoveAt(i); continue; }
		float S=1.f+E.Grow*E.Life/100.f; E.Actor->SetActorScale3D(FVector(S,S,S*0.6f));
	}
	// pickups
	for(auto& P:Pickups){
		if(P.bTaken||!P.Actor) continue;
		P.Bob+=Dt*3.f; P.Actor->SetActorLocation(P.Pos+FVector(0,0,10+8*FMath::Sin(P.Bob)));
		P.Actor->SetActorRotation(FRotator(0,TimeNow*70,0));
		if(FVector::Dist2D(HP0,P.Pos)<130){
			P.bTaken=true; P.Actor->Destroy(); P.Actor=nullptr;
			if(P.Type=="Key"){ Keys++; SetEvent(FString::Printf(TEXT("Key picked up - %d"),Keys)); }
			else if(P.Type=="Potion"){ Potions++; SetEvent(TEXT("Potion picked up")); }
			else if(P.Type=="Food"){ HP=FMath::Min(MaxHP,HP+35); SetEvent(TEXT("Food - healed 35")); }
			else { Gold+=120; SetEvent(TEXT("Treasure +120 gold")); }
		}
	}
	// exit gate key + exit pad
	if(ExitDoor&&FVector::Dist2D(HP0,FVector(850,0,0))<260){
		if(Keys>0){ Keys--; ExitDoor->Destroy(); ExitDoor=nullptr; bExitOpen=true; SetEvent(TEXT("Exit Gate unlocked")); }
		else if(EventTimer<=0) SetEvent(TEXT("Locked - find a key"));
	}
	if(FVector::Dist2D(HP0,ExitPos)<175){
		int32 Left=0; for(auto& G:Gens) if(G.bAlive) Left++;
		if(Left==0) ReturnHub(true);
		else if(EventTimer<=0) SetEvent(FString::Printf(TEXT("Exit sealed - %d generators remain"),Left));
	}
}

// ---------------- Controller ----------------
void AFRPlayerController::BeginPlay(){
	Super::BeginPlay();
	bShowMouseCursor=true;
	SetInputMode(FInputModeGameAndUI());
}
bool AFRPlayerController::KeyDown(FKey K) const{ return IsInputKeyDown(K); }
bool AFRPlayerController::KeyPressed(FKey K){
	bool Now=IsInputKeyDown(K); bool Was=PrevKeys.FindRef(K.GetFName());
	PrevKeys.Add(K.GetFName(),Now); return Now&&!Was;
}
void AFRPlayerController::PlayerTick(float Dt){
	Super::PlayerTick(Dt);
	AFRGameMode* GM=Cast<AFRGameMode>(GetWorld()->GetAuthGameMode());
	AFRHero* H=Cast<AFRHero>(GetPawn());
	if(!GM||!H||GM->bDead) return;
	FVector Move=FVector::ZeroVector;
	if(KeyDown(EKeys::W)||KeyDown(EKeys::Up)) Move.X+=1;
	if(KeyDown(EKeys::S)||KeyDown(EKeys::Down)) Move.X-=1;
	if(KeyDown(EKeys::D)||KeyDown(EKeys::Right)) Move.Y+=1;
	if(KeyDown(EKeys::A)||KeyDown(EKeys::Left)) Move.Y-=1;
	if(!Move.IsZero()) H->AddMovementInput(Move.GetSafeNormal(),GM->DbgSpeed);
	if(KeyPressed(EKeys::SpaceBar)) H->Jump();
	if(KeyPressed(EKeys::J)||KeyPressed(EKeys::LeftMouseButton)) GM->Attack(false);
	if(KeyPressed(EKeys::K)) GM->Attack(true);
	if(KeyPressed(EKeys::E)||KeyPressed(EKeys::F)) GM->UsePotion();
	if(KeyPressed(EKeys::C)){ GM->TeamColor=(GM->TeamColor+1)%7; H->BuildBody(GM->TeamColor);
		GM->SetEvent(FString::Printf(TEXT("Team color: %s"),TeamName(GM->TeamColor))); }
	if(KeyPressed(EKeys::F1)||KeyPressed(EKeys::Tilde)) GM->bDebug=!GM->bDebug;
	if(GM->bDebug){
		if(KeyPressed(EKeys::One)) GM->DbgSpeed=FMath::Clamp(GM->DbgSpeed+0.25f,0.25f,3.f);
		if(KeyPressed(EKeys::Two)) GM->DbgDamage=FMath::Clamp(GM->DbgDamage+0.5f,0.5f,5.f);
		if(KeyPressed(EKeys::Three)) GM->DbgSpawn=FMath::Clamp(GM->DbgSpawn+0.5f,0.5f,4.f);
		if(KeyPressed(EKeys::G)) GM->bGod=!GM->bGod;
		if(KeyPressed(EKeys::R)){ GM->DbgSpeed=1; GM->DbgDamage=1; GM->DbgSpawn=1; GM->bGod=false; GM->SetEvent(TEXT("Debug defaults reset")); }
		if(KeyPressed(EKeys::L)){ FString Txt; FFileHelper::LoadFileToString(Txt,*GM->LogPath);
			FPlatformApplicationMisc::ClipboardCopy(*Txt); GM->SetEvent(TEXT("Log copied to clipboard (Share Log)")); }
	}
	if(KeyPressed(EKeys::H)&&!GM->bInHub) GM->ReturnHub(false);
}

// ---------------- HUD ----------------
void AFRHUD::Panel(float X,float Y,float W,float H,FColor C){ DrawRect(C,X,Y,W,H); }
void AFRHUD::Text(const FString& S,float X,float Y,FColor C,float Scale){
	DrawText(S,C,X,Y,GEngine->GetMediumFont(),Scale);
}
void AFRHUD::Bar(float X,float Y,float W,float H,float Frac,FColor Fill){
	DrawRect(FColor(0,0,0,170),X-2,Y-2,W+4,H+4);
	DrawRect(Fill,X,Y,W*FMath::Clamp(Frac,0.f,1.f),H);
}
void AFRHUD::DrawHUD(){
	Super::DrawHUD();
	AFRGameMode* GM=Cast<AFRGameMode>(GetWorld()->GetAuthGameMode()); if(!GM||!Canvas) return;
	float W=Canvas->SizeX;
	Panel(18,16,520,118,FColor(5,8,18,185));
	Text(FString::Printf(TEXT("FORBIDDEN REALMS  v%s  UNREAL"),VERSION),34,26,FColor(255,205,90),1.35f);
	Text(GM->bInHub?TEXT("WORLD HUB"):TEXT("FORSAKEN PROVINCE - LEVEL 1"),34,58,FColor(180,225,255),1.1f);
	Text(FString::Printf(TEXT("%s Hero  Lv %d   HP %.0f/%.0f   Keys %d  Potions %d  Gold %d"),
		TeamName(GM->TeamColor),GM->Level,GM->HP,GM->MaxHP,GM->Keys,GM->Potions,GM->Gold),34,86,FColor::White,1.f);
	Bar(34,112,300,12,GM->HP/GM->MaxHP,FColor(60,220,110));
	Bar(350,112,150,12,GM->Turbo/100.f,FColor(255,170,40));
	if(GM->bDead){ Panel(W/2-330,Canvas->SizeY/2-90,660,150,FColor(20,2,6,215));
		Text(TEXT("YOU DIED"),W/2-150,Canvas->SizeY/2-70,FColor(255,60,70),3.f);
		Text(FString::Printf(TEXT("Respawning in %.0f   Deaths %d"),FMath::CeilToFloat(GM->DeathTimer),GM->Deaths),W/2-150,Canvas->SizeY/2+10,FColor::White,1.3f); }
	if(GM->EventTimer>0&&!GM->EventText.IsEmpty()){
		Panel(W/2-430,26,860,46,FColor(5,8,18,190));
		Text(GM->EventText,W/2-410,38,FColor(255,240,190),1.15f);
	}
	Panel(18,Canvas->SizeY-64,W-36,46,FColor(5,8,18,165));
	Text(TEXT("WASD move   Mouse/J attack   K turbo   E potion   Space jump   C team color   H hub   F1 debug/log"),34,Canvas->SizeY-50,FColor(210,220,235),1.f);
	if(GM->bDebug){
		Panel(W-470,16,452,250,FColor(8,5,20,215));
		Text(TEXT("DEBUG"),W-450,28,FColor(255,120,220),1.3f);
		Text(FString::Printf(TEXT("Speed x%.2f  [1]    Damage x%.1f  [2]"),GM->DbgSpeed,GM->DbgDamage),W-450,66,FColor::White,1.f);
		Text(FString::Printf(TEXT("Spawn x%.1f  [3]    God %s  [G]"),GM->DbgSpawn,GM->bGod?TEXT("ON"):TEXT("off")),W-450,94,FColor::White,1.f);
		Text(FString::Printf(TEXT("Enemies %d  Gens %d  XP %.0f"),GM->Enemies.Num(),GM->Gens.Num(),GM->XP),W-450,122,FColor::White,1.f);
		Text(TEXT("[R] Reset defaults"),W-450,158,FColor(180,255,200),1.f);
		Text(TEXT("[L] Share Log - copy log to clipboard"),W-450,188,FColor(180,255,200),1.f);
		Text(FString::Printf(TEXT("Log: Saved/ForbiddenRealms.log")),W-450,218,FColor(170,180,200),0.9f);
	}
}
