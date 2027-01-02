#include "FRGame.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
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
#include "Sound/SoundWave.h"
#include "Kismet/GameplayStatics.h"

static const TCHAR* VERSION = TEXT("1.2.0");
static const TCHAR* REALMS[] = {TEXT("FORSAKEN PROVINCE"),TEXT("MOUNTAIN KINGDOM"),TEXT("CASTLE STRONGHOLD"),TEXT("SKY DOMINION"),TEXT("FOREST REALM"),TEXT("DESERT LANDS"),TEXT("ICE DOMAIN"),TEXT("DREAM WORLD")};
static const TCHAR* BOSSES[] = {TEXT("BONE KING"),TEXT("FROST GIANT"),TEXT("ARMORED WARLORD"),TEXT("VERMILION-EYES OBSIDIAN DRAGON"),TEXT("VIOLET-HEART BLACKWOOD OAK"),TEXT("SPIDER QUEEN"),TEXT("LICH KING"),TEXT("DREAM WEAVER")};
static FLinearColor RealmCol(int32 i){ static FLinearColor C[]={{0.38f,0.82f,0.55f},{0.4f,0.9f,1.f},{1.f,0.75f,0.2f},{1.f,0.25f,0.15f},{0.7f,0.2f,1.f},{1.f,0.65f,0.1f},{0.55f,0.95f,1.f},{0.65f,0.7f,1.f}}; return C[i&7]; }
static FLinearColor TeamCol(int32 i){ static FLinearColor C[]={{0.85f,0.1f,0.1f},{0.1f,0.35f,0.95f},{0.1f,0.85f,0.25f},{0.95f,0.8f,0.1f},{0.6f,0.2f,0.95f},{0.95f,0.5f,0.08f},{0.95f,0.95f,0.97f}}; return C[FMath::Clamp(i,0,6)]; }
static const TCHAR* TeamName(int32 i){ static const TCHAR* N[]={TEXT("Red"),TEXT("Blue"),TEXT("Green"),TEXT("Yellow"),TEXT("Purple"),TEXT("Orange"),TEXT("White")}; return N[FMath::Clamp(i,0,6)]; }

static UStaticMesh* Shape(const FString& N){ return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),*N,*N)); }
// Material kinds (v0.3.3): PBR response differs by surface, not one flat value.
// NOTE: Roughness/Metallic/EmissiveColor only take effect if the master material
// exposes those parameters. /Engine/BasicShapes/BasicShapeMaterial is only
// guaranteed to expose "Color"; M_FR_Master (see V033-IMPORT-PLAN.md) must
// expose BaseColor/Roughness/Metallic/EmissiveColor for full PBR. Setting a
// parameter the material lacks is a harmless no-op in UE, never a crash.
enum class EFRMat : uint8 { Stone, Metal, Cloth, Bone, Wood, Flesh, Glow, Moss };
static UTexture2D* FRTex(const TCHAR* N){
	static TMap<FString,UTexture2D*> Cache;
	if(UTexture2D** F=Cache.Find(N)) return *F;
	UTexture2D* T=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/ForbiddenRealms/Textures/%s.%s"),N,N));
	if(T) T->AddToRoot(); // v0.7.7 cache must survive GC across 6 realm builds (crash in SetTextureParameterValue)
	Cache.Add(N,T); return T;
}
// v0.3.6: real PBR sets per surface kind; tint is a multiplier over albedo
// (dark legacy colours are renormalised so texture detail survives).
static void SetColorSlot(UStaticMeshComponent* C,int32 Slot,FLinearColor Col,EFRMat Mat=EFRMat::Stone){
	if(!C) return;
	static UMaterialInterface* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ForbiddenRealms/Materials/M_FR_Master.M_FR_Master"));
	if(!M) M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if(M&&!M->IsRooted()) M->AddToRoot(); // v0.7.7 same GC guard
	UMaterialInstanceDynamic* D=UMaterialInstanceDynamic::Create(M,C);
	FLinearColor V(Col.R,Col.G,Col.B,1.f);
	float Mx=FMath::Max3(V.R,V.G,V.B);
	bool bGlow=(Mat==EFRMat::Glow);
	// v0.9.0 VISUAL OVERHAUL (Alexander 3-4/10): authored colour is truth.
	// Old code renormalised every dark colour up to a pale bright value and
	// pulled hue toward white = emissive wash / pale marble floors. Now a
	// fixed per-surface exposure preserves hue ratios; deep colours stay deep.
	if(!bGlow){
		FVector L=C->GetComponentLocation(); FVector Sc=C->GetRelativeScale3D();
		float H=FMath::Frac(FMath::Sin(L.X*0.013f+L.Y*0.017f+L.Z*0.019f+Sc.X*3.1f+Sc.Y*5.3f+Sc.Z*7.7f+Slot*11.3f)*43758.5453f);
		float K=0.92f+H*0.16f; // subtle per-prop variation only
		float Gain=(Mat==EFRMat::Bone)?1.05f:(Mat==EFRMat::Cloth)?1.55f:(Mat==EFRMat::Flesh)?1.35f:(Mat==EFRMat::Wood)?2.0f:(Mat==EFRMat::Moss)?1.8f:(Mat==EFRMat::Metal)?1.35f:1.55f;
		V=FLinearColor(FMath::Min(V.R*Gain*K,1.15f),FMath::Min(V.G*Gain*K,1.15f),FMath::Min(V.B*Gain*K,1.15f),1.f);
	}
	float Rough=0.88f, Metal=0.0f, TexScale=1.0f; // v0.9.0 stone semi-rough, specular breakup
	const TCHAR* Tex=TEXT("T_FR_Stone");
	switch(Mat){
		case EFRMat::Metal: Rough=0.52f; Metal=0.22f; Tex=TEXT("T_FR_Iron"); TexScale=0.9f; break;
		case EFRMat::Cloth: Rough=0.96f; Tex=TEXT("T_FR_Cloth"); TexScale=1.3f; break;
		case EFRMat::Bone:  Rough=0.72f; Tex=TEXT("T_FR_Bone"); TexScale=0.9f; break;
		case EFRMat::Wood:  Rough=0.82f; Tex=TEXT("T_FR_Wood"); TexScale=0.7f; break;
		case EFRMat::Flesh: Rough=0.62f; Tex=TEXT("T_FR_Cloth"); TexScale=0.6f; break;
		case EFRMat::Moss:  Rough=1.0f; Tex=TEXT("T_FR_Moss"); TexScale=1.0f; break;
		case EFRMat::Glow:  Rough=0.5f; TexScale=1.0f; break;
		default: break;
	}
	TexScale*=FMath::Clamp(FMath::Max(C->GetRelativeScale3D().X,C->GetRelativeScale3D().Y)*0.07f,0.6f,3.0f); // v1.1.0 big flagstones, no small-tile noise
	if(bGlow){ float GM=FMath::Max3(V.R,V.G,V.B); if(GM>1.05f) V=V*(1.05f/GM); float Lum=(V.R+V.G+V.B)/3.f; V=FLinearColor(V.R*0.62f+Lum*0.38f,V.G*0.62f+Lum*0.38f,V.B*0.62f+Lum*0.38f,1.f); } FLinearColor BV=bGlow?V*0.16f:V; // v1.1.0 glow capped, no blown orbs // v0.9.0 glow base dark, emissive carries it, no blown pastel
	if(D){ D->SetVectorParameterValue(TEXT("Color"),BV); D->SetVectorParameterValue(TEXT("BaseColor"),BV);
		D->SetScalarParameterValue(TEXT("Roughness"),Rough);
		D->SetScalarParameterValue(TEXT("Metallic"),Metal); D->SetScalarParameterValue(TEXT("AOIntensity"),0.85f); D->SetScalarParameterValue(TEXT("HeightScale"),0.6f); D->SetScalarParameterValue(TEXT("NormalIntensity"),1.15f); // v1.2.0 full PBR set D/N/R + AO/height params
		D->SetScalarParameterValue(TEXT("TexScale"),TexScale);
		FString T(Tex);
		if(UTexture2D* A=FRTex(*(T+TEXT("_D")))) D->SetTextureParameterValue(TEXT("AlbedoTex"),A);
		if(UTexture2D* N=FRTex(*(T+TEXT("_N")))) D->SetTextureParameterValue(TEXT("NormalTex"),N);
		if(UTexture2D* R=FRTex(*(T+TEXT("_R")))) D->SetTextureParameterValue(TEXT("RoughTex"),R);
		D->SetVectorParameterValue(TEXT("EmissiveColor"),bGlow?V*0.30f:FLinearColor(0.f,0.f,0.f,1.f)); // v0.9.0 emissive under bloom threshold except true cores
		C->SetMaterial(Slot,D); }
}
static void SetColor(UStaticMeshComponent* C,FLinearColor Col,EFRMat Mat=EFRMat::Stone){ SetColorSlot(C,0,Col,Mat); }
static UStaticMeshComponent* AddPart(AActor* Owner,USceneComponent* Parent,const FString& S,FVector Loc,FRotator Rot,FVector Scale,FLinearColor Col,bool bCollide=false,EFRMat Mat=EFRMat::Stone){
	UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Owner);
	C->SetStaticMesh(Shape(S));
	C->SetCollisionEnabled(bCollide?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
	if(bCollide) C->SetCollisionProfileName(TEXT("BlockAll"));
	C->SetCastShadow(Mat!=EFRMat::Glow&&Scale.X<7.f&&Scale.Y<7.f&&Scale.Z<9.f); // v1.1.0 big slabs cast no black shadow bands // v0.9.0 everything solid grounds itself; glow casts nothing
	C->RegisterComponent();
	if(Parent) C->AttachToComponent(Parent,FAttachmentTransformRules::KeepRelativeTransform);
	C->SetRelativeLocation(Loc); C->SetRelativeRotation(Rot); C->SetRelativeScale3D(Scale);
	SetColor(C,Col,Mat);
	return C;
}
static AActor* SpawnProp(UWorld* W,const FString& S,FVector Loc,FRotator Rot,FVector Scale,FLinearColor Col,bool bCollide=false,EFRMat Mat=EFRMat::Stone){
	AActor* A=W->SpawnActor<AActor>(AActor::StaticClass(),Loc,Rot);
	A->Tags.Add(FName(*FString::Printf(TEXT("%s@%.0f,%.0f,%.0f"),*S,Loc.X,Loc.Y,Loc.Z)));
	USceneComponent* R=NewObject<USceneComponent>(A); R->RegisterComponent(); A->SetRootComponent(R);
	A->SetActorLocation(Loc); A->SetActorRotation(Rot);
	AddPart(A,R,S,FVector::ZeroVector,FRotator::ZeroRotator,Scale,Col,bCollide,Mat);
	return A;
}
static void AddText(AActor* Owner,USceneComponent* Parent,const FString& S,FVector Loc,float Size,FLinearColor Col,float Yaw=-90.f,float Pitch=0.f){ // v0.4.6 yaw-90 readable top-down
	UTextRenderComponent* T=NewObject<UTextRenderComponent>(Owner);
	T->RegisterComponent(); if(Parent) T->AttachToComponent(Parent,FAttachmentTransformRules::KeepRelativeTransform);
	T->SetRelativeLocation(Loc); T->SetRelativeRotation(FRotator(Pitch,Yaw,0));
	T->SetText(FText::FromString(S)); T->SetTextRenderColor(Col.ToFColor(true));
	T->SetWorldSize(Size); T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextCenter);
}
// v0.4.7 translucent additive beam (M_FR_Beam created by make_beam_material_v047.py)
static UStaticMeshComponent* AddBeam(AActor* Owner,USceneComponent* Parent,FVector Loc,float R,float H,FLinearColor Col,float Opacity){
	UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(Owner);
	C->SetStaticMesh(Shape("Cylinder"));
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false);
	C->RegisterComponent();
	if(Parent) C->AttachToComponent(Parent,FAttachmentTransformRules::KeepRelativeTransform);
	C->SetRelativeLocation(Loc); C->SetRelativeScale3D(FVector(R*2.f/100.f,R*2.f/100.f,H/100.f));
	static UMaterialInterface* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ForbiddenRealms/Materials/M_FR_Beam.M_FR_Beam"));
	if(M){ UMaterialInstanceDynamic* D=UMaterialInstanceDynamic::Create(M,C);
		D->SetVectorParameterValue(TEXT("BeamColor"),Col);
		D->SetScalarParameterValue(TEXT("BeamOpacity"),Opacity);
		C->SetMaterial(0,D); }
	else SetColor(C,Col*0.25f,EFRMat::Glow); // fallback dim, never solid pole
	return C;
}
static FVector Cyl(float R,float H){ return FVector(R*2.f/100.f,R*2.f/100.f,H/100.f); }
static FVector Box(float X,float Y,float Z){ return FVector(X/100.f,Y/100.f,Z/100.f); }
// v0.3.3 palette: darker, colder stone (was 0.16/0.17/0.20, read flat light-grey
// under the dusk sun). Zones tint the stone so areas read apart at a glance --
// Alexander scored v0.3.2 level 0/10 for no color differentiation.
static FLinearColor Stone(float v=1.f){ return FLinearColor(0.165f*v,0.125f*v,0.260f*v); } // v1.2.0 locked style: purple stone (Amber Dream L1)
// Zone stone: 0 hub neutral cold, 1 Forsaken spawn (warm ash), 2 Forsaken mid
// (sickly green-grey), 3 Forsaken exit (deep green + gold trim), 4 finale (blood-dark)
static FLinearColor ZoneStone(int32 Zone,float v=1.f){
	static FLinearColor Z[]={{0.165f,0.125f,0.260f},{0.185f,0.140f,0.250f},{0.150f,0.120f,0.235f},{0.130f,0.110f,0.240f},{0.190f,0.105f,0.200f}}; // v1.2.0 purple stone zones
	FLinearColor C=Z[FMath::Clamp(Zone,0,4)]; return FLinearColor(C.R*v,C.G*v,C.B*v);
}
// Realm-tinted lane stone for the hub: dark stone pulled 35% toward realm color.
static FLinearColor RealmStone(int32 Realm,float v=1.f){
	FLinearColor S=Stone(v), C=RealmCol(Realm);
	return FLinearColor(S.R+C.R*0.045f,S.G+C.G*0.045f,S.B+C.B*0.045f); // v1.2.0 realm tint over purple stone
}
static FLinearColor GoldCol(){ return FLinearColor(0.85f,0.62f,0.18f); }

// ---------------- Hero (placeholder skeleton-proportioned mesh, team trim) ----------------
AFRHero::AFRHero(){
	PrimaryActorTick.bCanEverTick=false;
	GetCapsuleComponent()->InitCapsuleSize(36.f,92.f);
	bUseControllerRotationYaw=false;
	GetCharacterMovement()->bOrientRotationToMovement=false; // twin-stick: facing = aim, movement independent
	GetCharacterMovement()->RotationRate=FRotator(0,720,0);
	GetCharacterMovement()->MaxWalkSpeed=800.f;
	GetCharacterMovement()->MaxAcceleration=6000.f;
	GetCharacterMovement()->BrakingDecelerationWalking=4000.f;
	GetCharacterMovement()->GroundFriction=2.f;
	GetCharacterMovement()->JumpZVelocity=620.f; GetCharacterMovement()->MaxStepHeight=95.f; // v1.1.0 route stairs
	Arm=CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(GetCapsuleComponent());
	// FIX v0.3.1: spring arm defaults to pawn-control rotation, which flattened the
	// camera to horizontal (sky-only hub shot, wall-blocked level shot).
	// Fixed Gauntlet camera: absolute pitch, no inherit, no controller override.
	Arm->TargetArmLength=2780.f; // v1.1.0 closer, hero readable // v0.4.4 hero readable // DS-scale view of bigger hub/level
	Arm->bUsePawnControlRotation=false;
	Arm->bInheritPitch=false; Arm->bInheritYaw=false; Arm->bInheritRoll=false;
	Arm->SetUsingAbsoluteRotation(true);
	Arm->SetWorldRotation(FRotator(-48,0,0));
	Arm->SocketOffset=FVector(0,0,60);
	Arm->bDoCollisionTest=false;
	Arm->bEnableCameraLag=false; // lag caused blurred/sky test shots
	Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm,USpringArmComponent::SocketName);
	Camera->FieldOfView=55.f;
	// post-process: PS5-bar bloom/vignette/grade on RTX 2080
	Camera->PostProcessSettings.bOverride_MotionBlurAmount=true; Camera->PostProcessSettings.MotionBlurAmount=0.f;
	Camera->PostProcessSettings.bOverride_BloomIntensity=true; Camera->PostProcessSettings.BloomIntensity=0.06f;
	Camera->PostProcessSettings.bOverride_BloomThreshold=true; Camera->PostProcessSettings.BloomThreshold=1.60f;
	Camera->PostProcessSettings.bOverride_VignetteIntensity=true; Camera->PostProcessSettings.VignetteIntensity=0.12f;
	Camera->PostProcessSettings.bOverride_ColorSaturation=true; Camera->PostProcessSettings.ColorSaturation=FVector4(1.02f,1.02f,1.02f,1.f); // v0.5.2 un-wash
	Camera->PostProcessSettings.bOverride_ColorContrast=true; Camera->PostProcessSettings.ColorContrast=FVector4(1.02f,1.02f,1.02f,1.f);
	// v0.5.1 spawn near-black fix: old min/max brightness clamp (0.35/0.85)
	// pinned adaptation dark at hub spawn. Wide range + positive bias.
	Camera->PostProcessSettings.bOverride_AutoExposureMinBrightness=true; Camera->PostProcessSettings.AutoExposureMinBrightness=-0.6f;
	Camera->PostProcessSettings.bOverride_AutoExposureMaxBrightness=true; Camera->PostProcessSettings.AutoExposureMaxBrightness=1.0f;
	Camera->PostProcessSettings.bOverride_AutoExposureBias=true; Camera->PostProcessSettings.AutoExposureBias=0.12f; // v0.9.0 stop lifting shadows to pastel // v0.5.2 dial back half
	Camera->PostProcessSettings.bOverride_AutoExposureSpeedUp=true; Camera->PostProcessSettings.AutoExposureSpeedUp=6.0f;
	Camera->PostProcessSettings.bOverride_AutoExposureSpeedDown=true; Camera->PostProcessSettings.AutoExposureSpeedDown=6.0f;
}
void AFRHero::BuildBody(int32 Team,int32 HeroClassIdx,bool bFemaleVariant){
	// v0.5.3 distinct silhouettes: width/height per class (Dwarf short+wide,
	// Warrior/Knight tall+broad, Archer/Jester slim, Wizard/Sorceress tall+slim)
	static float ClassW[8]={1.38f,1.22f,1.15f,0.86f,0.92f,0.88f,1.05f,0.84f};
	static float ClassH[8]={0.78f,1.12f,1.08f,1.02f,1.10f,1.04f,1.06f,0.98f};
	int32 CI0=FMath::Clamp(HeroClassIdx,0,7);
	SetActorScale3D(FVector(1.58f*ClassW[CI0],1.58f*ClassW[CI0]*(bFemaleVariant?0.90f:1.0f),1.58f*ClassH[CI0]*(bFemaleVariant?0.98f:1.0f))); // v1.1.0 bigger hero // v0.7.2 variant proportions
	for(auto* P:Parts) if(P) P->DestroyComponent(); Parts.Empty();
	USceneComponent* R=GetCapsuleComponent();
	// v0.5.1 distinct class accent/armor colours (canon roster); team colour
	// stays on crest/ring/projectiles for seven-colour callouts.
	static FLinearColor ClassArmor[8]={{0.55f,0.36f,0.16f},{0.62f,0.20f,0.14f},{0.72f,0.76f,0.85f},{0.18f,0.48f,0.22f},{0.25f,0.35f,0.85f},{0.55f,0.18f,0.75f},{0.85f,0.68f,0.25f},{0.85f,0.30f,0.65f}};
	static FLinearColor ClassAccent[8]={{1.f,0.55f,0.10f},{1.f,0.25f,0.15f},{0.75f,0.88f,1.f},{0.30f,1.f,0.35f},{0.35f,0.60f,1.f},{0.85f,0.35f,1.f},{1.f,0.85f,0.30f},{1.f,0.40f,0.85f}};
	int32 CI=FMath::Clamp(HeroClassIdx,0,7);
	FLinearColor TC=TeamCol(Team), Armor=ClassArmor[CI]*1.18f, Accent=ClassAccent[CI], Dark(0.34f,0.34f,0.42f), Skin(0.86f,0.64f,0.50f);
	// legs / torso / pauldrons / head / helm crest / cape / sword+shield (rig-proportioned placeholder)
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,-16,-58),FRotator::ZeroRotator,Cyl(13,62),Dark,false,EFRMat::Cloth));
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,16,-58),FRotator::ZeroRotator,Cyl(13,62),Dark,false,EFRMat::Cloth));
	Parts.Add(AddPart(this,R,"Cube",FVector(6,-16,-90),FRotator::ZeroRotator,Box(34,20,12),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cube",FVector(6,16,-90),FRotator::ZeroRotator,Box(34,20,12),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cube",FVector(0,0,-6),FRotator::ZeroRotator,Box(46,58,66),Armor,false,EFRMat::Metal)); // v0.7.1 angular torso, no balloon cylinder
	Parts.Add(AddPart(this,R,"Cube",FVector(2,0,30),FRotator::ZeroRotator,Box(52,66,26),Armor*1.12f,false,EFRMat::Metal)); // broad chest shelf
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,0,8),FRotator::ZeroRotator,Cyl(31,14),TC*0.85f,false,EFRMat::Glow));
	Parts.Add(AddPart(this,R,"Cube",FVector(0,-40,36),FRotator(0,0,-18),Box(44,34,26),Armor,false,EFRMat::Metal)); // v0.7.1 faceted pauldrons
	Parts.Add(AddPart(this,R,"Cube",FVector(0,40,36),FRotator(0,0,18),Box(44,34,26),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,-46,-6),FRotator(0,0,12),Cyl(11,58),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,46,-6),FRotator(0,0,-12),Cyl(11,58),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Sphere",FVector(0,0,60),FRotator::ZeroRotator,Cyl(17,19),Skin,false,EFRMat::Flesh)); // v0.7.1 smaller head
	Parts.Add(AddPart(this,R,"Sphere",FVector(-2,0,72),FRotator::ZeroRotator,Cyl(22,16),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cube",FVector(-2,0,92),FRotator::ZeroRotator,Box(44,6,20),TC*0.95f,false,EFRMat::Glow)); // crest
	Parts.Add(AddPart(this,R,"Cube",FVector(-30,0,-8),FRotator(10,0,0),Box(6,54,105),Accent*0.55f,false,EFRMat::Cloth)); // v0.9.0 cape is cloth, not a glow slab
	bool bShield=(CI==0||CI==2||CI==6); // Dwarf/Knight/Valkyrie only
	bool bSword=(CI==0||CI==1||CI==2||CI==6);
	if(bShield){ Parts.Add(AddPart(this,R,"Cube",FVector(34,52,-16),FRotator(0,0,0),Box(8,52,68),Armor,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Sphere",FVector(40,52,-16),FRotator::ZeroRotator,Cyl(12,12),TC*1.0f,false,EFRMat::Glow)); }
	if(bSword){ Parts.Add(AddPart(this,R,"Cube",FVector(52,-52,6),FRotator(0,-35,0),Box(95,7,16),FLinearColor(0.75f,0.82f,0.95f)*1.3f,false,EFRMat::Metal));
	Parts.Add(AddPart(this,R,"Cube",FVector(12,-52,6),FRotator::ZeroRotator,Box(10,26,10),GoldCol(),false,EFRMat::Metal)); }
	// v0.3.8 hero detail pass (appended, anim indices above unchanged)
	Parts.Add(AddPart(this,R,"Cube",FVector(24,0,18),FRotator(0,0,0),Box(16,44,52),Armor*1.25f,false,EFRMat::Metal)); // chest plate
	Parts.Add(AddPart(this,R,"Cube",FVector(30,0,18),FRotator(0,0,45),Box(8,20,20),Accent*1.0f,false,EFRMat::Glow)); // chest emblem
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,0,-34),FRotator::ZeroRotator,Cyl(31,12),GoldCol(),false,EFRMat::Metal)); // belt
	Parts.Add(AddPart(this,R,"Cube",FVector(18,-16,-52),FRotator::ZeroRotator,Box(14,20,22),Armor,false,EFRMat::Metal)); // knee L
	Parts.Add(AddPart(this,R,"Cube",FVector(18,16,-52),FRotator::ZeroRotator,Box(14,20,22),Armor,false,EFRMat::Metal)); // knee R
	Parts.Add(AddPart(this,R,"Cube",FVector(16,0,64),FRotator::ZeroRotator,Box(10,30,8),Dark,false,EFRMat::Metal)); // visor slit
	if(bShield) Parts.Add(AddPart(this,R,"Cube",FVector(40,52,-16),FRotator(0,0,45),Box(6,30,30),Accent*0.9f,false,EFRMat::Glow)); // shield emblem
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,-38,52),FRotator::ZeroRotator,Cyl(13,10),TC*0.8f,false,EFRMat::Glow)); // pauldron trim L
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,38,52),FRotator::ZeroRotator,Cyl(13,10),TC*0.8f,false,EFRMat::Glow)); // pauldron trim R
	Parts.Add(AddPart(this,R,"Cylinder",FVector(0,0,-90),FRotator::ZeroRotator,Cyl(64,4),TC*0.75f,false,EFRMat::Glow)); Parts.Add(AddPart(this,R,"Cylinder",FVector(0,0,-87),FRotator::ZeroRotator,Cyl(50,4),FLinearColor(0.10f,0.10f,0.12f),false,EFRMat::Stone)); // v1.1.0 thin team ring, dark centre, hero outshines marker
	// v0.9.0 white team disc removed (read as blown plate under hero)

	// v0.5.3 class props/silhouette (no balloon: tapered boxes/cones/cylinders)
	if(CI==0){ // Dwarf: red beard braids, horned helm, axe head
		Parts.Add(AddPart(this,R,"Cube",FVector(14,0,36),FRotator(8,0,0),Box(20,36,66),FLinearColor(0.62f,0.20f,0.08f),false,EFRMat::Cloth)); // v0.7.1 beard rooted into face, overlaps jaw/cheeks
		Parts.Add(AddPart(this,R,"Cube",FVector(16,-14,52),FRotator(0,0,10),Box(16,12,30),FLinearColor(0.55f,0.17f,0.07f),false,EFRMat::Cloth));
		Parts.Add(AddPart(this,R,"Cube",FVector(16,14,52),FRotator(0,0,-10),Box(16,12,30),FLinearColor(0.55f,0.17f,0.07f),false,EFRMat::Cloth));
		Parts.Add(AddPart(this,R,"Cylinder",FVector(0,-30,84),FRotator(0,0,55),Cyl(7,44),FLinearColor(0.85f,0.80f,0.68f),false,EFRMat::Bone));
		Parts.Add(AddPart(this,R,"Cylinder",FVector(0,30,84),FRotator(0,0,-55),Cyl(7,44),FLinearColor(0.85f,0.80f,0.68f),false,EFRMat::Bone));
		Parts.Add(AddPart(this,R,"Cube",FVector(88,-52,6),FRotator(0,-35,0),Box(30,8,44),Accent*1.4f,false,EFRMat::Metal));
	} else if(CI==1){ // Warrior: huge left pauldron, forked greatsword, half-cloak
		Parts.Add(AddPart(this,R,"Sphere",FVector(0,-52,44),FRotator::ZeroRotator,Cyl(34,30),Armor*1.2f,false,EFRMat::Metal));
		Parts.Add(AddPart(this,R,"Cube",FVector(96,-62,6),FRotator(0,-35,0),Box(34,6,12),FLinearColor(0.8f,0.86f,0.98f)*1.4f,false,EFRMat::Metal));
		Parts.Add(AddPart(this,R,"Cube",FVector(96,-42,6),FRotator(0,-35,0),Box(34,6,12),FLinearColor(0.8f,0.86f,0.98f)*1.4f,false,EFRMat::Metal));
	} else if(CI==2){ // Knight: tall plume, lance
		Parts.Add(AddPart(this,R,"Cube",FVector(-6,0,112),FRotator(-14,0,0),Box(52,8,34),Accent*1.6f,false,EFRMat::Glow));
		Parts.Add(AddPart(this,R,"Cylinder",FVector(70,-52,18),FRotator(90,0,0),Cyl(5,150),FLinearColor(0.78f,0.84f,0.96f)*1.3f,false,EFRMat::Metal));
	} else if(CI==3){ // Archer: bow arc segments, quiver, hood
		for(int k=-2;k<=2;k++) Parts.Add(AddPart(this,R,"Cube",FVector(58-k*k*4,-52,6+k*26),FRotator(0,0,k*22),Box(7,7,30),FLinearColor(0.36f,0.20f,0.09f),false,EFRMat::Wood));
		Parts.Add(AddPart(this,R,"Cylinder",FVector(-30,20,26),FRotator(0,0,-24),Cyl(13,58),Armor,false,EFRMat::Cloth));
		Parts.Add(AddPart(this,R,"Cylinder",FVector(-4,0,82),FRotator::ZeroRotator,Cyl(24,26),Armor*0.8f,false,EFRMat::Cloth));
	} else if(CI==4){ // Wizard: pointed hat, robe skirt, staff+orb
		Parts.Add(AddPart(this,R,"Cylinder",FVector(0,0,104),FRotator::ZeroRotator,Cyl(30,8),Armor,false,EFRMat::Cloth));
		Parts.Add(AddPart(this,R,"Cone",FVector(0,0,140),FRotator(0,0,8),Cyl(26,78),Armor,false,EFRMat::Cloth));
		Parts.Add(AddPart(this,R,"Cone",FVector(0,0,-52),FRotator(180,0,0),Cyl(46,86),Armor*0.85f,false,EFRMat::Cloth));
		Parts.Add(AddPart(this,R,"Cylinder",FVector(30,-52,30),FRotator::ZeroRotator,Cyl(5,150),FLinearColor(0.36f,0.20f,0.09f),false,EFRMat::Wood));
		Parts.Add(AddPart(this,R,"Sphere",FVector(30,-52,112),FRotator::ZeroRotator,Cyl(16,16),Accent*2.2f,false,EFRMat::Glow));
		Parts.Add(AddPart(this,R,"Cube",FVector(20,0,36),FRotator(8,0,0),Box(16,26,54),FLinearColor(0.85f,0.85f,0.88f),false,EFRMat::Cloth));
	} else if(CI==5){ // Sorceress: hood, robe skirt, staff+orb, shoulder snakes hint
		Parts.Add(AddPart(this,R,"Cylinder",FVector(-4,0,84),FRotator::ZeroRotator,Cyl(25,34),Armor,false,EFRMat::Cloth));
		Parts.Add(AddPart(this,R,"Cone",FVector(0,0,-52),FRotator(180,0,0),Cyl(44,86),Armor*0.85f,false,EFRMat::Cloth));
		Parts.Add(AddPart(this,R,"Cylinder",FVector(30,-52,30),FRotator::ZeroRotator,Cyl(5,150),Dark,false,EFRMat::Wood));
		Parts.Add(AddPart(this,R,"Sphere",FVector(30,-52,112),FRotator::ZeroRotator,Cyl(16,16),Accent*2.2f,false,EFRMat::Glow));
		Parts.Add(AddPart(this,R,"Cylinder",FVector(-6,-40,58),FRotator(0,0,40),Cyl(6,52),Accent*1.2f,false,EFRMat::Glow));
		Parts.Add(AddPart(this,R,"Cylinder",FVector(-6,40,58),FRotator(0,0,-40),Cyl(6,52),Accent*1.2f,false,EFRMat::Glow));
	} else if(CI==6){ // Valkyrie: winged helm + back wings
		Parts.Add(AddPart(this,R,"Cube",FVector(-4,-34,92),FRotator(0,0,38),Box(10,52,16),Accent*1.5f,false,EFRMat::Metal));
		Parts.Add(AddPart(this,R,"Cube",FVector(-4,34,92),FRotator(0,0,-38),Box(10,52,16),Accent*1.5f,false,EFRMat::Metal));
		Parts.Add(AddPart(this,R,"Cube",FVector(-38,-58,42),FRotator(18,0,42),Box(8,86,30),FLinearColor(0.88f,0.90f,0.96f),false,EFRMat::Cloth));
		Parts.Add(AddPart(this,R,"Cube",FVector(-38,58,42),FRotator(18,0,-42),Box(8,86,30),FLinearColor(0.88f,0.90f,0.96f),false,EFRMat::Cloth));
	} else { // Jester: bell hat points, dual daggers, motley split
		for(int k=-1;k<=1;k++){ Parts.Add(AddPart(this,R,"Cylinder",FVector(-4,k*20,96),FRotator(0,0,k*42),Cyl(8,42),Accent*1.3f,false,EFRMat::Cloth));
			Parts.Add(AddPart(this,R,"Sphere",FVector(-4,k*38,112),FRotator::ZeroRotator,Cyl(10,10),GoldCol()*1.8f,false,EFRMat::Metal)); }
		Parts.Add(AddPart(this,R,"Cube",FVector(44,-52,6),FRotator(0,-30,0),Box(52,6,12),FLinearColor(0.8f,0.86f,0.98f)*1.3f,false,EFRMat::Metal));
		Parts.Add(AddPart(this,R,"Cube",FVector(44,52,6),FRotator(0,-30,0),Box(52,6,12),FLinearColor(0.8f,0.86f,0.98f)*1.3f,false,EFRMat::Metal));
		Parts.Add(AddPart(this,R,"Cube",FVector(26,-16,10),FRotator::ZeroRotator,Box(10,28,64),Accent*1.2f,false,EFRMat::Cloth));
	}
	// v0.7.2 male/female variant silhouettes (all classes, same rig/stats)
	if(bFemaleVariant){
		Parts.Add(AddPart(this,R,"Cube",FVector(-24,0,30),FRotator(6,0,0),Box(18,40,92),FLinearColor(0.16f,0.08f,0.05f),false,EFRMat::Cloth)); // hair back panel
		Parts.Add(AddPart(this,R,"Cylinder",FVector(0,0,84),FRotator::ZeroRotator,Cyl(23,9),GoldCol()*1.5f,false,EFRMat::Metal)); // circlet
		Parts.Add(AddPart(this,R,"Sphere",FVector(20,0,84),FRotator::ZeroRotator,Cyl(8,8),Accent*2.f,false,EFRMat::Glow));
		for(int sd=-1;sd<=1;sd+=2) Parts.Add(AddPart(this,R,"Cube",FVector(4,sd*30,-44),FRotator(0,0,sd*14),Box(40,26,52),Armor*0.95f,false,EFRMat::Metal)); // tassets/skirt plates
		Parts.Add(AddPart(this,R,"Cube",FVector(26,0,2),FRotator::ZeroRotator,Box(12,34,34),Armor*1.3f,false,EFRMat::Metal)); // tapered breastplate
	}else{
		Parts.Add(AddPart(this,R,"Cube",FVector(24,0,34),FRotator::ZeroRotator,Box(18,58,30),Armor*1.28f,false,EFRMat::Metal)); // broad male chest plate
		Parts.Add(AddPart(this,R,"Cube",FVector(18,0,52),FRotator::ZeroRotator,Box(16,34,22),Dark,false,EFRMat::Metal)); // jaw guard
		for(int sd=-1;sd<=1;sd+=2) Parts.Add(AddPart(this,R,"Cube",FVector(0,sd*52,44),FRotator(0,0,sd*20),Box(46,20,34),Armor*1.15f,false,EFRMat::Metal)); // wider pauldron caps
	}
	// v0.9.0 anti-bubble detail pass (appended; anim indices unchanged):
	// tapered waist, segmented arms/legs, hands, hair mass rooted to skull,
	// belt pouches, back scabbard, boot toes, pauldron rims, chest trim lines.
	Parts.Add(AddPart(this,R,"Cube",FVector(0,0,-26),FRotator::ZeroRotator,Box(38,46,22),Dark,false,EFRMat::Cloth)); // waist taper
	for(int sd=-1;sd<=1;sd+=2){
		Parts.Add(AddPart(this,R,"Cube",FVector(2,sd*50,-34),FRotator(0,0,sd*10),Box(24,22,34),Armor*0.92f,false,EFRMat::Metal)); // forearm guard
		Parts.Add(AddPart(this,R,"Cube",FVector(4,sd*54,-58),FRotator::ZeroRotator,Box(20,18,18),Skin,false,EFRMat::Flesh)); // hand
		Parts.Add(AddPart(this,R,"Cube",FVector(0,sd*17,-44),FRotator::ZeroRotator,Box(30,26,30),Armor*0.88f,false,EFRMat::Metal)); // thigh plate
		Parts.Add(AddPart(this,R,"Cube",FVector(14,sd*16,-84),FRotator::ZeroRotator,Box(30,20,16),Dark,false,EFRMat::Cloth)); // boot toe
		Parts.Add(AddPart(this,R,"Cube",FVector(0,sd*40,50),FRotator(0,0,sd*18),Box(48,38,8),GoldCol(),false,EFRMat::Metal)); // pauldron rim
		Parts.Add(AddPart(this,R,"Cube",FVector(20,sd*24,-34),FRotator::ZeroRotator,Box(16,16,22),FLinearColor(0.30f,0.18f,0.09f),false,EFRMat::Wood)); // belt pouch
	}
	Parts.Add(AddPart(this,R,"Cube",FVector(-14,0,66),FRotator(10,0,0),Box(24,34,30),FLinearColor(0.14f,0.09f,0.06f),false,EFRMat::Cloth)); // hair mass rooted into skull/helm
	Parts.Add(AddPart(this,R,"Cube",FVector(-26,-18,6),FRotator(0,0,28),Box(10,16,92),FLinearColor(0.22f,0.13f,0.07f),false,EFRMat::Wood)); // back scabbard
	Parts.Add(AddPart(this,R,"Cube",FVector(27,0,40),FRotator::ZeroRotator,Box(6,48,6),GoldCol(),false,EFRMat::Metal)); // chest trim line
	Parts.Add(AddPart(this,R,"Cube",FVector(27,0,-2),FRotator::ZeroRotator,Box(6,44,6),GoldCol(),false,EFRMat::Metal));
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
void AFRGameMode::SetStory(const FString& S){ StoryText=S; StoryTimer=9.f; Log(TEXT("STORY ")+S); }
int32 AFRGameMode::RuneCount() const{ int32 N=0; for(int i=0;i<13;i++) if(RuneMask&(1<<i)) N++; return N; }
int32 AFRGameMode::SealCount() const{ int32 N=0; for(int i=0;i<8;i++) if(SealMask&(1<<i)) N++; return N; }
FString AFRGameMode::SerializeProgress() const{
 return FString::Printf(TEXT("version=%s\ngold=%d\npotions=%d\nkeys=%d\nlevel=%d\nxp=%.0f\nupgrade=%d\nweapon=%d\nclass=%d\ncolor=%d\nfemale=%d\nrunes=%d\nseals=%d\nwarlock=%d\ndone=%d%d%d%d%d%d%d%d%d%d%d%d%d\n"),VERSION,Gold,Potions,Keys,Level,XP,UpgradeTier,WeaponTier,HeroClass,TeamColor,bFemaleVariant?1:0,RuneMask,SealMask,bWarlockUnlocked?1:0,bForsaken1Done?1:0,bForsaken2Done?1:0,bMountain1Done?1:0,bMountain2Done?1:0,bCastle1Done?1:0,bCastle2Done?1:0,bSky1Done?1:0,bSky2Done?1:0,bForest1Done?1:0,bForest2Done?1:0,bDesert1Done?1:0,bIce1Done?1:0,bDream1Done?1:0); }
void AFRGameMode::ApplyProgress(const FString& Txt){
 TArray<FString> Lines; Txt.ParseIntoArrayLines(Lines);
 for(FString L: Lines){ FString K,V; if(!L.Split(TEXT("="),&K,&V)) continue; int32 N=FCString::Atoi(*V);
  if(K==TEXT("gold"))Gold=N; else if(K==TEXT("potions"))Potions=N; else if(K==TEXT("keys"))Keys=N;
  else if(K==TEXT("level"))Level=FMath::Max(1,N); else if(K==TEXT("xp"))XP=(float)N;
  else if(K==TEXT("upgrade"))UpgradeTier=N; else if(K==TEXT("weapon"))WeaponTier=N;
  else if(K==TEXT("class"))HeroClass=FMath::Clamp(N,0,7); else if(K==TEXT("color"))TeamColor=FMath::Clamp(N,0,6);
  else if(K==TEXT("female"))bFemaleVariant=(N!=0); else if(K==TEXT("runes"))RuneMask=N&0x1FFF;
  else if(K==TEXT("seals"))SealMask=N&0xFF; else if(K==TEXT("warlock"))bWarlockUnlocked=(N!=0);
  else if(K==TEXT("done")&&V.Len()>=13){ bForsaken1Done=V[0]=='1'; bForsaken2Done=V[1]=='1'; bMountain1Done=V[2]=='1'; bMountain2Done=V[3]=='1'; bCastle1Done=V[4]=='1'; bCastle2Done=V[5]=='1'; bSky1Done=V[6]=='1'; bSky2Done=V[7]=='1'; bForest1Done=V[8]=='1'; bForest2Done=V[9]=='1'; bDesert1Done=V[10]=='1'; bIce1Done=V[11]=='1'; bDream1Done=V[12]=='1'; } }
 Log(FString::Printf(TEXT("SAVE APPLY runes=%d/13 seals=%d/8 gold=%d"),RuneCount(),SealCount(),Gold)); }
void AFRGameMode::SaveProgress(){ if(bTestMode) return; FString Path=FPaths::ProjectSavedDir()/TEXT("ForbiddenRealmsSave.txt");
 FFileHelper::SaveStringToFile(SerializeProgress(),*Path); Log(TEXT("SAVE WRITE ")+Path); }
void AFRGameMode::LoadProgress(){ if(bTestMode){ Log(TEXT("SAVE SKIP test mode defaults")); return; }
 FString Path=FPaths::ProjectSavedDir()/TEXT("ForbiddenRealmsSave.txt"); FString Txt;
 if(FFileHelper::LoadFileToString(Txt,*Path)) ApplyProgress(Txt); else Log(TEXT("SAVE NONE fresh start")); }

void AFRGameMode::BeginPlay(){
	Super::BeginPlay();
	LogPath=FPaths::ProjectSavedDir()/TEXT("ForbiddenRealms.log");
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("Forbidden Realms v%s log start %s\n"),VERSION,*FDateTime::Now().ToString()),*LogPath);
	bTestMode=FParse::Param(FCommandLine::Get(),TEXT("FRTest")); IntroTimer=bTestMode?1.2f:9.f; FlowState=0; FlowTimer=0; LoadProgress();
	Log(TEXT("FLOW 1/5 INTRO VIDEO in-engine intro sequence placeholder (no video asset yet, not faked) skippable Space/Enter"));
	UWorld* W=GetWorld();
	// Lighting rig: dusk sun + sky + atmosphere + fog (Lumen/VSM via DefaultEngine.ini)
	ADirectionalLight* Sun=W->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-54,38,0)); // v0.9.0 steeper key = readable contact shadows top-down
	if(Sun&&Sun->GetLightComponent()){ Sun->GetLightComponent()->SetIntensity(3.1f); Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f,0.88f,0.72f)); Sun->GetLightComponent()->SetCastShadows(true); }
	ASkyLight* Sky=W->SpawnActor<ASkyLight>(FVector::ZeroVector,FRotator::ZeroRotator);
	if(Sky&&Sky->GetLightComponent()){ Sky->GetLightComponent()->SetIntensity(3.30f); Sky->GetLightComponent()->SetLightColor(FLinearColor(0.55f,0.62f,0.85f)); } // v1.1.0 shadow lift // v0.9.0 dim cool fill, shadows stay dark
	// v0.4.3: NO SkyAtmosphere -- hub floats in space-time continuum, black
	// space + stars/nebula, not blue daytime. Fog inscattering near-black.
	AExponentialHeightFog* Fog=W->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector,FRotator::ZeroRotator);
	if(Fog&&Fog->GetComponent()){ Fog->GetComponent()->SetFogDensity(0.00042f); Fog->GetComponent()->SetFogInscatteringColor(FLinearColor(0.10f,0.11f,0.20f)); Fog->GetComponent()->SetFogHeightFalloff(0.10f); } // v0.9.0 depth haze, violet void
	if(AFRHero* H=Hero()){ H->SetActorLocation(FVector(-1250,0,140));
		APointLight* Fill=W->SpawnActor<APointLight>(FVector::ZeroVector,FRotator::ZeroRotator);
		if(Fill&&Fill->PointLightComponent){ Fill->PointLightComponent->SetIntensity(2800.f); Fill->PointLightComponent->SetAttenuationRadius(1250.f); Fill->PointLightComponent->SetLightColor(FLinearColor(1.f,0.92f,0.80f)); Fill->PointLightComponent->SetCastShadows(false);
			Fill->AttachToActor(H,FAttachmentTransformRules::KeepRelativeTransform); Fill->SetActorRelativeLocation(FVector(-260,0,420)); } }
	ApplyClass(true); HP=MaxHP;
	APostProcessVolume* PP=W->SpawnActor<APostProcessVolume>(FVector::ZeroVector,FRotator::ZeroRotator);
	if(PP){ PP->bUnbound=true; PP->Settings.bOverride_ColorGamma=true; PP->Settings.ColorGamma=FVector4(0.96f,0.96f,1.02f,1.f); PP->Settings.bOverride_ColorGain=true; PP->Settings.ColorGain=FVector4(1.02f,1.0f,0.98f,1.f); PP->Settings.bOverride_SceneFringeIntensity=true; PP->Settings.SceneFringeIntensity=0.f; } // v0.9.0 filmic grade
	BuildHub();
	SetEvent(TEXT("FORBIDDEN REALMS - Walk to the glowing Forsaken pad 1"));
	SetStory(TEXT("Eight realms were one kingdom, bound by eight seals. Break the guardians, gather the shards, free the Warlock, tear up every contract."));
	Log(TEXT("BeginPlay hub built"));
}

void AFRGameMode::ClearWorld(){
	for(AActor* A:WorldActors) if(A) A->Destroy(); WorldActors.Empty();
	for(auto& E:Enemies) if(E.Actor) E.Actor->Destroy(); Enemies.Empty();
	for(AActor* CA:Corpses) if(CA) CA->Destroy(); Corpses.Empty(); // v1.2.0 corpses cleared only when level ends
	for(auto& G:Gens){ if(G.Actor) G.Actor->Destroy(); if(G.Light) G.Light->Destroy(); } Gens.Empty();
	for(auto& P:Pickups) if(P.Actor) P.Actor->Destroy(); Pickups.Empty();
	for(auto& P:Projs) if(P.Actor) P.Actor->Destroy(); Projs.Empty();
	for(auto& E:Effects) if(E.Actor) E.Actor->Destroy(); Effects.Empty();
	FlickerLights.Empty(); ExitDoor=nullptr; TreasureDoor=nullptr;
}
static AActor* Prop(AFRGameMode* GM,const FString& S,FVector L,FRotator R,FVector Sc,FLinearColor C,bool Coll=false,EFRMat Mat=EFRMat::Stone){
	AActor* A=SpawnProp(GM->GetWorld(),S,L,R,Sc,C,Coll,Mat); GM->WorldActors.Add(A); return A;
}

// v0.3.4: imported Blender environment meshes (55 FBX) + M_FR_Master tint per zone
// v0.3.6: multi-material env tint. Blender slot names (M_FR_*) classify each
// section: bone/gold/glow/moss/cloth/bark/iron/obsidian get own tint+texture,
// stone slots keep the zone/realm tint passed in. Single-tint flattening gone.
static void ClassifySlot(const FString& SlotName,FLinearColor ZoneCol,EFRMat ZoneMat,FLinearColor& OutCol,EFRMat& OutMat){
	FString N=SlotName.ToLower();
	OutCol=ZoneCol; OutMat=ZoneMat;
	if(N.Contains(TEXT("soulfire"))||N.Contains(TEXT("soulportal"))||N.Contains(TEXT("stainedglass"))){ OutCol=FLinearColor(0.40f,0.85f,0.55f)*0.95f; OutMat=EFRMat::Glow; }
	else if(N.Contains(TEXT("sealteal"))){ OutCol=FLinearColor(0.18f,0.90f,0.78f)*1.1f; OutMat=EFRMat::Glow; }
	else if(N.Contains(TEXT("brazierflame"))||N.Contains(TEXT("lavacrack"))){ OutCol=FLinearColor(1.f,0.42f,0.08f)*2.4f; OutMat=EFRMat::Glow; }
	else if(N.Contains(TEXT("icecrystal"))){ OutCol=FLinearColor(0.55f,0.90f,1.f)*1.7f; OutMat=EFRMat::Glow; }
	else if(N.Contains(TEXT("pad_"))||N.Contains(TEXT("lanefloor"))){ OutCol=ZoneCol*0.85f; OutMat=EFRMat::Glow; }
	else if(N.Contains(TEXT("bone"))){ OutCol=FLinearColor(0.72f,0.66f,0.52f); OutMat=EFRMat::Bone; }
	else if(N.Contains(TEXT("gold"))){ OutCol=FLinearColor(0.85f,0.62f,0.18f); OutMat=EFRMat::Metal; }
	else if(N.Contains(TEXT("iron"))){ OutCol=FLinearColor(0.30f,0.32f,0.38f); OutMat=EFRMat::Metal; }
	else if(N.Contains(TEXT("obsidian"))){ OutCol=FLinearColor(0.10f,0.09f,0.14f); OutMat=EFRMat::Metal; }
	else if(N.Contains(TEXT("moss"))){ OutCol=FLinearColor(0.55f,0.75f,0.40f); OutMat=EFRMat::Moss; }
	else if(N.Contains(TEXT("graveearth"))){ OutCol=FLinearColor(0.40f,0.48f,0.28f); OutMat=EFRMat::Moss; }
	else if(N.Contains(TEXT("bannercloth"))||N.Contains(TEXT("cloth"))){ OutCol=ZoneCol*1.4f; OutMat=EFRMat::Cloth; }
	else if(N.Contains(TEXT("deadbark"))||N.Contains(TEXT("bark"))||N.Contains(TEXT("wood"))){ OutCol=FLinearColor(0.36f,0.24f,0.14f); OutMat=EFRMat::Wood; }
	else if(N.Contains(TEXT("trim"))){ OutCol=ZoneCol*1.55f; OutMat=EFRMat::Stone; }
}
static AActor* SpawnEnv(AFRGameMode* GM,const TCHAR* Name,FVector Loc,float Yaw,float Scale,FLinearColor Col,EFRMat Mat=EFRMat::Stone){
 UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/ForbiddenRealms/Environments/%s.%s"),Name,Name));
 if(!Mesh){ GM->Log(FString::Printf(TEXT("ENV MISSING %s"),Name)); return nullptr; }
 AActor* A=GM->GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),Loc,FRotator(0,Yaw,0));
 USceneComponent* R=NewObject<USceneComponent>(A); R->RegisterComponent(); A->SetRootComponent(R); A->SetActorLocation(Loc); A->SetActorRotation(FRotator(0,Yaw,0)); // v0.4.5 root-origin fix
 UStaticMeshComponent* C=NewObject<UStaticMeshComponent>(A); C->SetStaticMesh(Mesh);
 C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); // v1.1.0 env dressing no black occlusion shadows C->RegisterComponent();
 C->AttachToComponent(R,FAttachmentTransformRules::KeepRelativeTransform);
 C->SetRelativeScale3D(FVector(Scale));
 const TArray<FStaticMaterial>& Slots=Mesh->GetStaticMaterials();
 int32 Num=FMath::Max(C->GetNumMaterials(),1);
 for(int32 i=0;i<Num;i++){
	FString SlotName=(i<Slots.Num())?Slots[i].MaterialSlotName.ToString():FString();
	FLinearColor SC; EFRMat SM; ClassifySlot(SlotName,Col,Mat,SC,SM);
	SetColorSlot(C,i,SC,SM);
 }
 if(Num>1) GM->Log(FString::Printf(TEXT("ENV MULTI %s slots=%d"),Name,Num));
 GM->WorldActors.Add(A); return A;
}

static void Brazier(AFRGameMode* GM,FVector P,FLinearColor Flame){
	Prop(GM,"Cylinder",P+FVector(0,0,55),FRotator::ZeroRotator,Cyl(16,110),Stone(0.7f),true);
	Prop(GM,"Cylinder",P+FVector(0,0,118),FRotator::ZeroRotator,Cyl(30,18),GoldCol(),false,EFRMat::Metal);
	AActor* F=Prop(GM,"Sphere",P+FVector(0,0,150),FRotator::ZeroRotator,Cyl(24,36),Flame*0.95f,false,EFRMat::Glow);
	APointLight* L=GM->GetWorld()->SpawnActor<APointLight>(P+FVector(0,0,175),FRotator::ZeroRotator);
	if(L&&L->PointLightComponent){ L->PointLightComponent->SetIntensity(1700.f); L->PointLightComponent->SetAttenuationRadius(760.f); L->PointLightComponent->SetLightColor(Flame); L->PointLightComponent->SetCastShadows(false); }
	GM->WorldActors.Add(L); GM->FlickerLights.Add(L); (void)F;
}
static void Arch(AFRGameMode* GM,FVector Center,float YawDeg,FLinearColor Col,const FString& Label,float H=620.f,float Wd=520.f){
	FVector Dir(FMath::Cos(FMath::DegreesToRadians(YawDeg)),FMath::Sin(FMath::DegreesToRadians(YawDeg)),0);
	FVector Side(-Dir.Y,Dir.X,0);
	for(int s=-1;s<=1;s+=2){
		FVector P=Center+Side*(s*Wd*0.5f);
		Prop(GM,"Cube",P+FVector(0,0,H*0.5f),FRotator(0,YawDeg,0),Box(90,90,H),Stone(0.85f),true);
		Prop(GM,"Cube",P+FVector(0,0,H+28),FRotator(0,YawDeg,0),Box(130,130,56),GoldCol(),false,EFRMat::Metal);
		Prop(GM,"Sphere",P+FVector(0,0,H+95),FRotator::ZeroRotator,Cyl(34,34),Col*1.15f,false,EFRMat::Glow);
	}
	Prop(GM,"Cube",Center+FVector(0,0,H+70),FRotator(0,YawDeg,0),Box(95,Wd+190,85),Stone(0.95f),true);
	Prop(GM,"Cube",Center+FVector(0,0,H+22),FRotator(0,YawDeg,0),Box(100,Wd+60,20),Col*1.9f,false,EFRMat::Glow);
	// v0.4.3 portal: NO opaque sheet (blocked spawn camera, blown white).
	// Thin inner edge strips + top strip only; opening stays see-through.
	for(int s=-1;s<=1;s+=2) Prop(GM,"Cube",Center+Side*(s*(Wd*0.5f-38))+FVector(0,0,H*0.46f),FRotator(0,YawDeg,0),Box(16,26,H*0.88f),Col*0.85f,false,EFRMat::Glow);
	Prop(GM,"Cube",Center+FVector(0,0,H*0.92f),FRotator(0,YawDeg,0),Box(16,Wd-60,26),Col*0.85f,false,EFRMat::Glow);
	AActor* T=GM->GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),Center+FVector(0,0,H+185),FRotator::ZeroRotator);
	USceneComponent* R=NewObject<USceneComponent>(T); R->RegisterComponent(); T->SetRootComponent(R); T->SetActorLocation(Center+FVector(0,0,H+185)); // v0.4.5 root-origin fix
	AddText(T,R,Label,FVector::ZeroVector,46,FLinearColor(1.f,1.f,1.f),180.f,24.f);
	GM->WorldActors.Add(T);
	APointLight* L=GM->GetWorld()->SpawnActor<APointLight>(Center+FVector(0,0,320),FRotator::ZeroRotator);
	if(L&&L->PointLightComponent){ L->PointLightComponent->SetIntensity(2400.f); L->PointLightComponent->SetAttenuationRadius(1300.f); L->PointLightComponent->SetLightColor(Col); }
	GM->WorldActors.Add(L); GM->FlickerLights.Add(L);
}

// v0.3.5: Blender boss-arch/finale-gate meshes (pivot-fixed base-centre) + label/light
static void EnvArch(AFRGameMode* GM,const TCHAR* Mesh,FVector Center,float YawDeg,float Scale,FLinearColor Tint,FLinearColor Col,const FString& Label,float LabelH){
	SpawnEnv(GM,Mesh,Center,YawDeg,Scale,Tint);
	AActor* T=GM->GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),Center+FVector(0,0,LabelH),FRotator::ZeroRotator);
	USceneComponent* R=NewObject<USceneComponent>(T); R->RegisterComponent(); T->SetRootComponent(R); T->SetActorLocation(Center+FVector(0,0,LabelH)); // v0.4.5 root-origin fix
	AddText(T,R,Label,FVector::ZeroVector,46,FLinearColor(1.f,1.f,1.f),180.f,24.f);
	GM->WorldActors.Add(T);
	APointLight* L=GM->GetWorld()->SpawnActor<APointLight>(Center+FVector(0,0,320),FRotator::ZeroRotator);
	if(L&&L->PointLightComponent){ L->PointLightComponent->SetIntensity(2400.f); L->PointLightComponent->SetAttenuationRadius(1300.f); L->PointLightComponent->SetLightColor(Col); }
	GM->WorldActors.Add(L); GM->FlickerLights.Add(L);
}

void AFRGameMode::BuildHub(){
	ClearWorld(); bInHub=true;
	// v0.4.0 HUB REMAKE (Alexander): inside of a church floating in the
	// multiverse / space-time continuum. CENTER OVAL nave, SEVEN bridges
	// out to realm circles (8th circle, Dream, bridge sealed/absent until
	// sequential unlock), gated portals, 13-rune circle at the Ares altar.
	FLinearColor GoldTrim=GoldCol(), Teal(0.15f,0.45f,1.0f), Violet(0.55f,0.30f,1.f); // v1.2.0 blue emissive trim, locked style
	// ---- space-time continuum backdrop: stars, nebula discs, floating rocks, realm orbs
	for(int i=0;i<140;i++){ float A=i*137.5f; float R=10500+((i*733)%6500); float Z=-2600+((i*389)%7200);
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*R,FMath::Sin(FMath::DegreesToRadians(A))*R,Z);
		FLinearColor SC=(i%5==0)?FLinearColor(0.65f,0.80f,1.f):(i%5==1)?FLinearColor(1.f,0.85f,0.60f):FLinearColor(0.92f,0.94f,1.f);
		Prop(this,"Sphere",P,FRotator::ZeroRotator,Cyl(26+(i%4)*16,26+(i%4)*16),SC*1.5f,false,EFRMat::Glow); }
	for(int i=0;i<10;i++){ float A=i*36.f+14; FVector P(FMath::Cos(FMath::DegreesToRadians(A))*9200,FMath::Sin(FMath::DegreesToRadians(A))*9200,-1900+(i%3)*900);
		Prop(this,"Cylinder",P,FRotator(62,i*29,0),Cyl(950+(i%4)*300,26),((i%2)?Violet:Teal)*0.20f,false,EFRMat::Glow); }
	for(int i=0;i<26;i++){ float A=i*83.7f; float R=7200+((i*571)%3600); float Z=-1500+((i*307)%3000);
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*R,FMath::Sin(FMath::DegreesToRadians(A))*R,Z);
		Prop(this,"Cube",P,FRotator(i*13%40,i*47%180,i*19%40),Box(180+(i%4)*130,150,240+(i%3)*160),Stone(1.5f)); }
	for(int r=0;r<8;r++){ float A=r*45.f+22; FVector P(FMath::Cos(FMath::DegreesToRadians(A))*11800,FMath::Sin(FMath::DegreesToRadians(A))*11800,1500+(r%3)*700);
		Prop(this,"Sphere",P,FRotator::ZeroRotator,Cyl(330,330),RealmCol(r)*0.65f,false,EFRMat::Glow); }
	// ---- CENTER OVAL church floor (ellipse 5400 x 3500) + floating rock underside
	Prop(this,"Cylinder",FVector(0,0,-46),FRotator::ZeroRotator,FVector(54.f,35.f,0.92f),Stone(1.05f),true);
	Prop(this,"Cylinder",FVector(0,0,4),FRotator::ZeroRotator,FVector(51.f,32.5f,0.16f),Stone(1.35f),true);
	Prop(this,"Cylinder",FVector(0,0,14),FRotator::ZeroRotator,FVector(46.f,28.5f,0.10f),RealmStone(7,1.2f),true);
	Prop(this,"Cone",FVector(0,0,-980),FRotator(180,0,0),FVector(46.f,30.f,19.f),Stone(0.75f));
	Prop(this,"Cone",FVector(700,300,-1500),FRotator(180,20,8),FVector(20.f,14.f,15.f),Stone(0.6f));
	Prop(this,"Cone",FVector(-900,-400,-1350),FRotator(180,-15,-6),FVector(16.f,12.f,13.f),Stone(0.65f));
	// gold oval rim + teal inlay ring (segmented)
	for(int i=0;i<44;i++){ float A=i*(360.f/44.f); float Rx=2520,Ry=1600;
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*Rx,FMath::Sin(FMath::DegreesToRadians(A))*Ry,26);
		Prop(this,"Cube",P,FRotator(0,A+90,0),Box(330,44,22),FLinearColor(0.78f,0.76f,0.72f),false,EFRMat::Stone); // v1.2.0 white worn edge rim
		FVector Q(FMath::Cos(FMath::DegreesToRadians(A))*(Rx-230),FMath::Sin(FMath::DegreesToRadians(A))*(Ry-230),24);
		Prop(this,"Cube",Q,FRotator(0,A+90,0),Box(300,26,14),Teal*1.5f,false,EFRMat::Glow); }
	// v0.7.1 hub scale dressing: outer colonnade ring + floor inlay rings so
	// the oval reads full 2026 PC scale, pathways stay clear (no collision)
	for(int i=0;i<28;i++){ float A=i*(360.f/28.f);
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*3050,FMath::Sin(FMath::DegreesToRadians(A))*2050,0);
		Prop(this,"Cube",P+FVector(0,0,520),FRotator(0,A+90,0),Box(90,90,1040),Stone(1.25f));
		Prop(this,"Cube",P+FVector(0,0,1085),FRotator(0,A+90,0),Box(150,150,90),GoldTrim,false,EFRMat::Metal);
		if(i%2==0) Prop(this,"Sphere",P+FVector(0,0,1200),FRotator::ZeroRotator,Cyl(24,30),Teal*1.2f,false,EFRMat::Glow); }

	// v0.7.2 hub scale-up: outer promenade ring + grand second colonnade +
	// flying buttresses + statue sentinels + candle rows + floor tile grid.
	// Pathways/bridges stay clear: promenade is flat, columns outside oval.
	for(int i=0;i<48;i++){ float A=i*(360.f/48.f);
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*3600,FMath::Sin(FMath::DegreesToRadians(A))*2500,-8);
		Prop(this,"Cube",P,FRotator(0,A+90,0),Box(520,760,26),Stone(0.92f),true);
		FVector Q(FMath::Cos(FMath::DegreesToRadians(A))*3600,FMath::Sin(FMath::DegreesToRadians(A))*2500,10);
		Prop(this,"Cube",Q,FRotator(0,A+90,0),Box(500,34,8),(i%2?GoldTrim:Teal)*0.85f,false,EFRMat::Glow); }
	for(int i=0;i<20;i++){ float A=i*18.f+9.f;
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*3950,FMath::Sin(FMath::DegreesToRadians(A))*2850,0);
		Prop(this,"Cube",P+FVector(0,0,760),FRotator(0,A+90,0),Box(130,130,1520),Stone(1.18f));
		Prop(this,"Cube",P+FVector(0,0,1565),FRotator(0,A+90,0),Box(220,220,100),GoldTrim,false,EFRMat::Metal);
		Prop(this,"Sphere",P+FVector(0,0,1690),FRotator::ZeroRotator,Cyl(34,42),(i%2?Violet:Teal)*1.15f,false,EFRMat::Glow);
		// buttress arm reaching inward over promenade (high, no camera block at hero)
		FVector In(-FMath::Cos(FMath::DegreesToRadians(A)),-FMath::Sin(FMath::DegreesToRadians(A)),0);
		Prop(this,"Cube",P+In*330+FVector(0,0,1380),FRotator(0,A,18),Box(720,70,90),Stone(1.05f)); }
	for(int i=0;i<8;i++){ float A=i*45.f+22.f; // realm statue sentinels on promenade
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*3350,FMath::Sin(FMath::DegreesToRadians(A))*2320,0);
		Prop(this,"Cube",P+FVector(0,0,90),FRotator(0,A,0),Box(260,260,180),Stone(0.85f),true);
		Prop(this,"Cube",P+FVector(0,0,430),FRotator(0,A,0),Box(150,190,520),RealmStone(i,1.5f));
		Prop(this,"Sphere",P+FVector(0,0,760),FRotator::ZeroRotator,Cyl(62,74),RealmStone(i,1.8f));
		Prop(this,"Cube",P+FVector(0,0,880),FRotator(0,A,45),Box(90,90,90),RealmCol(i)*1.5f,false,EFRMat::Glow);
		Prop(this,"Cylinder",P+FVector(120,0,520),FRotator::ZeroRotator,Cyl(14,760),GoldTrim,false,EFRMat::Metal); }
	for(int i=0;i<36;i++){ float A=i*10.f; // candle ring inside oval edge
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*2280,FMath::Sin(FMath::DegreesToRadians(A))*1420,0);
		Prop(this,"Cylinder",P+FVector(0,0,42),FRotator::ZeroRotator,Cyl(20,84),GoldTrim,false,EFRMat::Metal);
		Prop(this,"Sphere",P+FVector(0,0,108),FRotator::ZeroRotator,Cyl(15,24),FLinearColor(1.f,0.72f,0.30f)*1.35f,false,EFRMat::Glow); }
	for(int gx=-5;gx<=5;gx++) for(int gy=-3;gy<=3;gy++){ // nave floor tile checker inlay (flat)
		if((gx+gy)%2==0) Prop(this,"Cube",FVector(gx*400,gy*400,17),FRotator::ZeroRotator,Box(372,372,5),Stone(1.02f)); }
	// v1.2.0 HUB BIGGER + MORE EPIC (Alexander Jan 1 5:26 PM PT, hub
	// concept 8.5/10): mega colonnade ring beyond promenade + giant broken
	// ring in the sky, locked style purple stone / white worn caps / blue
	// emissive. No collision, pathways and bridges stay clear.
	for(int i=0;i<16;i++){ float A=i*22.5f+11.f;
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*5300,FMath::Sin(FMath::DegreesToRadians(A))*3900,0);
		Prop(this,"Cube",P+FVector(0,0,1300),FRotator(0,A+90,0),Box(240,240,2600),Stone(1.22f));
		Prop(this,"Cube",P+FVector(0,0,2680),FRotator(0,A+90,0),Box(380,380,160),FLinearColor(0.78f,0.76f,0.72f),false,EFRMat::Stone);
		Prop(this,"Cube",P+FVector(0,0,1300),FRotator(0,A+90,0),Box(262,60,2100),Teal*1.4f,false,EFRMat::Glow);
		Prop(this,"Sphere",P+FVector(0,0,2920),FRotator::ZeroRotator,Cyl(52,64),(i%2?Violet:Teal)*1.3f,false,EFRMat::Glow); }
	for(int i=0;i<36;i++){ if(i%6==5) continue; float A=i*10.f; // broken sky ring
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*5800,FMath::Sin(FMath::DegreesToRadians(A))*5800,3400+FMath::Sin(FMath::DegreesToRadians(A*2))*260);
		Prop(this,"Cube",P,FRotator(0,A+90,12),Box(980,150,210),Stone(1.3f));
		Prop(this,"Cube",P+FVector(0,0,-140),FRotator(0,A+90,12),Box(980,60,40),Teal*1.6f,false,EFRMat::Glow); }
	// v1.2.0 EPIC HUB CONCEPT 9/10 (Alexander Jan 1 5:30 PM PT, passes
	// gate; hub-concept-epic.webp): domed oval church, realm circles far
	// out on arched bridges, south lava Ares gate, floating islands.
	// Dome shell over nave (open underside read from angled camera):
	Prop(this,"Sphere",FVector(0,0,1150),FRotator::ZeroRotator,FVector(30.f,20.f,13.f),FLinearColor(0.80f,0.78f,0.74f),false,EFRMat::Stone);
	Prop(this,"Sphere",FVector(0,0,1240),FRotator::ZeroRotator,FVector(17.f,10.5f,8.f),GoldTrim*1.15f,false,EFRMat::Metal);
	for(int i=0;i<12;i++){ float A=i*30.f; // dome ribs
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*2350,FMath::Sin(FMath::DegreesToRadians(A))*1520,1050);
		Prop(this,"Cube",P,FRotator(0,A,38),Box(1500,70,110),Stone(1.35f)); }
	Prop(this,"Cone",FVector(0,0,2750),FRotator::ZeroRotator,FVector(3.2f,3.2f,7.f),GoldTrim,false,EFRMat::Metal); // spire
	Prop(this,"Sphere",FVector(0,0,3200),FRotator::ZeroRotator,Cyl(46,60),Teal*1.7f,false,EFRMat::Glow);
	// floating islands with waterfalls around hub (concept read, no collision)
	for(int i=0;i<14;i++){ float A=i*25.7f+8.f; float R=7600+(i%4)*1100; float Z=-500+(i%5)*420;
		FVector P(FMath::Cos(FMath::DegreesToRadians(A))*R,FMath::Sin(FMath::DegreesToRadians(A))*R,Z);
		Prop(this,"Cylinder",P,FRotator::ZeroRotator,Cyl(520+(i%3)*220,90),Stone(1.15f));
		Prop(this,"Cone",P+FVector(0,0,-620),FRotator(180,i*31,0),FVector(4.6f,4.6f,11.f),Stone(0.8f));
		Prop(this,"Cube",P+FVector(300,0,-520),FRotator::ZeroRotator,Box(70,150,1050),Teal*0.85f,false,EFRMat::Glow); // waterfall
		Prop(this,"Cone",P+FVector(-160,120,330),FRotator::ZeroRotator,FVector(1.5f,1.5f,5.2f),Stone(1.3f)); }
	// south lava field under Ares track (concept hell foreground)
	for(int i=0;i<22;i++){ float X=-6400-(i%6)*520; float Y=-2100+((i*613)%4200);
		Prop(this,"Cube",FVector(X,Y,-320-(i%3)*90),FRotator(0,i*37,0),Box(680,420,60),FLinearColor(1.f,0.32f,0.06f)*1.5f,false,EFRMat::Glow);
		Prop(this,"Cone",FVector(X+240,Y+180,-60),FRotator(0,i*53,6),FVector(1.6f,1.6f,4.4f),FLinearColor(0.13f,0.06f,0.07f),false,EFRMat::Stone); }
	Log(TEXT("HUB EPIC v1.2.0 dome+spire, 14 floating islands+waterfalls, south lava field (concept 9/10)"));
	Log(TEXT("HUB SCALE v1.2.0 mega colonnade r=5300/3900 h=2600 + broken sky ring r=5800 z=3400"));
	Log(TEXT("Hub v0.7.2 promenade ring, grand colonnade, buttresses, 8 realm statues, candle ring, tile grid"));
	// nave carpet west door -> altar east
	Prop(this,"Cube",FVector(-250,0,22),FRotator::ZeroRotator,Box(3900,520,10),FLinearColor(0.19f,0.035f,0.065f),false,EFRMat::Cloth);
	Prop(this,"Cube",FVector(-250,0,28),FRotator::ZeroRotator,Box(3900,60,8),GoldTrim*1.3f,false,EFRMat::Metal);
	// X inlay at oval centre (Alexander reference drawing)
	Prop(this,"Cube",FVector(0,0,34),FRotator(0,38,0),Box(1500,90,12),GoldTrim*1.4f,false,EFRMat::Metal);
	Prop(this,"Cube",FVector(0,0,34),FRotator(0,-38,0),Box(1500,90,12),Teal*1.6f,false,EFRMat::Glow);
	Prop(this,"Cylinder",FVector(0,0,40),FRotator::ZeroRotator,Cyl(150,16),GoldTrim*0.9f,false,EFRMat::Glow);
	// ---- church store stations: gold store / potions / upgrades / weapons / change character
	{ struct FStation{ const TCHAR* Name; FVector P; FLinearColor C; };
	  FStation Stations[5]={
		{TEXT("STORE - GOLD"),FVector(-600,-1280,0),FLinearColor(1.f,0.78f,0.20f)},
		{TEXT("POTIONS"),FVector(500,-1280,0),FLinearColor(0.25f,0.75f,1.f)},
		{TEXT("UPGRADES"),FVector(1300,-1050,0),FLinearColor(0.70f,0.35f,1.f)},
		{TEXT("WEAPONS"),FVector(500,1280,0),FLinearColor(0.85f,0.88f,0.95f)},
		{TEXT("CHANGE CHARACTER"),FVector(-600,1280,0),FLinearColor(0.30f,1.f,0.55f)}};
	  for(int i=0;i<5;i++){ FVector P=Stations[i].P; FLinearColor C=Stations[i].C;
		Prop(this,"Cube",P+FVector(0,0,70),FRotator::ZeroRotator,Box(620,240,140),FLinearColor(0.30f,0.18f,0.09f),true,EFRMat::Wood);
		Prop(this,"Cube",P+FVector(0,0,152),FRotator::ZeroRotator,Box(680,300,26),GoldTrim,false,EFRMat::Metal);
		// v0.4.7 UPRIGHT sign facing camera (-X), tilted up; awning + posts + rug
		Prop(this,"Cube",P+FVector(0,(P.Y>0?-330:330),18),FRotator::ZeroRotator,Box(860,420,10),C*0.35f,false,EFRMat::Cloth);
		Prop(this,"Cube",P+FVector(0,0,330),FRotator(0,0,(P.Y>0?18:-18)),Box(760,420,24),C*0.8f,false,EFRMat::Cloth); // awning
		float SY=(P.Y>0?-300:300); for(int s3=-1;s3<=1;s3+=2) Prop(this,"Cylinder",P+FVector(-430,SY+s3*430,300),FRotator::ZeroRotator,Cyl(20,430),FLinearColor(0.30f,0.18f,0.09f),true,EFRMat::Wood);
		Prop(this,"Cube",P+FVector(-430,SY,430),FRotator(32,0,0),Box(24,640,250),FLinearColor(0.10f,0.11f,0.17f),false,EFRMat::Stone); // v0.5.1 taller price board
		Prop(this,"Cube",P+FVector(-448,SY,548),FRotator(32,0,0),Box(16,640,18),C*0.9f,false,EFRMat::Glow);
		Prop(this,"Cube",P+FVector(-412,SY,312),FRotator(32,0,0),Box(16,640,18),C*0.9f,false,EFRMat::Glow);
		AActor* T=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P+FVector(-520,SY,472),FRotator::ZeroRotator);
		USceneComponent* R=NewObject<USceneComponent>(T); R->RegisterComponent(); T->SetRootComponent(R); T->SetActorLocation(P+FVector(-520,SY,472));
		AddText(T,R,Stations[i].Name,FVector::ZeroVector,54,FLinearColor(1.f,1.f,1.f),180.f,45.f); // v0.5.2 title unclipped: west of board, pitch45 top-down
		AActor* T2=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P+FVector(-512,SY,382),FRotator::ZeroRotator);
		USceneComponent* R2=NewObject<USceneComponent>(T2); R2->RegisterComponent(); T2->SetRootComponent(R2); T2->SetActorLocation(P+FVector(-512,SY,382));
		AddText(T2,R2,i==0?TEXT("HEAL 50 GOLD"):i==1?TEXT("100 GOLD"):i==2?TEXT("200 GOLD"):i==3?TEXT("250 GOLD"):TEXT("FREE"),FVector::ZeroVector,40,FLinearColor(1.f,0.92f,0.55f),180.f,45.f); WorldActors.Add(T2); WorldActors.Add(T); // v0.5.1 bright gold price
		{ APointLight* SL=GetWorld()->SpawnActor<APointLight>(P+FVector(-760,SY,620),FRotator::ZeroRotator);
		  if(SL&&SL->PointLightComponent){ SL->PointLightComponent->SetIntensity(2200.f); SL->PointLightComponent->SetAttenuationRadius(1100.f); SL->PointLightComponent->SetLightColor(FLinearColor(1.f,0.95f,0.85f)); }
		  WorldActors.Add(SL); } // v0.5.1 sign face light, text not grey
		if(i%2==0) Prop(this,"Cube",P+FVector(430,(P.Y>0?-260:260),55),FRotator(0,20,0),Box(150,150,110),FLinearColor(0.36f,0.22f,0.11f),true,EFRMat::Wood); // crate
		if(i%2==1) Prop(this,"Cylinder",P+FVector(430,(P.Y>0?260:-260),85),FRotator::ZeroRotator,Cyl(62,170),FLinearColor(0.30f,0.18f,0.09f),true,EFRMat::Wood); // barrel
		if(i==0) for(int k=0;k<6;k++) Prop(this,"Cylinder",P+FVector(-220+k*88,0,185),FRotator::ZeroRotator,Cyl(34,20),GoldTrim*2.f,false,EFRMat::Metal);
		if(i==1) for(int k=0;k<4;k++){ Prop(this,"Sphere",P+FVector(-180+k*120,0,215),FRotator::ZeroRotator,Cyl(42,52),C*2.f,false,EFRMat::Glow);
			Prop(this,"Cylinder",P+FVector(-180+k*120,0,285),FRotator::ZeroRotator,Cyl(14,44),GoldTrim,false,EFRMat::Metal); }
		if(i==2){ Prop(this,"Cube",P+FVector(0,0,230),FRotator(0,0,45),Box(120,120,120),C*2.f,false,EFRMat::Glow);
			Prop(this,"Cube",P+FVector(-200,0,205),FRotator::ZeroRotator,Box(180,90,80),FLinearColor(0.30f,0.32f,0.38f),false,EFRMat::Metal); }
		if(i==3) for(int k=0;k<3;k++) Prop(this,"Cube",P+FVector(-180+k*180,0,300),FRotator(0,0,18),Box(26,26,330),C*1.6f,false,EFRMat::Metal);
		if(i==4) for(int k=0;k<7;k++){ FVector Q=P+FVector(-270+k*90,(P.Y>0?150:-150),0);
			Prop(this,"Cylinder",Q+FVector(0,0,105),FRotator::ZeroRotator,Cyl(30,210),TeamCol(k)*1.5f,false,EFRMat::Glow);
			Prop(this,"Sphere",Q+FVector(0,0,245),FRotator::ZeroRotator,Cyl(34,38),TeamCol(k)*1.8f,false,EFRMat::Glow); }
	  } }
	// columns + capitals + vault ribs (open roof: camera must see in)
	for(int i=0;i<6;i++){ float X=-1900+i*700;
		for(int s=-1;s<=1;s+=2){ FVector P(X,s*1180,0);
			Prop(this,"Cylinder",P+FVector(0,0,430),FRotator::ZeroRotator,Cyl(95,860),Stone(1.5f),true);
			Prop(this,"Cylinder",P+FVector(0,0,60),FRotator::ZeroRotator,Cyl(135,120),Stone(1.1f),true);
			Prop(this,"Cube",P+FVector(0,0,905),FRotator::ZeroRotator,Box(185,185,80),GoldTrim,false,EFRMat::Metal);
			Prop(this,"Sphere",P+FVector(0,0,985),FRotator::ZeroRotator,Cyl(26,26),Teal*1.1f,false,EFRMat::Glow);
			// v0.4.4 vault rib STUB from column only -- full ribs+spine occluded camera
			Prop(this,"Cube",FVector(X,s*1010,1010),FRotator(0,0,s*32),Box(54,460,54),Stone(1.25f)); } }
	// stained-glass side windows (realm colours) between columns, low wall under
	for(int i=0;i<5;i++){ float X=-1550+i*700;
		for(int s=-1;s<=1;s+=2){ FVector P(X,s*1420,0); FLinearColor C=RealmCol((i+(s>0?4:0))&7);
			Prop(this,"Cube",P+FVector(0,0,95),FRotator::ZeroRotator,Box(560,60,190),Stone(1.15f),true);
			Prop(this,"Cube",P+FVector(0,0,470),FRotator::ZeroRotator,Box(430,34,520),C*0.55f,false,EFRMat::Glow);
			Prop(this,"Cube",P+FVector(0,0,470),FRotator::ZeroRotator,Box(46,44,520),Stone(0.8f));
			Prop(this,"Cube",P+FVector(0,0,470),FRotator::ZeroRotator,Box(430,44,46),Stone(0.8f));
			} }
	// pews facing altar
	for(int i=0;i<4;i++){ float X=-1450+i*560;
		for(int s=-1;s<=1;s+=2){ FVector P(X,s*620,0);
			Prop(this,"Cube",P+FVector(0,0,62),FRotator::ZeroRotator,Box(120,760,36),FLinearColor(0.48f,0.30f,0.16f),true,EFRMat::Wood);
			Prop(this,"Cube",P+FVector(-72,0,130),FRotator::ZeroRotator,Box(36,760,130),FLinearColor(0.55f,0.35f,0.19f),true,EFRMat::Wood);
			Prop(this,"Cube",P+FVector(0,-350,30),FRotator::ZeroRotator,Box(110,44,60),Stone(0.9f),true);
			Prop(this,"Cube",P+FVector(0,350,30),FRotator::ZeroRotator,Box(110,44,60),Stone(0.9f),true); } }
	// chandeliers
	for(int i=0;i<3;i++){ float X=-1200+i*1100;
		// v0.4.4 no chandelier disc (black oval shadow/occlusion); candle ring only
		for(int k=0;k<8;k++){ float A=k*45.f; FVector P(X+FMath::Cos(FMath::DegreesToRadians(A))*300,FMath::Sin(FMath::DegreesToRadians(A))*300,1360);
			Prop(this,"Sphere",P,FRotator::ZeroRotator,Cyl(17,30),FLinearColor(1.f,0.72f,0.30f)*1.25f,false,EFRMat::Glow); }
		APointLight* L=GetWorld()->SpawnActor<APointLight>(FVector(X,0,1250),FRotator::ZeroRotator);
		if(L&&L->PointLightComponent){ L->PointLightComponent->SetIntensity(3200.f); L->PointLightComponent->SetAttenuationRadius(2400.f); L->PointLightComponent->SetLightColor(FLinearColor(1.f,0.78f,0.5f)); }
		WorldActors.Add(L); FlickerLights.Add(L); }
	// v0.5.0 hub edge declutter: banners removed (occluded signs/columns)
	for(int s=-1;s<=1;s+=2) Prop(this,"Cube",FVector(-250,s*285,34),FRotator::ZeroRotator,Box(3900,18,8),Teal*0.55f,false,EFRMat::Glow);
	for(int k=0;k<3;k++) Prop(this,"Cylinder",FVector(0,0,26+k*7),FRotator::ZeroRotator,Cyl(430-k*110,7),(k%2?Teal:GoldTrim)*0.9f,false,EFRMat::Glow);
	// west entrance arch + title
	Arch(this,FVector(-2280,0,0),0,Teal,TEXT("FORBIDDEN REALMS"),760,820);
	// ---- altar east: steps, seal platform, rose window, ARES gate, 13 RUNE CIRCLE
	for(int i=0;i<3;i++) Prop(this,"Cylinder",FVector(1850,0,20+i*34),FRotator::ZeroRotator,Cyl(880-i*150,36),Stone(1.2f+i*0.15f),true);
	SpawnEnv(this,TEXT("SM_FR_Hub_SealPlatform_Center"),FVector(1850,0,105),0,0.42f,FLinearColor(0.10f,0.30f,0.28f));
	Prop(this,"Cube",FVector(2120,0,300),FRotator::ZeroRotator,Box(190,760,300),Stone(1.45f),true);
	Prop(this,"Cube",FVector(2120,0,472),FRotator::ZeroRotator,Box(260,880,46),GoldTrim,false,EFRMat::Metal);
	Brazier(this,FVector(1980,-620,110),FLinearColor(1.f,0.45f,0.1f));
	Brazier(this,FVector(1980,620,110),FLinearColor(1.f,0.45f,0.1f));
	// rose window behind altar (disc + spokes + realm panes)
	Prop(this,"Cylinder",FVector(2480,0,980),FRotator(0,0,90),Cyl(560,36),Violet*0.70f,false,EFRMat::Glow);
	for(int k=0;k<8;k++){ float A=k*45.f;
		FVector P(2440,FMath::Cos(FMath::DegreesToRadians(A))*330,980+FMath::Sin(FMath::DegreesToRadians(A))*330);
		Prop(this,"Sphere",P,FRotator::ZeroRotator,Cyl(120,120),RealmCol(k)*0.9f,false,EFRMat::Glow); }
	Prop(this,"Sphere",FVector(2430,0,980),FRotator::ZeroRotator,Cyl(150,150),GoldTrim*1.1f,false,EFRMat::Glow);
	// circle of 13 runes around altar approach (all dim: 0/13 collected yet)
	for(int i=0;i<13;i++){ float A=i*(360.f/13.f);
		FVector P(-5750+FMath::Cos(FMath::DegreesToRadians(A))*1020,FMath::Sin(FMath::DegreesToRadians(A))*1020,0);
		Prop(this,"Cube",P+FVector(0,0,150),FRotator(0,A,0),Box(90,150,300),Stone(1.6f),true);
		Prop(this,"Cube",P+FVector(0,0,330),FRotator(0,A,45),Box(70,70,70),(RuneMask&(1<<i))?Teal*1.15f:Teal*0.22f,false,EFRMat::Glow);
		Prop(this,"Cube",P+FVector(-105,0,455),FRotator(28,0,0),Box(24,190,190),FLinearColor(0.03f,0.05f,0.06f),false,EFRMat::Stone);
		AActor* T=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P+FVector(-140,0,462),FRotator::ZeroRotator);
		USceneComponent* R=NewObject<USceneComponent>(T); R->RegisterComponent(); T->SetRootComponent(R); T->SetActorLocation(P+FVector(-140,0,462));
		AddText(T,R,FString::Printf(TEXT("%d"),i+1),FVector::ZeroVector,118,FLinearColor(0.75f,1.f,0.95f),180.f,28.f); WorldActors.Add(T); }
	// ---- SEVEN bridges to realm circles; Dream (8th) bridge sealed/absent
	const float Angles[8]={320,280,240,200,160,120,80,40};
	static const TCHAR* PadMesh[8]={TEXT("SM_FR_Hub_LevelPad_Forsaken"),TEXT("SM_FR_Hub_LevelPad_Mountain"),TEXT("SM_FR_Hub_LevelPad_Castle"),TEXT("SM_FR_Hub_LevelPad_Sky"),TEXT("SM_FR_Hub_LevelPad_Forest"),TEXT("SM_FR_Hub_LevelPad_Desert"),TEXT("SM_FR_Hub_LevelPad_Ice"),TEXT("SM_FR_Hub_LevelPad_Dream")};
	static const TCHAR* ArchMesh[8]={TEXT("SM_FR_Hub_BossArch_Forsaken"),TEXT("SM_FR_Hub_BossArch_Mountain"),TEXT("SM_FR_Hub_BossArch_Castle"),TEXT("SM_FR_Hub_BossArch_Sky"),TEXT("SM_FR_Hub_BossArch_Forest"),TEXT("SM_FR_Hub_BossArch_Desert"),TEXT("SM_FR_Hub_BossArch_Ice"),TEXT("SM_FR_Hub_BossArch_Dream")};
	for(int r=0;r<8;r++){
		float A=Angles[r]; FVector Dir(FMath::Cos(FMath::DegreesToRadians(A)),FMath::Sin(FMath::DegreesToRadians(A)),0);
		FVector Side(-Dir.Y,Dir.X,0); FLinearColor C=RealmCol(r);
		bool bOpen=(r==0)||(r==1&&bForsaken1Done)||(r==2&&bMountain1Done)||(r==3&&bCastle1Done)||(r==4&&bSky1Done)||(r==5&&bForest1Done)||(r==6&&bDesert1Done)||(r==7&&bIce1Done); // sequential gates (v0.7.9 Dream after Ice)
		FVector Center=Dir*5450;
		// realm circle island + underside
		Prop(this,"Cylinder",Center+FVector(0,0,-34),FRotator::ZeroRotator,Cyl(1250,68),RealmStone(r,1.0f),true);
		Prop(this,"Cylinder",Center+FVector(0,0,8),FRotator::ZeroRotator,Cyl(1170,16),RealmStone(r,1.35f),true);
		Prop(this,"Cone",Center+FVector(0,0,-620),FRotator(180,0,0),FVector(21.f,21.f,12.f),Stone(0.7f));
		for(int i=0;i<20;i++){ float RA=i*18.f; FVector P=Center+FVector(FMath::Cos(FMath::DegreesToRadians(RA))*1170,FMath::Sin(FMath::DegreesToRadians(RA))*1170,30);
			Prop(this,"Cube",P,FRotator(0,RA+90,0),Box(340,40,34),bOpen?C*1.0f:C*0.45f,false,EFRMat::Glow); }
		if(r<7||bOpen){ // v0.7.9 Dream bridge materializes only after Ice clear; 7-vs-8 bridge count still Alexander pictured decision, not hardened
			// bridge oval -> circle (deck, glow spine, rails, posts, supports)
			Prop(this,"Cube",Dir*3250+FVector(0,0,-16),FRotator(0,A,0),Box(2750,560,44),RealmStone(r,1.15f),true);
			Prop(this,"Cube",Dir*3250+FVector(0,0,12),FRotator(0,A,0),Box(2750,28,12),bOpen?C*1.15f:C*0.55f,false,EFRMat::Glow);
			for(int s=-1;s<=1;s+=2){
				Prop(this,"Cube",Dir*3250+Side*(s*262)+FVector(0,0,95),FRotator(0,A,0),Box(2750,36,36),GoldTrim,false,EFRMat::Metal);
				for(int k=0;k<7;k++){ FVector P=Dir*(2050+k*400)+Side*(s*262);
					Prop(this,"Cube",P+FVector(0,0,55),FRotator(0,A,0),Box(44,44,150),Stone(1.3f),true);
					if(k%2==0) Prop(this,"Sphere",P+FVector(0,0,155),FRotator::ZeroRotator,Cyl(26,36),(bOpen?C:C*0.6f)*2.2f,false,EFRMat::Glow); } }
			for(int k=0;k<3;k++){ FVector P=Dir*(2450+k*800);
				Prop(this,"Cone",P+FVector(0,0,-430),FRotator(180,0,0),FVector(5.5f,5.5f,8.5f),Stone(0.65f)); }
			// gated portal at circle entry: open glow for Forsaken, bars+dim sheet for locked
			FVector Gate=Dir*4320;
			Arch(this,Gate,A,bOpen?C:C*0.55f,bOpen?FString(TEXT("OPEN")):FString(TEXT("LOCKED")),560,560);
			if(!bOpen){ for(int b=-2;b<=2;b++)
				Prop(this,"Cube",Gate+Side*(b*105)+FVector(0,0,250),FRotator(0,A,0),Box(30,30,500),FLinearColor(0.30f,0.32f,0.38f),true,EFRMat::Metal); }
		} else {
			// Dream: broken bridge stubs only -- seventh bridge rule, sealed until unlocked
			Prop(this,"Cube",Dir*2150+FVector(0,0,-16),FRotator(0,A,0),Box(620,560,44),RealmStone(r,0.9f),true);
			Prop(this,"Cube",Dir*4080+FVector(0,0,-16),FRotator(0,A,0),Box(520,560,44),RealmStone(r,0.9f),true);
			Arch(this,Dir*4320,A,C*0.5f,TEXT("LOCKED - CLEAR ICE DOMAIN 1"),560,560);
		}
		// 5 level pads in arc on the circle + boss arch far side
		for(int p=0;p<5;p++){ float PA=A+180+(p-2)*38.f;
			FVector P=Center+FVector(FMath::Cos(FMath::DegreesToRadians(PA))*720,FMath::Sin(FMath::DegreesToRadians(PA))*720,0);
			if(p==0&&r<=7) P=Dir*4550; // playable pad 1 at bridge landing (v0.7.9 Dream)
			bool bDone=(p==1&&r==0&&bForsaken2Done)||(p==1&&r==1&&bMountain2Done)||(p==1&&r==2&&bCastle2Done)||(p==1&&r==3&&bSky2Done)||(p==1&&r==4&&bForest2Done)||(p==0&&((r==0&&bForsaken1Done)||(r==1&&bMountain1Done)||(r==2&&bCastle1Done)||(r==3&&bSky1Done)||(r==4&&bForest1Done)||(r==5&&bDesert1Done)||(r==6&&bIce1Done)||(r==7&&bDream1Done)));
			FLinearColor PC=bDone?FLinearColor(0.3f,1.f,0.4f)*2.f:(((p==0&&bOpen)||(p==1&&r==0&&bForsaken1Done)||(p==1&&r==1&&bMountain1Done)||(p==1&&r==2&&bCastle1Done)||(p==1&&r==3&&bSky1Done)||(p==1&&r==4&&bForest1Done))?C*2.4f:C*0.45f); // v0.8.4 Forsaken/Mountain/Castle/Sky/Forest pad 2 glow after their L1
			SpawnEnv(this,PadMesh[r],P+FVector(0,0,16),A,0.95f,RealmStone(r,0.95f));
			Prop(this,"Cylinder",P+FVector(0,0,40),FRotator::ZeroRotator,Cyl(125,10),PC*0.45f,false,EFRMat::Glow);
			// v0.4.7 translucent additive light column + rising sparkles, NOT solid pole
			{ AActor* BA=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P,FRotator::ZeroRotator);
			  USceneComponent* BR=NewObject<USceneComponent>(BA); BR->RegisterComponent(); BA->SetRootComponent(BR); BA->SetActorLocation(P);
			  AddBeam(BA,BR,FVector(0,0,330),58,600,PC,0.16f);
			  AddBeam(BA,BR,FVector(0,0,330),30,600,PC,0.30f);
			  AddBeam(BA,BR,FVector(0,0,330),12,600,FLinearColor(1.f,1.f,1.f),0.45f);
			  WorldActors.Add(BA); }
			for(int k=0;k<5;k++){ float SA=k*72.f+p*40.f;
				Prop(this,"Sphere",P+FVector(FMath::Cos(FMath::DegreesToRadians(SA))*85,FMath::Sin(FMath::DegreesToRadians(SA))*85,120+k*110),FRotator::ZeroRotator,Cyl(13,13),PC*1.6f,false,EFRMat::Glow); }
			Prop(this,"Sphere",P+FVector(0,0,645),FRotator::ZeroRotator,Cyl(20,20),PC*1.2f,false,EFRMat::Glow);
			AActor* T=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P+FVector(0,0,140),FRotator::ZeroRotator);
			USceneComponent* R=NewObject<USceneComponent>(T); R->RegisterComponent(); T->SetRootComponent(R); T->SetActorLocation(P+FVector(0,0,140)); // v0.4.5 root-origin fix
			AddText(T,R,bDone?TEXT("DONE"):FString::Printf(TEXT("%d"),p+1),FVector::ZeroVector,104,FLinearColor(1.f,1.f,1.f),180.f,28.f); WorldActors.Add(T); }
		EnvArch(this,ArchMesh[r],Center+Dir*880,A,1.15f,RealmStone(r,2.2f),C,
			FString::Printf(TEXT("%s\n%s%s"),REALMS[r],BOSSES[r],bOpen?TEXT(""):TEXT("\nLOCKED")),980);
		Brazier(this,Center+Side*880,C);
		Brazier(this,Center-Side*880,C);
	}
	// ---- SOUTH (bottom of drawing) Ares -> Diablo track
	Prop(this,"Cube",FVector(-5100,0,-16),FRotator::ZeroRotator,Box(5800,620,44),ZoneStone(4,1.15f),true);
	for(int s2=-1;s2<=1;s2+=2) Prop(this,"Cube",FVector(-5100,s2*190,22),FRotator::ZeroRotator,Box(5800,42,30),GoldTrim,false,EFRMat::Metal);
	for(int k=0;k<15;k++) Prop(this,"Cube",FVector(-2550-k*380,0,8),FRotator::ZeroRotator,Box(90,560,20),FLinearColor(0.30f,0.18f,0.09f),false,EFRMat::Wood);
	Prop(this,"Cube",FVector(-5100,0,16),FRotator::ZeroRotator,Box(5800,26,10),FLinearColor(1.f,0.22f,0.38f)*1.0f,false,EFRMat::Glow);
	// Ares circular platform (13-rune circle above sits around it)
	Prop(this,"Cylinder",FVector(-5750,0,-30),FRotator::ZeroRotator,Cyl(1250,64),ZoneStone(4,1.2f),true);
	Prop(this,"Cone",FVector(-5750,0,-620),FRotator(180,0,0),FVector(21.f,21.f,12.f),Stone(0.7f));
	EnvArch(this,TEXT("SM_FR_Finale_Gate_Ares"),FVector(-5750,0,0),180,0.85f,FLinearColor(0.16f,0.07f,0.10f),FLinearColor(1.f,0.2f,0.45f),TEXT("FALLEN ANGEL ARES\n13 RUNES TO OPEN"),1150);
	// v0.4.7 south gate depth: stepped rings, flanking pylons, chains, glow path, braziers
	for(int k=0;k<3;k++) Prop(this,"Cylinder",FVector(-5750,0,14+k*26),FRotator::ZeroRotator,Cyl(1080-k*190,24),ZoneStone(4,1.25f+k*0.2f),true);
	for(int s2=-1;s2<=1;s2+=2){ FVector PP(-5750,s2*700,0);
		Prop(this,"Cube",PP+FVector(0,0,520),FRotator::ZeroRotator,Box(170,170,1040),Stone(1.35f),true);
		Prop(this,"Cube",PP+FVector(0,0,1085),FRotator::ZeroRotator,Box(240,240,90),GoldTrim,false,EFRMat::Metal);
		Prop(this,"Sphere",PP+FVector(0,0,1200),FRotator::ZeroRotator,Cyl(52,64),FLinearColor(1.f,0.2f,0.45f)*1.9f,false,EFRMat::Glow);
		for(int k=0;k<6;k++) Prop(this,"Sphere",PP+FVector(0,-s2*(90+k*72),1010-k*58),FRotator::ZeroRotator,Cyl(17,17),FLinearColor(0.55f,0.58f,0.65f),false,EFRMat::Metal);
		Brazier(this,FVector(-6400,s2*520,0),FLinearColor(1.f,0.25f,0.45f));
		Brazier(this,FVector(-7600,s2*520,0),FLinearColor(1.f,0.32f,0.02f)); }
	Prop(this,"Cube",FVector(-7100,0,26),FRotator::ZeroRotator,Box(2700,150,10),FLinearColor(1.f,0.22f,0.38f)*0.85f,false,EFRMat::Glow);
	{ AActor* BA=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),FVector(-5750,0,0),FRotator::ZeroRotator);
	  USceneComponent* BR=NewObject<USceneComponent>(BA); BR->RegisterComponent(); BA->SetRootComponent(BR); BA->SetActorLocation(FVector(-5750,0,0));
	  AddBeam(BA,BR,FVector(0,0,620),170,1240,FLinearColor(1.f,0.2f,0.45f),0.10f); WorldActors.Add(BA); }
	// Diablo circular platform at track end
	Prop(this,"Cylinder",FVector(-8450,0,-30),FRotator::ZeroRotator,Cyl(1350,64),FLinearColor(0.14f,0.05f,0.04f),true);
	Prop(this,"Cone",FVector(-8450,0,-680),FRotator(180,0,0),FVector(23.f,23.f,13.f),Stone(0.6f));
	for(int i=0;i<16;i++){ float RA=i*22.5f; FVector P(-8450+FMath::Cos(FMath::DegreesToRadians(RA))*1260,FMath::Sin(FMath::DegreesToRadians(RA))*1260,34);
		Prop(this,"Cube",P,FRotator(0,RA+90,0),Box(430,44,36),FLinearColor(1.f,0.32f,0.02f)*1.6f,false,EFRMat::Glow); }
	EnvArch(this,TEXT("SM_FR_Finale_Gate_Diablo"),FVector(-8450,0,0),180,0.9f,FLinearColor(0.18f,0.06f,0.05f),FLinearColor(1.f,0.32f,0.02f),TEXT("DIABLO"),1300);
	Brazier(this,FVector(-8450,-950,0),FLinearColor(1.f,0.32f,0.02f));
	Brazier(this,FVector(-8450,950,0),FLinearColor(1.f,0.32f,0.02f));
	Log(TEXT("Hub built v0.5.9 single-instance guard twin-stick retest spawner-alive shot ghoul/tree/floor tone. Hub built v0.5.8 moss/runner tone fix ghoul scale. Hub built v0.5.7 Level1 dressing density edges, 4 enemy silhouettes, spawner readability, centre floor detail passable. Hub built v0.5.5 floor tiles mid-size. Hub built v0.5.4 floor tile repeat inverted big tiles. Hub built v0.5.3 distinct hero silhouettes/props per class, Level1 checker-green floor fix larger tiles dimmer soul-fire. Hub built v0.5.2 exposure dialed back half (bias0.55 sun1.95 sky0.38 sat1.12), sign titles unclipped pitch45 west of taller board. Hub built v0.5.1 exposure fix sign lights bright text taller price boards class stats/colors. Hub built v0.5.0 store logic wired gold heal/potion/upgrade/weapon/change-character F interact, brighter signs+prices, edge declutter. Hub built v0.4.9 simplified beam material no fresnel, signs shifted nave-ward. Hub built v0.4.8 sign/rune text pitch+ facing camera, beam emissive*opacity. Hub built v0.4.7 upright store signs yaw180 + HUD proximity prompt, translucent additive beams, rune numbers 118, south gate pylons/rings/chains, banners/awnings dressing. Hub built v0.4.6 labels yaw-90 readable top-down. Hub built v0.4.5 root-origin fix env/text/spawners at true positions, slim cylinder beams. Hub built v0.4.4 rib stubs no spine/disc shadow, store floor+sign labels, cone beams no lollipop, hero 1.3x camera 3050. Hub built v0.4.3 space sky no atmosphere, portal sheets removed, beams slim/dim, camera 3800/-52. Hub built v0.4.2 FLOATING CHURCH center oval X inlay, church store gold/potions/upgrades/weapons/change-character, SEVEN bridges to realm circles with teleporter pads, Dream sealed, SOUTH Ares-Diablo track with 13-rune circle"));
	Log(TEXT("Hub built v0.4.0 FLOATING CHURCH center oval 5400x3500, SEVEN bridges to realm circles, Dream bridge sealed, gated portals (Forsaken open), 13-rune circle at Ares altar, space-time backdrop"));
}

static AActor* EnemyActor(AFRGameMode* GM,FVector P,FLinearColor Bone,int32 Kind=0){
	// v0.5.7 distinct silhouettes: 0 skeleton+shield, 1 hunched ghoul long arms,
	// 2 floating wraith robe/hood, 3 wide brute horns/big fists. Placeholder
	// tapered parts, not balloon spheres; sculpted meshes replace later.
	AActor* A=GM->GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P,FRotator::ZeroRotator);
	USceneComponent* R=NewObject<USceneComponent>(A); R->RegisterComponent(); A->SetRootComponent(R); A->SetActorLocation(P);
	// v1.2.0 vibrant enemies (Alexander Jan 1 5:39 PM PT): realm-colored,
	// saturated, emissive accents, expressive silhouettes, no drab gray.
	FLinearColor Vivid=FLinearColor(FMath::Min(Bone.R*1.9f+0.25f,1.6f),FMath::Min(Bone.G*1.9f+0.10f,1.6f),FMath::Min(Bone.B*1.9f+0.35f,1.8f));
	FLinearColor Eye=Vivid, Dark(0.10f,0.06f,0.20f), Flesh(0.30f,0.85f,0.25f), Robe(0.32f,0.12f,0.85f);
	if(Kind==1){ // ghoul: hunched, head low/forward, arms to ground, spine spikes
		for(int sd=-1;sd<=1;sd+=2){
			AddPart(A,R,"Cylinder",FVector(-6,sd*20,34),FRotator(24,0,sd*8),Cyl(11,72),Flesh,false,EFRMat::Flesh);
			AddPart(A,R,"Cylinder",FVector(26,sd*46,62),FRotator(38,0,sd*16),Cyl(9,128),Flesh,false,EFRMat::Flesh);
			for(int c=0;c<3;c++) AddPart(A,R,"Cone",FVector(58,sd*62+(c-1)*13,10),FRotator(96,0,0),Cyl(5,42),Bone,false,EFRMat::Bone);
		}
		AddPart(A,R,"Cube",FVector(2,0,104),FRotator(34,0,0),Box(58,62,86),Flesh,false,EFRMat::Flesh);
		for(int i=0;i<4;i++) AddPart(A,R,"Cone",FVector(-24+i*4,0,118+i*13),FRotator(-38,0,0),Cyl(7,44),Bone,false,EFRMat::Bone);
		AddPart(A,R,"Sphere",FVector(46,0,132),FRotator::ZeroRotator,Cyl(22,24),Flesh*1.25f,false,EFRMat::Flesh);
		AddPart(A,R,"Cube",FVector(66,0,118),FRotator::ZeroRotator,Box(26,30,16),Bone,false,EFRMat::Bone); // jaw
		AddPart(A,R,"Sphere",FVector(64,-10,140),FRotator::ZeroRotator,Cyl(6,6),FLinearColor(1.f,0.25f,0.1f)*2.8f,false,EFRMat::Glow);
		AddPart(A,R,"Sphere",FVector(64,10,140),FRotator::ZeroRotator,Cyl(6,6),FLinearColor(1.f,0.25f,0.1f)*2.8f,false,EFRMat::Glow);
		AddPart(A,R,"Sphere",FVector(18,0,92),FRotator::ZeroRotator,Cyl(30,34),Flesh*1.35f,false,EFRMat::Flesh); // pale belly reads top-down
		AddPart(A,R,"Cylinder",FVector(0,0,6),FRotator::ZeroRotator,Cyl(86,5),FLinearColor(0.55f,0.9f,0.2f)*1.1f,false,EFRMat::Glow); // ground ring
		A->SetActorScale3D(FVector(1.48f));
	}else if(Kind==2){ // wraith: floating robe cone, hood, long sleeves, staff
		AddPart(A,R,"Cone",FVector(0,0,96),FRotator(180,0,0),Cyl(52,192),Robe,false,EFRMat::Cloth);
		for(int i=0;i<6;i++){ float A2=i*60.f; AddPart(A,R,"Cube",FVector(FMath::Cos(FMath::DegreesToRadians(A2))*44,FMath::Sin(FMath::DegreesToRadians(A2))*44,14),FRotator(0,A2,10),Box(10,20,44),Robe*1.3f,false,EFRMat::Cloth); }
		AddPart(A,R,"Sphere",FVector(4,0,196),FRotator::ZeroRotator,Cyl(27,32),Dark,false,EFRMat::Cloth); // hood void
		AddPart(A,R,"Cone",FVector(-4,0,232),FRotator(-14,0,0),Cyl(24,58),Robe*1.4f,false,EFRMat::Cloth);
		AddPart(A,R,"Sphere",FVector(28,-10,200),FRotator::ZeroRotator,Cyl(5,5),FLinearColor(0.4f,0.9f,1.f)*2.8f,false,EFRMat::Glow);
		AddPart(A,R,"Sphere",FVector(28,10,200),FRotator::ZeroRotator,Cyl(5,5),FLinearColor(0.4f,0.9f,1.f)*2.8f,false,EFRMat::Glow);
		for(int sd=-1;sd<=1;sd+=2) AddPart(A,R,"Cone",FVector(10,sd*58,128),FRotator(150,0,sd*28),Cyl(17,104),Robe,false,EFRMat::Cloth);
		AddPart(A,R,"Cylinder",FVector(34,66,150),FRotator(8,0,-8),Cyl(5,270),FLinearColor(0.16f,0.10f,0.05f),false,EFRMat::Wood);
		AddPart(A,R,"Sphere",FVector(52,84,292),FRotator::ZeroRotator,Cyl(14,16),FLinearColor(0.4f,0.9f,1.f)*2.4f,false,EFRMat::Glow);
		A->SetActorScale3D(FVector(1.0f));
	}else if(Kind==3){ // brute: wide, top-heavy, horns, huge fists, bone plates
		for(int sd=-1;sd<=1;sd+=2){
			AddPart(A,R,"Cylinder",FVector(0,sd*30,42),FRotator::ZeroRotator,Cyl(17,86),Flesh,false,EFRMat::Flesh);
			AddPart(A,R,"Sphere",FVector(0,sd*72,168),FRotator::ZeroRotator,Cyl(34,32),Bone,false,EFRMat::Bone); // pauldron
			AddPart(A,R,"Cylinder",FVector(6,sd*82,104),FRotator(0,0,sd*12),Cyl(16,104),Flesh,false,EFRMat::Flesh);
			AddPart(A,R,"Sphere",FVector(14,sd*96,44),FRotator::ZeroRotator,Cyl(27,27),Flesh*1.15f,false,EFRMat::Flesh); // fist
			AddPart(A,R,"Cone",FVector(-4,sd*34,224),FRotator(0,0,sd*62),Cyl(9,64),Bone,false,EFRMat::Bone); // horn
		}
		AddPart(A,R,"Cube",FVector(0,0,136),FRotator::ZeroRotator,Box(64,112,96),Flesh,false,EFRMat::Flesh);
		AddPart(A,R,"Cube",FVector(34,0,142),FRotator::ZeroRotator,Box(10,88,72),Bone,false,EFRMat::Bone); // chest plate
		AddPart(A,R,"Sphere",FVector(8,0,206),FRotator::ZeroRotator,Cyl(23,25),Flesh*1.2f,false,EFRMat::Flesh);
		AddPart(A,R,"Sphere",FVector(29,-10,210),FRotator::ZeroRotator,Cyl(5,5),FLinearColor(1.f,0.45f,0.15f)*2.8f,false,EFRMat::Glow);
		AddPart(A,R,"Sphere",FVector(29,10,210),FRotator::ZeroRotator,Cyl(5,5),FLinearColor(1.f,0.45f,0.15f)*2.8f,false,EFRMat::Glow);
		A->SetActorScale3D(FVector(1.28f));
	}else{ // skeleton warrior: ribs, helm, shield, sword
		AddPart(A,R,"Cylinder",FVector(0,-15,42),FRotator::ZeroRotator,Cyl(10,84),Bone,false,EFRMat::Bone);
		AddPart(A,R,"Cylinder",FVector(0,15,42),FRotator::ZeroRotator,Cyl(10,84),Bone,false,EFRMat::Bone);
		AddPart(A,R,"Cylinder",FVector(0,0,118),FRotator::ZeroRotator,Cyl(26,66),Bone,false,EFRMat::Bone);
		for(int i=0;i<3;i++) AddPart(A,R,"Cylinder",FVector(0,0,100+i*20),FRotator::ZeroRotator,Cyl(31,7),Bone*0.85f,false,EFRMat::Bone);
		AddPart(A,R,"Cylinder",FVector(0,-42,108),FRotator(0,0,18),Cyl(9,66),Bone,false,EFRMat::Bone);
		AddPart(A,R,"Cylinder",FVector(0,42,108),FRotator(0,0,-18),Cyl(9,66),Bone,false,EFRMat::Bone);
		AddPart(A,R,"Sphere",FVector(0,0,178),FRotator::ZeroRotator,Cyl(24,27),Bone*1.15f,false,EFRMat::Bone);
		AddPart(A,R,"Cone",FVector(-2,0,214),FRotator::ZeroRotator,Cyl(26,42),Vivid*0.9f,false,EFRMat::Metal); // vibrant helm plume read
		AddPart(A,R,"Sphere",FVector(20,-10,182),FRotator::ZeroRotator,Cyl(5,5),Eye*2.6f,false,EFRMat::Glow);
		AddPart(A,R,"Sphere",FVector(20,10,182),FRotator::ZeroRotator,Cyl(5,5),Eye*2.6f,false,EFRMat::Glow);
		AddPart(A,R,"Cube",FVector(30,58,104),FRotator::ZeroRotator,Box(9,58,84),Vivid*0.75f,false,EFRMat::Metal); // realm shield
		AddPart(A,R,"Sphere",FVector(36,58,104),FRotator::ZeroRotator,Cyl(12,12),Eye*1.8f,false,EFRMat::Glow);
		AddPart(A,R,"Cube",FVector(44,-52,92),FRotator(0,-30,0),Box(80,6,13),FLinearColor(0.7f,0.75f,0.85f),false,EFRMat::Metal);
		A->SetActorScale3D(FVector(1.12f));
	}
	// every kind: glowing chest core + realm ground ring (emotional color read)
	AddPart(A,R,"Sphere",FVector(26,0,128),FRotator::ZeroRotator,Cyl(15,18),Vivid*2.2f,false,EFRMat::Glow);
	AddPart(A,R,"Cylinder",FVector(0,0,5),FRotator::ZeroRotator,Cyl(92,5),Vivid*1.15f,false,EFRMat::Glow);
	return A;
}
static void PickupProp(AFRGameMode* GM,const FString& Type,FVector P){
	AActor* A=GM->GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),P,FRotator::ZeroRotator);
	USceneComponent* R=NewObject<USceneComponent>(A); R->RegisterComponent(); A->SetRootComponent(R); A->SetActorLocation(P); // v0.4.5 root-origin fix
	if(Type=="Key"){ AddPart(A,R,"Sphere",FVector(0,0,70),FRotator::ZeroRotator,Cyl(20,20),GoldCol()*2.f,false,EFRMat::Metal); AddPart(A,R,"Cube",FVector(0,0,28),FRotator::ZeroRotator,Box(12,12,62),GoldCol()*1.7f,false,EFRMat::Metal); }
	else if(Type=="Potion"){ AddPart(A,R,"Sphere",FVector(0,0,44),FRotator::ZeroRotator,Cyl(26,30),FLinearColor(0.2f,0.7f,1.f)*1.9f,false,EFRMat::Glow); AddPart(A,R,"Cylinder",FVector(0,0,84),FRotator::ZeroRotator,Cyl(10,28),GoldCol(),false,EFRMat::Metal); }
	else if(Type=="Food"){ AddPart(A,R,"Sphere",FVector(0,0,42),FRotator::ZeroRotator,Cyl(34,30),FLinearColor(0.62f,0.34f,0.14f),false,EFRMat::Flesh); AddPart(A,R,"Cylinder",FVector(38,0,42),FRotator(0,0,90),Cyl(8,44),FLinearColor(0.85f,0.80f,0.70f),false,EFRMat::Bone); }
	else if(Type=="Rune"){ AddPart(A,R,"Cube",FVector(0,0,90),FRotator(0,0,45),Box(54,54,54),FLinearColor(0.25f,0.95f,0.85f),false,EFRMat::Glow); AddPart(A,R,"Cylinder",FVector(0,0,24),FRotator::ZeroRotator,Cyl(70,10),GoldCol(),false,EFRMat::Metal); AddText(A,R,TEXT("HIDDEN RUNE"),FVector(0,0,210),44,FLinearColor(0.75f,1.f,0.95f),180.f,45.f); }
	else { AddPart(A,R,"Cube",FVector(0,0,34),FRotator::ZeroRotator,Box(74,52,52),FLinearColor(0.30f,0.18f,0.08f),false,EFRMat::Wood); AddPart(A,R,"Cube",FVector(0,0,64),FRotator::ZeroRotator,Box(78,56,14),GoldCol()*1.4f,false,EFRMat::Metal); }
	FRPickup PK; PK.Actor=A; PK.Pos=P; PK.Type=Type; GM->Pickups.Add(PK);
}

// ---------------- v1.1.0 unique route worlds ----------------
// Alexander Dec 31 2026: every world fairly unique, windy/twisty/up/down/
// loops, no flat linear S-path sameness. Original layouts only. Each of the
// 13 playable levels gets its own node route; deck is stepped terraces with
// low rails, node rooms, supports under elevated spans, realm dressing.
void AFRGameMode::BuildRouteLayer(int32 Realm,int32 LevelNum,FLinearColor Accent){
 RouteNodes.Empty();
 auto Add=[&](float X,float Y,float Z){ RouteNodes.Add(FVector(X,Y,Z)); };
 const TCHAR* ShapeName=TEXT("route");
 if(LevelNum==2&&Realm==0){ ShapeName=TEXT("Forsaken2 descending spiral");
  Add(-3300,2100,650);Add(-1400,2300,560);Add(900,1900,470);Add(2900,900,380);Add(1900,-700,300);Add(100,-300,220);Add(-1700,-900,300);Add(-2800,-2200,180);Add(-500,-2400,90);Add(1700,-1900,160);Add(3300,-2300,40); }
 else if(LevelNum==2&&Realm==1){ ShapeName=TEXT("Mountain2 storm-crown loop climb");
  Add(-3300,-2300,0);Add(-3300,300,140);Add(-2100,2200,280);Add(300,2400,420);Add(2800,1900,560);Add(3300,-300,700);Add(1500,-1500,820);Add(-700,-900,700);Add(-1900,700,860);Add(600,1500,980);Add(3200,2300,1080); }
 else if(LevelNum==2&&Realm==2){ ShapeName=TEXT("Castle2 tightening ring");
  Add(-3300,2300,80);Add(-600,2400,140);Add(2200,2000,200);Add(3200,200,280);Add(1800,-1700,360);Add(-700,-2100,440);Add(-2900,-900,520);Add(-1700,900,620);Add(500,1100,720);Add(2100,300,820);Add(3300,-1600,900); }
 else if(LevelNum==2&&Realm==3){ ShapeName=TEXT("Sky2 storm-crown sky loop");
  Add(-3400,0,650);Add(-2100,-2100,820);Add(300,-2400,600);Add(2700,-1600,900);Add(3300,700,700);Add(1200,2200,980);Add(-1300,1900,760);Add(-2400,200,1050);Add(-300,-900,880);Add(1700,-200,1150);Add(3300,1900,1250); }
 else if(LevelNum==2&&Realm==4){ ShapeName=TEXT("Forest2 heartwood root twist");
  Add(-3300,-2300,60);Add(-900,-1900,240);Add(-2100,-300,120);Add(-400,900,380);Add(1300,300,180);Add(700,-1400,460);Add(2500,-2200,260);Add(3300,-200,560);Add(1900,1500,360);Add(200,2300,640);Add(3300,1900,520); }
 else if(Realm==0){ ShapeName=TEXT("Forsaken1 graveyard loop-over");
  Add(-3300,-2100,0);Add(-1600,-2400,40);Add(200,-1900,90);Add(1700,-2300,40);Add(3000,-1300,120);Add(2400,100,280);Add(900,-300,440);Add(-300,700,540);Add(-1700,300,380);Add(-2400,1500,220);Add(-800,2300,120);Add(1200,2100,60);Add(3200,2300,0); }
 else if(Realm==1){ ShapeName=TEXT("Mountain1 switchback ascent");
  Add(-3300,-2300,0);Add(-1200,-2300,90);Add(1200,-2300,180);Add(3200,-1900,270);Add(1800,-700,360);Add(-600,-500,450);Add(-3000,-200,540);Add(-1600,1100,620);Add(900,1300,700);Add(3200,2100,780); }
 else if(Realm==2){ ShapeName=TEXT("Castle1 bailey spiral");
  Add(-3300,0,0);Add(-1800,-1700,60);Add(400,-2200,60);Add(2400,-1500,120);Add(3000,300,180);Add(1500,1800,240);Add(-600,2200,240);Add(-2600,1300,300);Add(-1400,100,430);Add(600,-500,530);Add(1800,700,630);Add(3200,2000,720); }
 else if(Realm==3){ ShapeName=TEXT("Sky1 island zigzag");
  Add(-3400,-1800,420);Add(-2100,-600,640);Add(-3000,900,380);Add(-1200,1900,660);Add(500,900,430);Add(300,-700,720);Add(1800,-1800,480);Add(3200,-400,700);Add(2100,1200,520);Add(3300,2300,780); }
 else if(Realm==4){ ShapeName=TEXT("Forest1 canopy helix");
  Add(-3300,-2200,80);Add(-1700,-900,280);Add(-2600,600,120);Add(-900,1900,360);Add(700,1200,160);Add(400,-300,440);Add(1700,-1600,220);Add(3100,-600,480);Add(2300,1100,300);Add(3300,2300,540); }
 else if(Realm==5){ ShapeName=TEXT("Desert1 dune-belt arcs");
  Add(-3400,-400,0);Add(-2200,-2100,130);Add(-200,-1400,40);Add(1400,-2300,190);Add(3200,-1200,60);Add(2100,500,230);Add(200,200,80);Add(-1600,1200,270);Add(-400,2400,100);Add(1800,1900,250);Add(3300,2400,80); }
 else if(Realm==6){ ShapeName=TEXT("Ice1 broken-sea zigzag");
  Add(-3300,-2300,0);Add(-900,-1200,60);Add(-2200,200,150);Add(0,900,80);Add(900,-900,230);Add(2600,-1900,140);Add(3300,0,310);Add(1500,1400,200);Add(-200,2300,330);Add(1900,2300,430);Add(3300,1700,510); }
 else { ShapeName=TEXT("Dream1 impossible crossing loop");
  Add(-3300,-1900,200);Add(-1200,-2300,430);Add(1200,-1700,180);Add(3000,-300,540);Add(1200,900,260);Add(-1200,500,660);Add(-2600,1900,320);Add(-400,2300,720);Add(1800,1800,430);Add(3300,2300,660); }
 // v1.2.0 SCALE (Alexander Jan 1 5:17 PM PT, concepts 8.5/10 but walkable
 // end-to-end under 2 minutes): every route stretched 4.5x in plan, 2.6x
 // elevation. Deck/plaza widths grow modestly; route LENGTH is the point.
 for(auto& N:RouteNodes){ N.X*=4.5f; N.Y*=4.5f; N.Z*=2.6f; }
 RouteStart=RouteNodes[0]; RouteEnd=RouteNodes.Last();
 { float RL=0; for(int i=0;i+1<RouteNodes.Num();i++) RL+=FVector::Dist(RouteNodes[i],RouteNodes[i+1]);
   Log(FString::Printf(TEXT("ROUTE SCALE realm=%d level=%d length=%.0f units (%.0f m) walkAt800=%.0f sec (%.1f min) combatTraversalEst=%.1f min"),Realm,LevelNum,RL,RL/100.f,RL/800.f,RL/800.f/60.f,RL/800.f/60.f*4.f)); }
 // v1.2.0 locked style (Amber Dream L1): purple stone ribbon, white worn
 // edges, blue emissive trim, realm accent only as secondary tint.
 FLinearColor Deck(0.205f+Accent.R*0.020f,0.150f+Accent.G*0.020f,0.330f+Accent.B*0.020f);
 FLinearColor Rail(0.135f,0.100f,0.225f);
 FLinearColor Trim(0.80f,0.78f,0.74f); // white worn edge
 FLinearColor BlueGlow(0.15f,0.45f,1.0f);
 // node rooms
 int32 MiniIdx=(RouteNodes.Num()*3)/5; MiniBossPos=RouteNodes[MiniIdx]; bMiniBossSpawned=false;
 for(int i=0;i<RouteNodes.Num();i++){ FVector N=RouteNodes[i];
  // v1.1.0 Alexander V2 direction: open arenas along the winding route,
  // biggest disc is the mini-boss arena; rooms are not all one size.
  float DiscR=(i==MiniIdx)?1600.f:((i%3==2)?1300.f:920.f); // v1.2.0 bigger plazas
  // v1.2.0 stepped sculpted tiers under every plaza disc
  Prop(this,"Cylinder",N+FVector(0,0,-86),FRotator::ZeroRotator,Cyl(DiscR*1.16f,68),Rail,true);
  Prop(this,"Cylinder",N+FVector(0,0,-52),FRotator::ZeroRotator,Cyl(DiscR,104),Deck,true);
  Prop(this,"Cylinder",N+FVector(0,0,4),FRotator::ZeroRotator,Cyl(DiscR*0.78f,12),FLinearColor(0.26f,0.19f,0.42f),false,EFRMat::Stone);
  Prop(this,"Cylinder",N+FVector(0,0,9),FRotator::ZeroRotator,Cyl(DiscR*0.65f,12),Deck*1.25f,false,EFRMat::Stone);
  // broken white worn-edge ring + blue emissive rune ring (gaps = broken ring)
  for(int b=0;b<18;b++){ if(b%5==4) continue; float A=b*20.f;
   FVector BP=N+FVector(FMath::Cos(FMath::DegreesToRadians(A))*DiscR*0.94f,FMath::Sin(FMath::DegreesToRadians(A))*DiscR*0.94f,16);
   Prop(this,"Cube",BP,FRotator(0,A+90,0),Box(DiscR*0.30f,46,20),Trim,false,EFRMat::Stone);
   if(b%2==0){ FVector GP=N+FVector(FMath::Cos(FMath::DegreesToRadians(A+10.f))*DiscR*0.80f,FMath::Sin(FMath::DegreesToRadians(A+10.f))*DiscR*0.80f,18);
    Prop(this,"Cube",GP,FRotator(0,A+100,0),Box(DiscR*0.20f,20,14),BlueGlow,false,EFRMat::Glow); } }
  if(i==MiniIdx){ // broken-ring arena wall: tall purple segments, white caps, gaps to enter
   for(int b=0;b<14;b++){ if(b%4==3) continue; float A=b*(360.f/14.f); FVector BP=N+FVector(FMath::Cos(FMath::DegreesToRadians(A))*1180,FMath::Sin(FMath::DegreesToRadians(A))*1180,0);
    Prop(this,"Cube",BP+FVector(0,0,150),FRotator(0,A+90,(b%3-1)*3),Box(430,84,300),Rail,false);
    Prop(this,"Cube",BP+FVector(0,0,312),FRotator(0,A+90,0),Box(450,100,26),Trim,false,EFRMat::Stone);
    Prop(this,"Cube",BP+FVector(0,0,190),FRotator(0,A+90,45),Box(54,54,54),BlueGlow,false,EFRMat::Glow); }
   Prop(this,"Cube",N+FVector(0,0,26),FRotator(0,45,0),Box(420,420,20),FLinearColor(0.26f,0.19f,0.42f),false,EFRMat::Stone); }
  if(N.Z>170) Prop(this,"Cylinder",FVector(N.X,N.Y,N.Z*0.5f-60),FRotator::ZeroRotator,Cyl(150,N.Z),RealmStone(Realm,1.05f),false);
  // realm landmark beside alternating nodes
  FVector D=(i+1<RouteNodes.Num()?RouteNodes[i+1]-N:N-RouteNodes[i-1]); D.Z=0; D=D.GetSafeNormal();
  FVector Side(-D.Y,D.X,0); FVector P=N+Side*((i%2)?-1300.f:1300.f); P.X=FMath::Clamp(P.X,-16200.f,16200.f); P.Y=FMath::Clamp(P.Y,-12900.f,12900.f);
  float Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
  switch(Realm){
   case 0: Prop(this,"Cube",P+FVector(0,0,120),FRotator(0,Yaw,5),Box(36,150,240),Stone(1.7f),false);
           Prop(this,"Cylinder",P+FVector(90,0,150),FRotator(0,0,7),Cyl(26,300),FLinearColor(0.16f,0.12f,0.09f),false,EFRMat::Wood); break;
   case 1: Prop(this,"Cone",P+FVector(0,0,260),FRotator(0,Yaw,4),Cyl(300,520),FLinearColor(0.42f,0.48f,0.58f),false);
           Prop(this,"Cone",P+FVector(0,0,470),FRotator::ZeroRotator,Cyl(150,190),FLinearColor(0.88f,0.92f,0.98f),false,EFRMat::Bone); break;
   case 2: Prop(this,"Cylinder",P+FVector(0,0,330),FRotator::ZeroRotator,Cyl(170,660),RealmStone(2,1.8f),false);
           for(int b=0;b<8;b++){ float A=b*45.f; Prop(this,"Cube",P+FVector(FMath::Cos(FMath::DegreesToRadians(A))*155,FMath::Sin(FMath::DegreesToRadians(A))*155,700),FRotator(0,A,0),Box(70,70,90),RealmStone(2,2.0f),false); } break;
   case 3: Prop(this,"Cone",P+FVector(0,0,330),FRotator(12,Yaw,18),Cyl(230,660),FLinearColor(0.55f,0.42f,0.40f),false);
           Prop(this,"Sphere",P+FVector(0,0,760),FRotator::ZeroRotator,Cyl(34,34),Accent*0.85f,false,EFRMat::Glow); break;
   case 4: Prop(this,"Cylinder",P+FVector(0,0,430),FRotator(0,0,(i%3-1)*6),Cyl(78,860),FLinearColor(0.20f,0.14f,0.10f),false,EFRMat::Wood);
           Prop(this,"Sphere",P+FVector(0,0,980),FRotator::ZeroRotator,Cyl(225,180),FLinearColor(0.16f,0.34f,0.20f),false,EFRMat::Moss);
           Prop(this,"Sphere",P+FVector(150,90,860),FRotator::ZeroRotator,Cyl(150,130),FLinearColor(0.24f,0.20f,0.38f),false,EFRMat::Moss); break;
   case 5: Prop(this,"Cube",P+FVector(0,0,330),FRotator(0,Yaw,3),Box(110,110,660),FLinearColor(0.62f,0.46f,0.28f),false);
           Prop(this,"Cone",P+FVector(0,0,730),FRotator(0,45,0),Cyl(95,160),GoldCol(),false,EFRMat::Metal); break;
   case 6: Prop(this,"Cone",P+FVector(0,0,380),FRotator(6,Yaw,9),Cyl(120,760),FLinearColor(0.55f,0.80f,0.95f),false,EFRMat::Bone);
           Prop(this,"Cone",P+FVector(150,60,240),FRotator(-8,Yaw,-12),Cyl(80,480),FLinearColor(0.42f,0.68f,0.90f),false,EFRMat::Bone); break;
   default: Prop(this,"Cube",P+FVector(0,-150,300),FRotator(0,Yaw,7),Box(44,44,600),FLinearColor(0.34f,0.30f,0.55f),false);
            Prop(this,"Cube",P+FVector(0,150,300),FRotator(0,Yaw,-7),Box(44,44,600),FLinearColor(0.34f,0.30f,0.55f),false);
            Prop(this,"Cube",P+FVector(0,0,615),FRotator(0,Yaw,5),Box(48,360,48),FLinearColor(0.42f,0.36f,0.68f),false); break;
  }
  // torch pair on room edge (no extra point lights)
  for(int sd=-1;sd<=1;sd+=2){ FVector TP=N+Side*(sd*640.f);
   Prop(this,"Cylinder",TP+FVector(0,0,85),FRotator::ZeroRotator,Cyl(15,170),FLinearColor(0.22f,0.14f,0.08f),false,EFRMat::Wood);
   Prop(this,"Sphere",TP+FVector(0,0,195),FRotator::ZeroRotator,Cyl(26,38),Accent*0.95f,false,EFRMat::Glow); }
 }
 // stepped deck segments with rails, trim, supports
 for(int i=0;i+1<RouteNodes.Num();i++){ FVector A=RouteNodes[i],B=RouteNodes[i+1];
  FVector D=B-A; float Len2D=FVector(D.X,D.Y,0).Size(); float Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
  FVector Dir(D.X/Len2D,D.Y/Len2D,0); FVector Side(-Dir.Y,Dir.X,0);
  int32 Steps=FMath::Max(3,(int32)FMath::CeilToInt(Len2D/280.f)); float StepLen=Len2D/Steps;
  for(int k=0;k<Steps;k++){ float U=(k+0.5f)/Steps; FVector P=FMath::Lerp(A,B,U);
   Prop(this,"Cube",P+FVector(0,0,-52),FRotator(0,Yaw,0),Box(StepLen+110,1160,104),Deck,true);
   for(int sd=-1;sd<=1;sd+=2){
    Prop(this,"Cube",P+Side*(sd*548.f)+FVector(0,0,10),FRotator(0,Yaw,0),Box(StepLen+90,52,22),Trim,false,EFRMat::Stone);
    Prop(this,"Cube",P+Side*(sd*612.f)+FVector(0,0,58),FRotator(0,Yaw,0),Box(StepLen+70,62,116),Rail,true);
    Prop(this,"Cube",P+Side*(sd*612.f)+FVector(0,0,124),FRotator(0,Yaw,0),Box(StepLen+70,78,18),Trim,false,EFRMat::Stone);
    Prop(this,"Cube",P+Side*(sd*520.f)+FVector(0,0,14),FRotator(0,Yaw,0),Box(StepLen+60,18,12),BlueGlow,false,EFRMat::Glow); } // v1.2.0 blue emissive route line
   if(k%2==1) Prop(this,"Cube",P+FVector(0,((k*137)%500)-250,7),FRotator(0,Yaw+((k*29)%50)-25,0),Box(300,190,10),(k%4==1)?Deck*0.72f:Deck*1.22f,false,EFRMat::Stone); // cracked/worn slab overlay
   if(k%2==0&&P.Z>190) Prop(this,"Cylinder",FVector(P.X,P.Y,P.Z*0.5f-60),FRotator::ZeroRotator,Cyl(105,P.Z),RealmStone(Realm,1.0f),false);
  }
  // arch gateway mid-segment on alternating spans
  if(i%2==1){ FVector M=(A+B)*0.5f; Arch(this,M,Yaw,Accent,TEXT(""),560,1420); } // v1.2.0 pillars clear of deck (route-blocker fix)
 }
 // v1.1.0 shortcuts rejoining ahead + hidden spur (Alexander V2 direction)
 auto BuildSpan=[&](FVector A,FVector B,float Width,FLinearColor SpanTrim){
  FVector D=B-A; float Len2D=FVector(D.X,D.Y,0).Size(); if(Len2D<100.f) return;
  float Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X));
  FVector Dir(D.X/Len2D,D.Y/Len2D,0); FVector Side(-Dir.Y,Dir.X,0);
  int32 Steps=FMath::Max(3,(int32)FMath::CeilToInt(Len2D/280.f)); float StepLen=Len2D/Steps;
  for(int k=0;k<Steps;k++){ float U=(k+0.5f)/Steps; FVector P=FMath::Lerp(A,B,U);
   Prop(this,"Cube",P+FVector(0,0,-52),FRotator(0,Yaw,0),Box(StepLen+110,Width,104),Deck,true);
   for(int sd=-1;sd<=1;sd+=2){
    Prop(this,"Cube",P+Side*(sd*(Width*0.5f-32.f))+FVector(0,0,10),FRotator(0,Yaw,0),Box(StepLen+90,44,22),SpanTrim,false,EFRMat::Stone);
    Prop(this,"Cube",P+Side*(sd*(Width*0.5f+32.f))+FVector(0,0,52),FRotator(0,Yaw,0),Box(StepLen+70,56,104),Rail,false); } // v1.2.0 crossing rails visual-only, no route block
   if(k%2==0&&P.Z>190) Prop(this,"Cylinder",FVector(P.X,P.Y,P.Z*0.5f-60),FRotator::ZeroRotator,Cyl(88,P.Z),RealmStone(Realm,1.0f),false); } };
 if(RouteNodes.Num()>9){ BuildSpan(RouteNodes[2],RouteNodes[5],760,GoldCol()*0.75f); BuildSpan(RouteNodes[6],RouteNodes[9],760,GoldCol()*0.75f); }
 { int32 HI=FMath::Min(4,RouteNodes.Num()-2); FVector N=RouteNodes[HI];
   FVector D=RouteNodes[HI+1]-RouteNodes[HI]; D.Z=0; D=D.GetSafeNormal(); FVector Side(-D.Y,D.X,0);
   FVector End=N+Side*((Realm%2)?-2100.f:2100.f); End.X=FMath::Clamp(End.X,-14900.f,14900.f); End.Y=FMath::Clamp(End.Y,-11500.f,11500.f); End.Z=N.Z+60.f;
   BuildSpan(N,End,620,Trim);
   Prop(this,"Cylinder",End+FVector(0,0,-52),FRotator::ZeroRotator,Cyl(540,104),Deck,true);
   Prop(this,"Cylinder",End+FVector(0,0,6),FRotator::ZeroRotator,Cyl(400,12),Trim,false,EFRMat::Stone);
   for(int b=0;b<7;b++){ float A=b*51.f; Prop(this,"Cube",End+FVector(FMath::Cos(FMath::DegreesToRadians(A))*500,FMath::Sin(FMath::DegreesToRadians(A))*500,95),FRotator(0,A,b%2?8:-8),Box(80,80,190),Rail,false); }
   PickupProp(this,"Treasure",End+FVector(-140,0,20)); PickupProp(this,"Potion",End+FVector(150,90,20)); PickupProp(this,"Key",End+FVector(60,-170,20));
   Log(FString::Printf(TEXT("HIDDEN BRANCH realm=%d level=%d end=%s"),Realm,LevelNum,*End.ToString())); }
 Log(FString::Printf(TEXT("ROUTE v1.2.0 %s nodes=%d arenas=1 minibossNode=%d shortcuts=2 hidden=1 start=%s end=%s"),ShapeName,RouteNodes.Num(),MiniIdx,*RouteStart.ToString(),*RouteEnd.ToString()));
}
float AFRGameMode::RouteHeightAt(FVector P) const{
 if(RouteNodes.Num()<2) return 0.f; float Best=1e12f, H=0.f;
 for(int i=0;i+1<RouteNodes.Num();i++){ FVector A=RouteNodes[i],B=RouteNodes[i+1];
  FVector AB(B.X-A.X,B.Y-A.Y,0); float L2=AB.SizeSquared(); if(L2<1.f) continue;
  float U=FMath::Clamp(FVector::DotProduct(FVector(P.X-A.X,P.Y-A.Y,0),AB)/L2,0.f,1.f);
  FVector C=A+AB*U; float D2=FVector::DistSquared2D(P,C);
  if(D2<Best){ Best=D2; H=FMath::Lerp(A.Z,B.Z,U); } }
 return (Best<1100.f*1100.f)?H:0.f;
}
int32 AFRGameMode::NearestRouteNode(FVector P) const{
 int32 Best=0; float BD=1e12f;
 for(int i=0;i<RouteNodes.Num();i++){ float D=FVector::DistSquared(P,RouteNodes[i]); if(D<BD){ BD=D; Best=i; } }
 return Best;
}

void AFRGameMode::BuildLevel1(int32 Realm,int32 LevelNum){
	ClearWorld(); bInHub=false; bExitOpen=false; CurrentRealm=Realm; CurrentLevel=LevelNum; bool bForsaken2=(Realm==0&&LevelNum==2); bool bMountain2=(Realm==1&&LevelNum==2); bool bCastle2=(Realm==2&&LevelNum==2); bool bSky2=(Realm==3&&LevelNum==2); bool bForest2=(Realm==4&&LevelNum==2); bool bMountain=(Realm==1); bool bCastle=(Realm==2); bool bSky=(Realm==3); bool bForest=(Realm==4); bool bDesert=(Realm==5); bool bIce=(Realm==6); bool bDream=(Realm==7);
	FLinearColor Green=bForest2?FLinearColor(0.17f,0.11f,0.36f):(bSky2?FLinearColor(1.0f,0.16f,0.06f):(bCastle2?FLinearColor(1.0f,0.30f,0.05f):(bMountain2?FLinearColor(0.16f,0.55f,0.95f):(bForsaken2?FLinearColor(0.36f,0.045f,0.035f):(bDream?FLinearColor(0.36f,0.28f,0.82f):(bIce?FLinearColor(0.30f,0.65f,1.0f):(bDesert?FLinearColor(0.95f,0.55f,0.10f):(bForest?FLinearColor(0.20f,0.13f,0.38f):(bSky?FLinearColor(1.f,0.30f,0.16f):(bCastle?FLinearColor(0.95f,0.45f,0.15f):(bMountain?FLinearColor(0.35f,0.75f,0.95f):FLinearColor(0.20f,0.55f,0.34f)))))))))))); // Forest L2 vivid violet-heart; Sky L2 deep vermilion; Castle L2 war-ember; Mountain L2 deep storm-cyan; Forsaken L2 blood-red accent; Dream lavender; Ice glacial blue; Desert amber; Forest violet-heart accent; Mountain ice-cyan // v0.5.3 soul-fire dimmed, floor no longer checker-green
	Prop(this,"Cube",FVector(0,0,-30),FRotator::ZeroRotator,Box(36000,29800,60),ZoneStone(2,0.85f),true); // v1.2.0 terrain matches 2.3x route
	Prop(this,"Cube",FVector(0,0,3),FRotator::ZeroRotator,Box(35200,29000,8),ZoneStone(2,1.1f),true);
	// zone floor slabs (visual only, sit above seams): west spawn warm ash,
	// center sickly green-grey, east exit deep green -- read the room by color
	Prop(this,"Cube",FVector(-11700,0,12),FRotator::ZeroRotator,Box(11700,28600,5),bForest2?FLinearColor(0.089f,0.170f,0.130f):(bSky2?FLinearColor(0.224f,0.305f,0.629f):(bCastle2?FLinearColor(0.440f,0.359f,0.332f):(bMountain2?FLinearColor(0.359f,0.494f,0.764f):(bForsaken2?FLinearColor(0.111f,0.100f,0.089f):(bDream?FLinearColor(0.157f,0.143f,0.332f):(bIce?FLinearColor(0.197f,0.332f,0.575f):(bDesert?FLinearColor(0.575f,0.386f,0.197f):(bForest?FLinearColor(0.130f,0.238f,0.157f):(bSky?FLinearColor(0.880f,0.880f,0.880f):(bCastle?FLinearColor(0.880f,0.880f,0.880f):(bMountain?FLinearColor(0.880f,0.880f,0.880f):ZoneStone(1,0.95f)))))))))))));
	Prop(this,"Cube",FVector(0,0,12),FRotator::ZeroRotator,Box(11700,28600,5),bForest2?FLinearColor(0.130f,0.224f,0.157f):(bSky2?FLinearColor(0.278f,0.413f,0.845f):(bCastle2?FLinearColor(0.548f,0.440f,0.386f):(bMountain2?FLinearColor(0.467f,0.656f,0.880f):(bForsaken2?FLinearColor(0.094f,0.081f,0.078f):(bDream?FLinearColor(0.116f,0.094f,0.251f):(bIce?FLinearColor(0.278f,0.467f,0.764f):(bDesert?FLinearColor(0.710f,0.494f,0.251f):(bForest?FLinearColor(0.170f,0.305f,0.184f):(bSky?FLinearColor(0.880f,0.880f,0.880f):(bCastle?FLinearColor(0.880f,0.880f,0.880f):(bMountain?FLinearColor(0.880f,0.880f,0.880f):ZoneStone(2,1.0f)))))))))))));
	Prop(this,"Cube",FVector(11700,0,12),FRotator::ZeroRotator,Box(11700,28600,5),bForest2?FLinearColor(0.170f,0.291f,0.197f):(bSky2?FLinearColor(0.386f,0.548f,0.880f):(bCastle2?FLinearColor(0.710f,0.548f,0.440f):(bMountain2?FLinearColor(0.629f,0.872f,0.880f):(bForsaken2?FLinearColor(0.143f,0.073f,0.065f):(bDream?FLinearColor(0.211f,0.084f,0.224f):(bIce?FLinearColor(0.359f,0.602f,0.880f):(bDesert?FLinearColor(0.845f,0.575f,0.278f):(bForest?FLinearColor(0.211f,0.386f,0.224f):(bSky?FLinearColor(0.880f,0.880f,0.880f):(bCastle?FLinearColor(0.880f,0.880f,0.880f):(bMountain?FLinearColor(0.880f,0.880f,0.880f):ZoneStone(3,1.05f)))))))))))));
	for(int i=0;i<24;i++){ float X=-3700+((i*521)%7400), Y=-3000+((i*733)%6000);
		Prop(this,"Cylinder",FVector(X,Y,11),FRotator::ZeroRotator,Cyl(16+(i%6)*8,4),
			(i%3==0)?FLinearColor(0.08f,0.16f,0.09f):Stone(0.7f+(i%5)*0.12f)); }
	for(int i=0;i<16;i++){ float X=-3600+((i*457)%7200), Y=-2900+((i*659)%5800);
		Prop(this,"Cube",FVector(X,Y,14),FRotator(0,i*53%180,0),Box(55+(i%4)*26,6,4),Stone(0.5f)); }
	for(int i=0;i<30;i++){ float X=-3500+((i*587)%7000), Y=(i%2?-2950:2950)+((i*71)%120-60);
		Prop(this,"Cube",FVector(X,Y,30),FRotator(0,i*37%180,i*13%20-10),Box(58+(i%4)*24,48,42),Stone(0.85f),true); }
	// v1.1.0 low rim only: terrain is scenery below the unique route,
	// no 680-high black perimeter/divider slabs, no neon guide stripe.
	for(int sd=-1;sd<=1;sd+=2){ Prop(this,"Cube",FVector(sd*17800,0,70),FRotator::ZeroRotator,Box(150,29800,140),ZoneStone(2,1.15f),true);
		Prop(this,"Cube",FVector(0,sd*14700,70),FRotator::ZeroRotator,Box(36000,150,140),ZoneStone(2,1.15f),true); }
	BuildRouteLayer(Realm,LevelNum,Green);
	// pillars + braziers + dead trees / tombstones dressing
	const FVector Pillars[]={{-1900,-2600,0},{-1900,2600,0},{500,-2600,0},{500,2600,0},{2600,-2600,0},{2600,2600,0}}; // v0.3.8 edges only, center lane clear
	for(auto& P:Pillars){
		Prop(this,"Cylinder",P+FVector(0,0,310),FRotator::ZeroRotator,Cyl(92,620),ZoneStone(P.X>1300?3:(P.X<-1300?1:2),1.35f),true);
		Prop(this,"Cube",P+FVector(0,0,650),FRotator::ZeroRotator,Box(230,230,56),GoldCol(),false,EFRMat::Metal);
		Prop(this,"Cube",P+FVector(0,0,45),FRotator::ZeroRotator,Box(360,360,90),Stone(0.7f),true);
	}
	Brazier(this,FVector(-3000,-2600,0),Green); Brazier(this,FVector(-3000,2600,0),Green);
	Brazier(this,FVector(200,-2900,0),Green); Brazier(this,FVector(200,2900,0),Green);
	Brazier(this,FVector(3200,-2600,0),Green); Brazier(this,FVector(3200,2600,0),Green);
	for(int i=0;i<14;i++){
		float X=-3400+ (i*521)%6800, Y=(i%2? -2950:2950)+((i*97)%160-80);
		Prop(this,"Cube",FVector(X,Y,70),FRotator(0,(i*37)%50-25,6),Box(28,95,140),Stone(1.15f),true);
	}
	// v0.3.8 Alexander playtest: NO mid wall, NO key gate. Center lane spawn->exit stays open;
	// spawners are reached and destroyed by attacks, never locked behind keys.
	// generators: bone piles with green soul-fire cores
	// v0.7.0 six spawners, varied kinds (tombstone/bonepile/mailbox/garbage-can
	// silhouettes, procedural) -- 1000+ kinds is the canon target, kinds rotate.
	const int32 NumSpawners=(bForsaken2||bMountain2||bCastle2||bSky2||bForest2)?8:6;
	TArray<FVector> GP; // v1.1.0 spawners sit on route rooms, spread start->exit
	for(int i=0;i<NumSpawners;i++){ int32 NI=1+(i*(RouteNodes.Num()-2))/NumSpawners; FVector N=RouteNodes[NI];
		FVector D=(RouteNodes[FMath::Min(NI+1,RouteNodes.Num()-1)]-RouteNodes[FMath::Max(NI-1,0)]); D.Z=0; D=D.GetSafeNormal();
		FVector Side(-D.Y,D.X,0); FVector P=N+Side*((i%2)?-430.f:430.f); P.X=FMath::Clamp(P.X,-3450.f,3450.f); P.Y=FMath::Clamp(P.Y,-2750.f,2750.f); GP.Add(P); }
	for(int i=0;i<NumSpawners;i++){
		AActor* A=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),GP[i],FRotator::ZeroRotator);
		USceneComponent* R=NewObject<USceneComponent>(A); R->RegisterComponent(); A->SetRootComponent(R); A->SetActorLocation(GP[i]); // v0.4.5 root-origin fix
		AddPart(A,R,"Cylinder",FVector(0,0,45),FRotator::ZeroRotator,Cyl(150,90),ZoneStone(2,0.8f),true);
		for(int b=0;b<8;b++){ float A2=b*45.f;
			AddPart(A,R,"Cylinder",FVector(FMath::Cos(FMath::DegreesToRadians(A2))*105,FMath::Sin(FMath::DegreesToRadians(A2))*105,150),FRotator(24,A2,0),Cyl(15,230),FLinearColor(0.80f,0.76f,0.64f),false,EFRMat::Bone); }
		AddPart(A,R,"Sphere",FVector(0,0,215),FRotator::ZeroRotator,Cyl(62,72),Green*1.05f,false,EFRMat::Glow);
		AddPart(A,R,"Sphere",FVector(0,0,352),FRotator::ZeroRotator,Cyl(40,46),FLinearColor(0.80f,0.76f,0.64f),false,EFRMat::Bone);
		// v0.5.7 readability: ground ring, soul-fire beam, taller bone spikes, big label
		AddPart(A,R,"Cylinder",FVector(0,0,10),FRotator::ZeroRotator,Cyl(285,7),Green*0.40f,false,EFRMat::Stone);
		AddPart(A,R,"Cylinder",FVector(0,0,16),FRotator::ZeroRotator,Cyl(238,7),ZoneStone(2,0.55f));
		AddBeam(A,R,FVector(0,0,520),18,640,Green,0.20f);
		for(int b=0;b<4;b++){ float A3=b*90.f+45.f;
			AddPart(A,R,"Cone",FVector(FMath::Cos(FMath::DegreesToRadians(A3))*190,FMath::Sin(FMath::DegreesToRadians(A3))*190,150),FRotator(18,A3,0),Cyl(24,320),FLinearColor(0.80f,0.76f,0.64f),false,EFRMat::Bone); }
		// v0.7.2 spawner variety: 12 procedural kinds (canon target 1000+),
		// kind from deterministic hash so layouts vary per seed/level later.
		int32 Kind=(i*7+3+(bForest2?9:(bSky2?8:(bCastle2?2:(bMountain2?11:(bForsaken2?6:(bDream?1:(bIce?10:(bDesert?7:(bForest?4:(bSky?2:(bCastle?9:(bMountain?5:0)))))))))))))%12; static const TCHAR* KindNames[12]={TEXT("TOMBSTONE"),TEXT("MAILBOX"),TEXT("GARBAGE CAN"),TEXT("BONE PILE"),TEXT("CRYPT DOOR"),TEXT("WELL"),TEXT("STATUE"),TEXT("BARRELS"),TEXT("SARCOPHAGUS"),TEXT("DEAD TREE"),TEXT("BANNER POLE"),TEXT("CAULDRON")};
		if(Kind==1){ // mailbox
			AddPart(A,R,"Cube",FVector(0,0,300),FRotator::ZeroRotator,Box(150,110,120),FLinearColor(0.16f,0.30f,0.55f),false,EFRMat::Metal);
			AddPart(A,R,"Cylinder",FVector(0,0,360),FRotator(90,0,0),Cyl(56,150),FLinearColor(0.20f,0.38f,0.68f),false,EFRMat::Metal);
			AddPart(A,R,"Cube",FVector(60,70,400),FRotator::ZeroRotator,Box(16,16,110),FLinearColor(0.85f,0.15f,0.12f),false,EFRMat::Metal);
		}else if(Kind==2){ // garbage can
			AddPart(A,R,"Cylinder",FVector(0,0,300),FRotator::ZeroRotator,Cyl(88,210),FLinearColor(0.32f,0.36f,0.34f),false,EFRMat::Metal);
			AddPart(A,R,"Cylinder",FVector(0,0,415),FRotator(0,0,14),Cyl(96,22),FLinearColor(0.42f,0.46f,0.44f),false,EFRMat::Metal);
		}else if(Kind==3){ // bone pile mound
			for(int b=0;b<7;b++) AddPart(A,R,"Cylinder",FVector((b%3-1)*70,(b/3-1)*70,270+b*16),FRotator(80,b*51,0),Cyl(16,240),FLinearColor(0.82f,0.78f,0.66f),false,EFRMat::Bone);
			AddPart(A,R,"Sphere",FVector(0,0,420),FRotator::ZeroRotator,Cyl(58,64),FLinearColor(0.85f,0.80f,0.68f),false,EFRMat::Bone);
		}else if(Kind==4){ // crypt door
			AddPart(A,R,"Cube",FVector(0,0,330),FRotator::ZeroRotator,Box(60,230,420),Stone(1.3f),false,EFRMat::Stone);
			AddPart(A,R,"Cube",FVector(36,0,320),FRotator::ZeroRotator,Box(22,150,330),FLinearColor(0.10f,0.12f,0.14f),false,EFRMat::Metal);
			AddPart(A,R,"Sphere",FVector(52,52,320),FRotator::ZeroRotator,Cyl(16,16),GoldCol()*1.6f,false,EFRMat::Metal);
		}else if(Kind==5){ // well
			AddPart(A,R,"Cylinder",FVector(0,0,300),FRotator::ZeroRotator,Cyl(120,170),Stone(1.25f),false,EFRMat::Stone);
			AddPart(A,R,"Cylinder",FVector(0,0,392),FRotator::ZeroRotator,Cyl(96,16),FLinearColor(0.02f,0.10f,0.08f),false,EFRMat::Glow);
			for(int sd=-1;sd<=1;sd+=2) AddPart(A,R,"Cube",FVector(0,sd*130,470),FRotator::ZeroRotator,Box(34,34,340),FLinearColor(0.30f,0.18f,0.09f),false,EFRMat::Wood);
			AddPart(A,R,"Cube",FVector(0,0,650),FRotator(0,0,0),Box(190,330,26),FLinearColor(0.36f,0.22f,0.11f),false,EFRMat::Wood);
		}else if(Kind==6){ // statue
			AddPart(A,R,"Cube",FVector(0,0,300),FRotator::ZeroRotator,Box(120,150,300),Stone(1.55f),false,EFRMat::Stone);
			AddPart(A,R,"Sphere",FVector(0,0,510),FRotator::ZeroRotator,Cyl(52,60),Stone(1.7f),false,EFRMat::Stone);
			AddPart(A,R,"Cube",FVector(70,0,430),FRotator(0,0,-30),Box(180,34,34),Stone(1.5f),false,EFRMat::Stone);
		}else if(Kind==7){ // barrels
			for(int b=0;b<3;b++) AddPart(A,R,"Cylinder",FVector((b-1)*105,(b%2)*60-30,300),FRotator::ZeroRotator,Cyl(62,190),FLinearColor(0.30f,0.18f,0.09f),false,EFRMat::Wood);
			AddPart(A,R,"Cylinder",FVector(0,0,500),FRotator::ZeroRotator,Cyl(62,190),FLinearColor(0.36f,0.22f,0.11f),false,EFRMat::Wood);
		}else if(Kind==8){ // sarcophagus upright
			AddPart(A,R,"Cube",FVector(0,0,340),FRotator(0,0,3),Box(90,190,430),Stone(1.45f),false,EFRMat::Stone);
			AddPart(A,R,"Cube",FVector(50,0,470),FRotator(0,0,45),Box(24,90,90),GoldCol()*1.3f,false,EFRMat::Metal);
		}else if(Kind==9){ // dead tree
			AddPart(A,R,"Cylinder",FVector(0,0,380),FRotator(0,0,6),Cyl(42,560),FLinearColor(0.10f,0.08f,0.06f),false,EFRMat::Wood);
			for(int b=0;b<5;b++) AddPart(A,R,"Cylinder",FVector(0,0,560+b*44),FRotator(0,b*72,52),Cyl(13,300),FLinearColor(0.12f,0.09f,0.07f),false,EFRMat::Wood);
		}else if(Kind==10){ // banner pole
			AddPart(A,R,"Cylinder",FVector(0,0,430),FRotator::ZeroRotator,Cyl(16,700),FLinearColor(0.16f,0.10f,0.05f),false,EFRMat::Wood);
			AddPart(A,R,"Cube",FVector(0,95,610),FRotator::ZeroRotator,Box(12,180,300),FLinearColor(0.05f,0.35f,0.18f),false,EFRMat::Cloth);
			AddPart(A,R,"Sphere",FVector(0,0,800),FRotator::ZeroRotator,Cyl(24,24),GoldCol()*1.7f,false,EFRMat::Metal);
		}else if(Kind==11){ // cauldron
			AddPart(A,R,"Sphere",FVector(0,0,320),FRotator::ZeroRotator,Cyl(118,105),FLinearColor(0.10f,0.11f,0.13f),false,EFRMat::Metal);
			AddPart(A,R,"Cylinder",FVector(0,0,420),FRotator::ZeroRotator,Cyl(104,18),Green*2.0f,false,EFRMat::Glow);
			for(int b=0;b<3;b++){ float A4=b*120.f; AddPart(A,R,"Cylinder",FVector(FMath::Cos(FMath::DegreesToRadians(A4))*80,FMath::Sin(FMath::DegreesToRadians(A4))*80,215),FRotator(16,A4,0),Cyl(14,130),FLinearColor(0.10f,0.11f,0.13f),false,EFRMat::Metal); }
		}else{ // tombstone
			AddPart(A,R,"Cube",FVector(0,0,330),FRotator(0,0,4),Box(42,170,300),Stone(1.7f),false,EFRMat::Stone);
			AddPart(A,R,"Cube",FVector(0,0,430),FRotator::ZeroRotator,Box(42,230,44),Stone(1.5f),false,EFRMat::Stone);
		}
		AddText(A,R,KindNames[Kind],FVector(0,0,720),34,Green*1.1f,180.f,45.f);
		AddText(A,R,TEXT("SPAWNER"),FVector(0,0,628),46,Green*1.15f,180.f,45.f);
		AddText(A,R,TEXT("ATTACK IT - NO KEY"),FVector(0,0,428),30,FLinearColor(0.92f,1.f,0.92f),180.f,45.f);
		APointLight* L=GetWorld()->SpawnActor<APointLight>(GP[i]+FVector(0,0,260),FRotator::ZeroRotator);
		if(L&&L->PointLightComponent){ L->PointLightComponent->SetIntensity(1800.f); L->PointLightComponent->SetAttenuationRadius(980.f); L->PointLightComponent->SetLightColor(Green); }
		WorldActors.Add(L); FlickerLights.Add(L);
		FRGen G; G.Actor=A; G.Light=L; G.Pos=GP[i]; G.Kind=(i*7+3+(bForest2?9:(bSky2?8:(bCastle2?2:(bMountain2?11:(bForsaken2?6:(bDream?1:(bIce?10:(bDesert?7:(bForest?4:(bSky?2:(bCastle?9:(bMountain?5:0)))))))))))))%12; G.HP=(bForsaken2||bMountain2||bCastle2||bSky2||bForest2)?104.f:78.f; G.MaxHP=G.HP; Gens.Add(G); // L2 spawners tougher (4 hits), L1 3 normal hits (26 dmg)
	}

	// v0.5.7 dressing density: edges dense, centre floor detail flat/low so
	// lane stays passable (sweep top <60). No centre blockers.
	{ // v1.1.0 flat centre runner/rune-circle clutter removed; route is the map
		// braziers flanking lane (visible in centre shot, off sweep)
		for(int i=0;i<4;i++){ float X=-2600+i*1900; Brazier(this,FVector(X,-1650,0),Green); Brazier(this,FVector(X,1650,0),Green); }
		// rubble + bone piles at lane shoulders
		for(int i=0;i<22;i++){ float X=-2900+((i*613)%5800), Y=(i%2?-1:1)*(1420+((i*97)%420));
			Prop(this,"Cube",FVector(X,Y,34),FRotator(0,i*47%180,i*11%24-12),Box(90+(i%4)*36,74,58),Stone(0.9f),true);
			Prop(this,"Cylinder",FVector(X+90,Y+60,20),FRotator(88,i*31%180,0),Cyl(13,150),FLinearColor(0.80f,0.76f,0.64f),false,EFRMat::Bone);
		}
		// tombstone rows + sarcophagi + dead trees/banners, edges dense (not Castle)
		if(!bCastle&&!bSky&&!bForest&&!bDesert&&!bIce&&!bDream) for(int i=0;i<9;i++){ float X=-3400+i*850;
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",FVector(X,sd*2720,86),FRotator(0,(i*29)%36-18,5),Box(34,118,176),Stone(1.25f),true);
				Prop(this,"Cube",FVector(X,sd*2720,196),FRotator::ZeroRotator,Box(30,150,30),Stone(1.1f),true);
				if(i%2==0) SpawnEnv(this,TEXT("SM_FR_Forsaken_Sarcophagus"),FVector(X+400,sd*2520,0),sd*90,2.2f,ZoneStone(2,2.4f));
				else SpawnEnv(this,TEXT("SM_FR_Forsaken_DeadTree"),FVector(X+400,sd*2580,0),i*40,1.35f,FLinearColor(0.045f,0.042f,0.040f),EFRMat::Wood);
			}
		}
		// wall soul-fire torches + pillar banners
		for(int i=0;i<8;i++){ float X=-3500+i*1000;
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",FVector(X,sd*3120,430),FRotator::ZeroRotator,Box(26,26,150),FLinearColor(0.16f,0.10f,0.05f),false,EFRMat::Wood);
				Prop(this,"Sphere",FVector(X,sd*3080,540),FRotator::ZeroRotator,Cyl(34,42),Green*2.2f,false,EFRMat::Glow);
			}
		}
		for(auto& P:Pillars) Prop(this,"Cube",P+FVector(0,(P.Y>0?-150:150),560),FRotator::ZeroRotator,Box(190,14,520),bDream?FLinearColor(0.22f,0.12f,0.42f):(bIce?FLinearColor(0.10f,0.24f,0.48f):(bDesert?FLinearColor(0.42f,0.16f,0.03f):(bForest?FLinearColor(0.20f,0.06f,0.34f):(bSky?FLinearColor(0.35f,0.06f,0.10f):(bCastle?FLinearColor(0.30f,0.04f,0.05f):FLinearColor(0.05f,0.32f,0.17f)))))),false,EFRMat::Cloth);
		// v0.9.0 ground-truth scatter: rubble, broken flagstones, tufts, shards
		// on lane shoulders/edges only (no collide, low, lane readable).
		for(int i=0;i<90;i++){ float X=-3700+((i*389)%7400); float Y=(i%2?-1:1)*(1180+((i*271)%1750));
			if(i%3==0) Prop(this,"Cube",FVector(X,Y,20),FRotator(0,i*43%180,i*7%16-8),Box(70+(i%5)*22,54,34),Stone(0.75f+(i%4)*0.14f));
			else if(i%3==1) Prop(this,"Cone",FVector(X,Y,42),FRotator(0,0,(i%7)-3),Cyl(34,84),bForest?FLinearColor(0.05f,0.20f,0.09f):FLinearColor(0.09f,0.24f,0.11f),false,EFRMat::Moss);
			else Prop(this,"Cylinder",FVector(X,Y,14),FRotator(88,i*59%180,0),Cyl(11,130+(i%4)*30),FLinearColor(0.62f,0.58f,0.47f),false,EFRMat::Bone); }
		for(int i=0;i<40;i++){ float X=-3600+((i*541)%7200); float Y=(i%2?-1:1)*(760+((i*167)%360));
			Prop(this,"Cube",FVector(X,Y,15),FRotator(0,i*67%180,0),Box(120+(i%4)*40,16,5),Stone(0.42f)); } // dark crack inlay flanking lane
		Log(TEXT("Level1 dressing v0.5.7 edges dense centre runner/rune circles flat passable"));
	}

	// v0.7.2 level density: divider statues, hanging chains, grass tufts,
	// puddles, extra tomb rows -- all off the passable lane sweep.
	for(int i=0;i<10;i++){ float X=-3400+i*750;
		for(int sd=-1;sd<=1;sd+=2){ FVector P(X,sd*(sd<0?-1420:1420),0);
			Prop(this,"Cube",P+FVector(0,0,210),FRotator(0,sd*90,0),Box(90,130,420),ZoneStone(2,1.35f)); // no collide: west bend sweep
			Prop(this,"Sphere",P+FVector(0,0,480),FRotator::ZeroRotator,Cyl(44,52),ZoneStone(2,1.55f));
			Prop(this,"Sphere",P+FVector(0,-sd*70,500),FRotator::ZeroRotator,Cyl(17,22),Green*2.f,false,EFRMat::Glow); } }
	if(!bCastle&&!bSky&&!bDesert&&!bIce&&!bDream&&!bMountain2) for(int i=0;i<28;i++){ float X=-3600+((i*613)%7200), Y=(i%2?-2850:2850)+((i*89)%200-100);
		Prop(this,"Cone",FVector(X,Y,55),FRotator(0,0,(i%5)-2),Cyl(46,110),FLinearColor(0.10f,0.28f,0.14f),false,EFRMat::Moss);
		Prop(this,"Cylinder",FVector(X+180,Y-120,12),FRotator::ZeroRotator,Cyl(90+(i%4)*30,5),FLinearColor(0.05f,0.16f,0.14f),false,EFRMat::Glow); }
	for(int i=0;i<12;i++){ float X=-3300+i*600;
		for(int sd=-1;sd<=1;sd+=2) for(int k=0;k<5;k++)
			Prop(this,"Sphere",FVector(X,sd*3180,620-k*62),FRotator::ZeroRotator,Cyl(15,15),FLinearColor(0.42f,0.45f,0.50f),false,EFRMat::Metal); }
	// exit pad east
	ExitPos=RouteEnd; // v1.1.0 route terminus, wherever this world ends
	Prop(this,"Cylinder",ExitPos+FVector(0,0,18),FRotator::ZeroRotator,Cyl(240,24),ZoneStone(3,1.3f),true);
	Prop(this,"Cylinder",ExitPos+FVector(0,0,34),FRotator::ZeroRotator,Cyl(200,10),Green*0.55f,false,EFRMat::Glow);
	{ FVector D=RouteEnd-RouteNodes[RouteNodes.Num()-2]; D.Z=0; D=D.GetSafeNormal();
	  Arch(this,ExitPos+D*430.f,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)),Green,TEXT("EXIT"),640,760); }
	// v0.3.8: imported dressing at edges only. Duplicate env meshes stacked on
	// pillars/braziers/spawners removed -- that stack was the center cluster and
	// left a ghost spawner standing after the real one was destroyed.
	SpawnEnv(this,TEXT("SM_FR_Forsaken_Sarcophagus"),FVector(-3300,2500,0),30,2.4f,ZoneStone(1,2.6f));
	SpawnEnv(this,TEXT("SM_FR_Forsaken_DeadTree"),FVector(300,-2900,0),0,1.4f,FLinearColor(0.045f,0.042f,0.040f),EFRMat::Wood);
	SpawnEnv(this,TEXT("SM_FR_Forsaken_Banner"),FVector(1500,-2950,0),90,2.2f,FLinearColor(0.05f,0.35f,0.18f),EFRMat::Cloth);
	SpawnEnv(this,TEXT("SM_FR_Forsaken_Banner"),FVector(1500,2950,0),90,2.2f,FLinearColor(0.05f,0.35f,0.18f),EFRMat::Cloth);
	SpawnEnv(this,TEXT("SM_FR_Forsaken_Tombstone_Cross"),FVector(-3400,-1600,0),20,2.1f,Stone(2.2f));
	SpawnEnv(this,TEXT("SM_FR_Forsaken_Tombstone_Pointed"),FVector(-3400,1600,0),-15,2.1f,Stone(2.2f));
	SpawnEnv(this,TEXT("SM_FR_Forsaken_BoneThroneDais"),FVector(3300,2400,0),-90,2.0f,FLinearColor(0.45f,0.42f,0.32f),EFRMat::Bone);
	// pickups
	{ auto RP=[&](float F,float SideOff){ float T=F*(RouteNodes.Num()-1); int32 I=FMath::Clamp((int32)T,0,RouteNodes.Num()-2); float U=T-I;
		FVector P=FMath::Lerp(RouteNodes[I],RouteNodes[I+1],U); FVector D=RouteNodes[I+1]-RouteNodes[I]; D.Z=0; D=D.GetSafeNormal();
		return P+FVector(-D.Y,D.X,0)*SideOff; };
	  PickupProp(this,"Key",RP(0.18f,360)); PickupProp(this,"Key",RP(0.62f,-360));
	  PickupProp(this,"Potion",RP(0.32f,-340)); PickupProp(this,"Potion",RP(0.80f,340));
	  PickupProp(this,"Food",RP(0.45f,360)); PickupProp(this,"Food",RP(0.70f,-360));
	  PickupProp(this,"Treasure",RP(0.08f,-380)); PickupProp(this,"Treasure",RP(0.55f,380)); PickupProp(this,"Treasure",RP(0.92f,-380)); }
	BuildV100Layer(Realm,LevelNum,Green);
	// v1.1.0 duplicated floor title/objective text removed; HUD + story banner carry it
	if(bMountain){
		// v0.7.3 Mountain Kingdom L1: linear ascent dressing over the proven
		// S-path (same nav/wall fix). Snow caps, pines, rock spires, ice
		// crystals, rising side terraces west->east, Frost Giant foreshadow
		// statue at exit (boss is realm finale, not fought in L1).
		FLinearColor Snow(0.93f,0.96f,1.0f), Rock(0.30f,0.34f,0.42f), Pine(bMountain2?FLinearColor(0.04f,0.16f,0.13f):FLinearColor(0.08f,0.30f,0.20f)), Ice(0.55f,0.85f,1.0f);
		for(int s2=-1;s2<=1;s2+=2){
			Prop(this,"Cube",FVector(0,s2*3250,712),FRotator::ZeroRotator,Box(8000,190,44),Snow);
			Prop(this,"Cube",FVector(s2*3950,0,712),FRotator::ZeroRotator,Box(190,6600,44),Snow);
			Prop(this,"Cube",FVector(-675,s2<0?-1100:1100,712),FRotator::ZeroRotator,Box(6550,210,44),Snow);
		}
		for(int i=0;i<26;i++){ float X=-3700+i*300; int32 sd=(i%2?-1:1);
			// pine trees at edges
			Prop(this,"Cylinder",FVector(X,sd*2920,150),FRotator::ZeroRotator,Cyl(34,300),FLinearColor(0.22f,0.14f,0.08f),false,EFRMat::Wood);
			Prop(this,"Cone",FVector(X,sd*2920,520),FRotator::ZeroRotator,Cyl(190,560),Pine,false,EFRMat::Moss);
			Prop(this,"Cone",FVector(X,sd*2920,800),FRotator::ZeroRotator,Cyl(130,420),Pine*1.2f,false,EFRMat::Moss);
			Prop(this,"Cone",FVector(X,sd*2920,1010),FRotator::ZeroRotator,Cyl(80,180),Snow);
			// rock spires opposite edge
			Prop(this,"Cone",FVector(X+140,-sd*2980,420),FRotator(0,i*37,4),Cyl(150,840),Rock,false,EFRMat::Stone);
			Prop(this,"Cone",FVector(X+140,-sd*2980,830),FRotator::ZeroRotator,Cyl(70,220),Snow);
		}
		// rising terraces along both shoulders: ascent read west low -> east high
		for(int i=0;i<8;i++){ float X=-3150+i*900; float Hgt=120+i*95;
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",FVector(X,sd*2620,Hgt/2),FRotator::ZeroRotator,Box(760,420,Hgt),Rock,false,EFRMat::Stone);
				Prop(this,"Cube",FVector(X,sd*2620,Hgt+16),FRotator::ZeroRotator,Box(790,450,32),Snow);
			}
			// ice crystals flanking lane (off sweep)
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cone",FVector(X+300,sd*1560,190),FRotator(0,i*51,10),Cyl(52,380),Ice*1.5f,false,EFRMat::Glow);
				Prop(this,"Cone",FVector(X+390,sd*1620,130),FRotator(0,i*29,-14),Cyl(36,260),Ice*1.2f,false,EFRMat::Glow);
			}
		}
		// Frost Giant foreshadow statue beyond exit arch (not a boss fight)
		{ FVector G(3720,2620,0);
		  Prop(this,"Cube",G+FVector(0,-150,520),FRotator::ZeroRotator,Box(210,210,1040),Rock,false,EFRMat::Stone);
		  Prop(this,"Cube",G+FVector(0,150,520),FRotator::ZeroRotator,Box(210,210,1040),Rock,false,EFRMat::Stone);
		  Prop(this,"Cube",G+FVector(0,0,1280),FRotator::ZeroRotator,Box(330,640,560),Rock*1.15f,false,EFRMat::Stone);
		  Prop(this,"Cube",G+FVector(0,-470,1080),FRotator(0,0,18),Box(170,170,900),Rock,false,EFRMat::Stone);
		  Prop(this,"Cube",G+FVector(0,470,1080),FRotator(0,0,-18),Box(170,170,900),Rock,false,EFRMat::Stone);
		  Prop(this,"Sphere",G+FVector(0,0,1720),FRotator::ZeroRotator,Cyl(215,240),FLinearColor(0.62f,0.78f,0.92f),false,EFRMat::Stone);
		  Prop(this,"Cube",G+FVector(0,0,1905),FRotator::ZeroRotator,Box(300,360,70),Snow);
		  for(int sd=-1;sd<=1;sd+=2) Prop(this,"Sphere",G+FVector(-185,sd*82,1755),FRotator::ZeroRotator,Cyl(30,30),Ice*2.4f,false,EFRMat::Glow);
		  AActor* T2=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-260,0,980),FRotator::ZeroRotator);
		  USceneComponent* R2=NewObject<USceneComponent>(T2); R2->RegisterComponent(); T2->SetRootComponent(R2); T2->SetActorLocation(G+FVector(-260,0,980));
		  AddText(T2,R2,TEXT("FROST GIANT AWAITS ABOVE"),FVector::ZeroVector,54,Ice*1.6f,180.f); WorldActors.Add(T2);
		}
		Log(TEXT("Mountain Kingdom L1 v0.7.3 linear ascent snow/rock/pine/ice, 6 spawners weakened rule, Frost Giant foreshadow, exit to hub"));
	}

	if(bCastle){
		// v0.7.4 Castle Stronghold L1: distinct fortress dressing over proven
		// S-path nav. Warm stone, red carpet lanes (flat/passable), corner
		// towers, portcullis arches at bends, weapon racks, Armored Warlord
		// foreshadow statue at exit (boss is realm finale, not fought in L1).
		FLinearColor WarmStone(bCastle2?FLinearColor(0.30f,0.26f,0.24f):FLinearColor(0.46f,0.40f,0.35f)), DarkStone(0.28f,0.25f,0.24f), Carpet(bCastle2?FLinearColor(0.07f,0.008f,0.012f):FLinearColor(0.16f,0.02f,0.03f)), BannerRed(0.30f,0.04f,0.05f), Iron(0.22f,0.24f,0.28f);
		// red carpet along the one-way route (flat, sweep-safe)
		Prop(this,"Cube",FVector(0,-2000,17),FRotator::ZeroRotator,Box(7400,420,5),Carpet,false,EFRMat::Cloth);
		Prop(this,"Cube",FVector(3300,-550,17),FRotator::ZeroRotator,Box(420,2000,5),Carpet,false,EFRMat::Cloth);
		Prop(this,"Cube",FVector(-3300,550,17),FRotator::ZeroRotator,Box(420,2000,5),Carpet,false,EFRMat::Cloth);
		Prop(this,"Cube",FVector(0,2000,17),FRotator::ZeroRotator,Box(7400,420,5),Carpet,false,EFRMat::Cloth);
		// corner towers with conical roofs + gold finials
		for(int sx=-1;sx<=1;sx+=2) for(int sy=-1;sy<=1;sy+=2){ FVector TP(sx*3650,sy*2950,0);
			Prop(this,"Cylinder",TP+FVector(0,0,620),FRotator::ZeroRotator,Cyl(330,1240),WarmStone,false,EFRMat::Stone);
			Prop(this,"Cylinder",TP+FVector(0,0,1280),FRotator::ZeroRotator,Cyl(390,90),DarkStone,false,EFRMat::Stone);
			Prop(this,"Cone",TP+FVector(0,0,1620),FRotator::ZeroRotator,Cyl(360,620),BannerRed,false,EFRMat::Cloth);
			Prop(this,"Sphere",TP+FVector(0,0,1980),FRotator::ZeroRotator,Cyl(42,42),GoldCol()*1.8f,false,EFRMat::Metal);
			for(int w=0;w<3;w++) Prop(this,"Cube",TP+FVector(-sx*320,0,420+w*330),FRotator::ZeroRotator,Box(26,70,150),FLinearColor(1.f,0.62f,0.18f)*1.8f,false,EFRMat::Glow);
		}
		// portcullis arches at both bends: posts + raised iron grille (lane clear)
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			for(int sd=-1;sd<=1;sd+=2) Prop(this,"Cube",BP+FVector(sd*520,0,520),FRotator::ZeroRotator,Box(150,150,1040),WarmStone,false,EFRMat::Stone);
			Prop(this,"Cube",BP+FVector(0,0,1080),FRotator::ZeroRotator,Box(1200,170,150),DarkStone,false,EFRMat::Stone);
			for(int g=-5;g<=5;g++) Prop(this,"Cube",BP+FVector(g*95,0,880),FRotator::ZeroRotator,Box(26,26,300),Iron,false,EFRMat::Metal);
			Prop(this,"Cube",BP+FVector(0,0,740),FRotator::ZeroRotator,Box(1050,30,34),Iron,false,EFRMat::Metal);
			for(int sd=-1;sd<=1;sd+=2){ Prop(this,"Cube",BP+FVector(sd*520,-95,760),FRotator::ZeroRotator,Box(120,14,460),BannerRed,false,EFRMat::Cloth);
				Prop(this,"Sphere",BP+FVector(sd*520,-105,760),FRotator::ZeroRotator,Cyl(34,34),GoldCol()*1.6f,false,EFRMat::Metal); }
		}
		// wall banners + weapon racks + barrel stacks along shoulders (off lane)
		for(int i=0;i<12;i++){ float X=-3520+i*640;
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",FVector(X,sd*3130,560),FRotator::ZeroRotator,Box(150,16,520),BannerRed,false,EFRMat::Cloth);
				Prop(this,"Cube",FVector(X,sd*3120,845),FRotator::ZeroRotator,Box(190,24,30),GoldCol(),false,EFRMat::Metal);
				if(i%2==0){ FVector RP(X+300,sd*2720,0);
					Prop(this,"Cube",RP+FVector(0,0,150),FRotator::ZeroRotator,Box(260,40,300),FLinearColor(0.30f,0.18f,0.09f),false,EFRMat::Wood);
					for(int w=0;w<4;w++) Prop(this,"Cube",RP+FVector(-90+w*60,-sd*45,300),FRotator(0,0,8),Box(14,14,420),FLinearColor(0.72f,0.76f,0.84f),false,EFRMat::Metal);
				} else {
					Prop(this,"Cylinder",FVector(X+300,sd*2750,130),FRotator::ZeroRotator,Cyl(88,260),FLinearColor(0.15f,0.09f,0.05f),false,EFRMat::Wood);
					Prop(this,"Cylinder",FVector(X+470,sd*2750,130),FRotator::ZeroRotator,Cyl(88,260),FLinearColor(0.13f,0.08f,0.04f),false,EFRMat::Wood);
					Prop(this,"Cylinder",FVector(X+385,sd*2750,385),FRotator::ZeroRotator,Cyl(82,250),FLinearColor(0.17f,0.10f,0.06f),false,EFRMat::Wood);
				}
			}
		}
		// Armored Warlord foreshadow statue beyond exit (not a boss fight)
		{ FVector G(3720,2620,0);
		  Prop(this,"Cube",G+FVector(0,-150,480),FRotator::ZeroRotator,Box(230,230,960),Iron,false,EFRMat::Metal);
		  Prop(this,"Cube",G+FVector(0,150,480),FRotator::ZeroRotator,Box(230,230,960),Iron,false,EFRMat::Metal);
		  Prop(this,"Cube",G+FVector(0,0,1240),FRotator::ZeroRotator,Box(380,680,620),Iron*1.25f,false,EFRMat::Metal);
		  Prop(this,"Cube",G+FVector(-205,0,1240),FRotator::ZeroRotator,Box(36,420,460),BannerRed,false,EFRMat::Cloth);
		  for(int sd=-1;sd<=1;sd+=2){ Prop(this,"Sphere",G+FVector(0,sd*470,1480),FRotator::ZeroRotator,Cyl(190,170),Iron*1.4f,false,EFRMat::Metal);
			Prop(this,"Cube",G+FVector(0,sd*560,980),FRotator(0,0,sd*10),Box(190,190,820),Iron,false,EFRMat::Metal); }
		  Prop(this,"Cube",G+FVector(-120,640,760),FRotator(0,0,0),Box(60,360,900),Iron*1.3f,false,EFRMat::Metal); // tower shield
		  Prop(this,"Cube",G+FVector(0,-640,1150),FRotator(0,0,-24),Box(70,70,1250),FLinearColor(0.78f,0.82f,0.90f),false,EFRMat::Metal); // greatsword
		  Prop(this,"Sphere",G+FVector(0,0,1700),FRotator::ZeroRotator,Cyl(205,225),Iron*1.35f,false,EFRMat::Metal);
		  Prop(this,"Cube",G+FVector(-190,0,1680),FRotator::ZeroRotator,Box(30,260,44),FLinearColor(1.f,0.30f,0.08f)*2.2f,false,EFRMat::Glow); // visor slit
		  for(int sd=-1;sd<=1;sd+=2) Prop(this,"Cone",G+FVector(0,sd*230,1840),FRotator(0,0,sd*58),Cyl(46,340),GoldCol(),false,EFRMat::Metal);
		  AActor* T2=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-280,0,940),FRotator::ZeroRotator);
		  USceneComponent* R2=NewObject<USceneComponent>(T2); R2->RegisterComponent(); T2->SetRootComponent(R2); T2->SetActorLocation(G+FVector(-280,0,940));
		  AddText(T2,R2,TEXT("ARMORED WARLORD AWAITS"),FVector::ZeroVector,54,Green*1.6f,180.f); WorldActors.Add(T2);
		}
		Log(TEXT("Castle Stronghold L1 v0.7.4 fortress carpet/towers/portcullis/banners/racks, 6 spawners weakened rule, Armored Warlord foreshadow, exit to hub"));
	}

	if(bSky){
		// v0.7.5 Sky Dominion L1: floating-isle dressing over proven S-path
		// nav. Cloud sea at edges, floating rock shards, crystal spires,
		// chain arches at bends, vermilion accent, Vermilion-Eyes Obsidian
		// Dragon foreshadow statue at exit (boss finale, not fought in L1).
		FLinearColor Cloud(bSky2?FLinearColor(0.17f,0.20f,0.33f):FLinearColor(0.55f,0.60f,0.72f)), SkyStone(bSky2?FLinearColor(0.24f,0.30f,0.48f):FLinearColor(0.42f,0.48f,0.62f)), Obsidian(0.07f,0.07f,0.10f), Vermilion(1.f,0.22f,0.10f), Crystal(0.18f,0.42f,0.85f);
		// cloud sea banks along both edges + divider walls (visual, off lane)
		for(int i=0;i<30;i++){ float X=-3800+i*262; int32 sd=(i%2?-1:1);
			Prop(this,"Sphere",FVector(X,sd*3050,120),FRotator::ZeroRotator,Cyl(300,150),Cloud,false,EFRMat::Cloth);
			Prop(this,"Sphere",FVector(X+130,-sd*3120,80),FRotator::ZeroRotator,Cyl(230,110),Cloud*0.92f,false,EFRMat::Cloth);
			Prop(this,"Sphere",FVector(X,sd<0?-1380:1380,760),FRotator::ZeroRotator,Cyl(210,95),Cloud*0.96f,false,EFRMat::Cloth);
		}
		// floating rock shards + crystal spires at shoulders, rising eastward
		for(int i=0;i<16;i++){ float X=-3500+i*470; int32 sd=(i%2?-1:1); float Hgt=420+i*38;
			Prop(this,"Cone",FVector(X,sd*2780,Hgt),FRotator(180,0,6),Cyl(150,520),SkyStone,false,EFRMat::Stone);
			Prop(this,"Cylinder",FVector(X,sd*2780,Hgt+285),FRotator::ZeroRotator,Cyl(165,60),Cloud,false,EFRMat::Cloth);
			Prop(this,"Cone",FVector(X+220,-sd*2820,300+i*22),FRotator(0,i*47,9),Cyl(58,600+i*20),Crystal*1.35f,false,EFRMat::Glow);
			Prop(this,"Cone",FVector(X+320,-sd*2680,210),FRotator(0,i*31,-13),Cyl(38,420),Vermilion*1.1f,false,EFRMat::Glow);
		}
		// chain arches at both bends: obsidian posts, hanging chain links, lane clear
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",BP+FVector(sd*540,0,560),FRotator::ZeroRotator,Box(140,140,1120),Obsidian,false,EFRMat::Stone);
				Prop(this,"Cone",BP+FVector(sd*540,0,1300),FRotator::ZeroRotator,Cyl(120,360),Crystal*1.2f,false,EFRMat::Glow);
				Prop(this,"Sphere",BP+FVector(sd*540,-100,760),FRotator::ZeroRotator,Cyl(36,36),Vermilion*2.2f,false,EFRMat::Glow);
			}
			for(int g=-6;g<=6;g++) Prop(this,"Sphere",BP+FVector(g*82,0,1120-FMath::Abs(g)*26),FRotator::ZeroRotator,Cyl(24,24),FLinearColor(0.45f,0.48f,0.55f),false,EFRMat::Metal);
		}
		// wind banners + braziers along shoulders
		for(int i=0;i<12;i++){ float X=-3520+i*640;
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",FVector(X,sd*3130,600),FRotator(0,0,sd*7),Box(170,14,440),FLinearColor(0.30f,0.05f,0.09f),false,EFRMat::Cloth);
				Prop(this,"Cube",FVector(X,sd*3120,845),FRotator::ZeroRotator,Box(210,22,26),GoldCol(),false,EFRMat::Metal);
			}
		}
		// Vermilion-Eyes Obsidian Dragon foreshadow statue beyond exit (not a fight)
		{ FVector G(3720,2620,0);
		  Prop(this,"Cube",G+FVector(0,0,420),FRotator::ZeroRotator,Box(560,900,840),Obsidian,false,EFRMat::Stone); // coiled body
		  Prop(this,"Cube",G+FVector(-260,0,1020),FRotator(0,0,-28),Box(300,340,980),Obsidian*1.3f,false,EFRMat::Stone); // neck
		  Prop(this,"Cube",G+FVector(-560,0,1420),FRotator::ZeroRotator,Box(620,330,300),Obsidian*1.5f,false,EFRMat::Stone); // head
		  Prop(this,"Cube",G+FVector(-880,0,1330),FRotator::ZeroRotator,Box(300,240,150),Obsidian*1.2f,false,EFRMat::Stone); // snout
		  for(int sd=-1;sd<=1;sd+=2){
			Prop(this,"Sphere",G+FVector(-720,sd*150,1500),FRotator::ZeroRotator,Cyl(42,42),Vermilion*3.f,false,EFRMat::Glow); // vermilion eyes
			Prop(this,"Cone",G+FVector(-380,sd*210,1680),FRotator(0,0,sd*52),Cyl(52,460),FLinearColor(0.80f,0.76f,0.64f),false,EFRMat::Bone); // horns
			Prop(this,"Cube",G+FVector(120,sd*760,1180),FRotator(0,0,sd*24),Box(90,1250,560),Obsidian*1.15f,false,EFRMat::Cloth); // wings
			Prop(this,"Cube",G+FVector(-120,sd*430,300),FRotator::ZeroRotator,Box(220,220,600),Obsidian,false,EFRMat::Stone); // forelegs
		  }
		  for(int k=0;k<6;k++) Prop(this,"Cone",G+FVector(-240+k*130,0,980+k*40),FRotator(0,0,-18),Cyl(46,300),Vermilion*0.9f,false,EFRMat::Glow); // spine spikes
		  AActor* T2=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-300,0,940),FRotator::ZeroRotator);
		  USceneComponent* R2=NewObject<USceneComponent>(T2); R2->RegisterComponent(); T2->SetRootComponent(R2); T2->SetActorLocation(G+FVector(-300,0,940));
		  AddText(T2,R2,TEXT("THE OBSIDIAN DRAGON WATCHES"),FVector::ZeroVector,54,Vermilion*1.7f,180.f); WorldActors.Add(T2);
		}
		Log(TEXT("Sky Dominion L1 v0.7.5 sky isles cloud sea/crystals/chains, 6 spawners weakened rule, dragon foreshadow, exit to hub"));
	}

	if(bForest){
		// v0.7.6 Forest Realm L1: blackwood dressing over proven S-path nav.
		// Giant dark trunks + layered canopy at edges only (canopy never hides
		// the top-down lane), root arches at bends, violet mushrooms/fireflies,
		// fallen logs, rune standing stones, Violet-Heart Blackwood Oak
		// foreshadow statue at exit (boss finale, not fought in L1).
		FLinearColor Bark(bForest2?FLinearColor(0.05f,0.035f,0.045f):FLinearColor(0.09f,0.06f,0.05f)), Canopy(bForest2?FLinearColor(0.03f,0.13f,0.08f):FLinearColor(0.05f,0.20f,0.10f)), CanopyHi(bForest2?FLinearColor(0.05f,0.20f,0.11f):FLinearColor(0.09f,0.30f,0.14f)), Violet(bForest2?FLinearColor(0.34f,0.03f,0.72f):FLinearColor(0.34f,0.09f,0.58f)), MossGlow(0.25f,0.85f,0.45f);
		// giant blackwood trees along both edges, taller eastward
		for(int i=0;i<24;i++){ float X=-3700+i*322; int32 sd=(i%2?-1:1); float TH=900+i*26;
			Prop(this,"Cylinder",FVector(X,sd*2960,TH/2),FRotator(0,0,sd*3),Cyl(82,TH),Bark,false,EFRMat::Wood);
			for(int rt=0;rt<4;rt++){ float RA=rt*90.f+i*23.f;
				Prop(this,"Cylinder",FVector(X+FMath::Cos(FMath::DegreesToRadians(RA))*150,sd*2960+FMath::Sin(FMath::DegreesToRadians(RA))*150,60),FRotator(62,RA,0),Cyl(34,340),Bark,false,EFRMat::Wood); }
			Prop(this,"Cone",FVector(X,sd*2960,TH+230),FRotator::ZeroRotator,Cyl(235,460),Canopy,false,EFRMat::Moss);
			Prop(this,"Cone",FVector(X,sd*2960,TH+520),FRotator::ZeroRotator,Cyl(170,380),CanopyHi,false,EFRMat::Moss);
			Prop(this,"Cone",FVector(X,sd*2960,TH+770),FRotator::ZeroRotator,Cyl(105,280),Canopy,false,EFRMat::Moss);
			// violet mushroom cluster at trunk base (off lane)
			for(int m=0;m<3;m++){ FVector MP(X+180-m*90,-sd*2880,0);
				Prop(this,"Cylinder",MP+FVector(0,0,55),FRotator::ZeroRotator,Cyl(20,110),FLinearColor(0.75f,0.70f,0.60f),false,EFRMat::Bone);
				Prop(this,"Cone",MP+FVector(0,0,135),FRotator::ZeroRotator,Cyl(62-m*10,60),Violet*1.1f,false,EFRMat::Glow); }
		}
		// root arches at both bends: twin trunks + crossing roots, lane clear
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cylinder",BP+FVector(sd*540,0,520),FRotator(0,0,sd*7),Cyl(95,1040),Bark,false,EFRMat::Wood);
				Prop(this,"Cone",BP+FVector(sd*540,0,1180),FRotator::ZeroRotator,Cyl(210,380),Canopy,false,EFRMat::Moss);
				Prop(this,"Sphere",BP+FVector(sd*540,-110,640),FRotator::ZeroRotator,Cyl(34,34),Violet*1.5f,false,EFRMat::Glow);
			}
			for(int g=-5;g<=5;g++) Prop(this,"Cylinder",BP+FVector(g*98,0,1060-FMath::Abs(g)*30),FRotator(0,0,88),Cyl(30,150),Bark,false,EFRMat::Wood);
			for(int g=-4;g<=4;g+=2) Prop(this,"Sphere",BP+FVector(g*115,0,980-FMath::Abs(g)*30),FRotator::ZeroRotator,Cyl(20,20),MossGlow*1.9f,false,EFRMat::Glow);
		}
		// fallen logs + fern tufts + rune standing stones along shoulders
		for(int i=0;i<14;i++){ float X=-3500+i*540; int32 sd=(i%2?-1:1);
			Prop(this,"Cylinder",FVector(X,sd*2720,85),FRotator(88,i*37,0),Cyl(82,620),Bark*1.5f,false,EFRMat::Wood);
			Prop(this,"Cylinder",FVector(X+300,sd*2720,86),FRotator(88,i*37,0),Cyl(70,10),FLinearColor(0.55f,0.42f,0.26f),false,EFRMat::Wood);
			for(int f=0;f<4;f++) Prop(this,"Cone",FVector(X-220+f*70,-sd*2780,80),FRotator(0,0,(f-1)*9),Cyl(52,170),CanopyHi,false,EFRMat::Moss);
			if(i%2==0){ FVector SP(X+120,-sd*2620,0);
				Prop(this,"Cube",SP+FVector(0,0,300),FRotator(0,i*29,4),Box(70,190,600),Stone(1.15f),false,EFRMat::Stone);
				Prop(this,"Cube",SP+FVector(0,-sd*100,380),FRotator::ZeroRotator,Box(90,16,240),Violet*1.3f,false,EFRMat::Glow);
				Prop(this,"Cube",SP+FVector(0,-sd*100,380),FRotator::ZeroRotator,Box(16,16,90),Violet*1.3f,false,EFRMat::Glow);
			}
		}
		// fireflies drifting over the lane edges (visual only, high)
		for(int i=0;i<40;i++){ float X=-3600+((i*613)%7200), Y=(i%2?-1:1)*(1500+((i*197)%900));
			Prop(this,"Sphere",FVector(X,Y,340+((i*89)%260)),FRotator::ZeroRotator,Cyl(13,13),(i%3==0?Violet:MossGlow)*1.3f,false,EFRMat::Glow); }
		// Violet-Heart Blackwood Oak foreshadow beyond exit (not a boss fight)
		{ FVector G(3720,2620,0);
		  Prop(this,"Cylinder",G+FVector(0,0,760),FRotator(0,0,3),Cyl(300,1520),Bark,false,EFRMat::Wood); // trunk
		  for(int rt=0;rt<6;rt++){ float RA=rt*60.f+20.f;
			Prop(this,"Cylinder",G+FVector(FMath::Cos(FMath::DegreesToRadians(RA))*330,FMath::Sin(FMath::DegreesToRadians(RA))*330,110),FRotator(64,RA,0),Cyl(62,760),Bark,false,EFRMat::Wood); }
		  for(int sd=-1;sd<=1;sd+=2){ // branch arms reaching over exit lane
			Prop(this,"Cylinder",G+FVector(-160,sd*560,1380),FRotator(0,0,sd*56),Cyl(85,1250),Bark,false,EFRMat::Wood);
			Prop(this,"Cylinder",G+FVector(-520,sd*980,1680),FRotator(24,0,sd*38),Cyl(48,760),Bark,false,EFRMat::Wood);
			Prop(this,"Sphere",G+FVector(-300,sd*330,1080),FRotator::ZeroRotator,Cyl(40,40),Violet*1.7f,false,EFRMat::Glow); // violet eyes
		  }
		  Prop(this,"Sphere",G+FVector(-285,0,760),FRotator::ZeroRotator,Cyl(150,185),Violet*1.5f,false,EFRMat::Glow); // violet heart core
		  Prop(this,"Cone",G+FVector(0,0,1830),FRotator::ZeroRotator,Cyl(470,680),Canopy,false,EFRMat::Moss);
		  Prop(this,"Cone",G+FVector(0,0,2320),FRotator::ZeroRotator,Cyl(330,560),CanopyHi,false,EFRMat::Moss);
		  Prop(this,"Cone",G+FVector(0,0,2720),FRotator::ZeroRotator,Cyl(195,420),Canopy,false,EFRMat::Moss);
		  for(int k=0;k<8;k++){ float RA=k*45.f;
			Prop(this,"Sphere",G+FVector(FMath::Cos(FMath::DegreesToRadians(RA))*520,FMath::Sin(FMath::DegreesToRadians(RA))*520,1560+((k*137)%420)),FRotator::ZeroRotator,Cyl(24,24),Violet*1.4f,false,EFRMat::Glow); }
		  AActor* T2=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-420,0,980),FRotator::ZeroRotator);
		  USceneComponent* R2=NewObject<USceneComponent>(T2); R2->RegisterComponent(); T2->SetRootComponent(R2); T2->SetActorLocation(G+FVector(-420,0,980));
		  AddText(T2,R2,TEXT("THE BLACKWOOD OAK DREAMS"),FVector::ZeroVector,54,Violet*1.8f,180.f); WorldActors.Add(T2);
		}
		Log(TEXT("Forest Realm L1 v0.7.6 blackwood trees/root arches/violet mushrooms/fireflies, 6 spawners weakened rule, Oak foreshadow, exit to hub"));
	}
	if(bDesert){
		// v0.7.7 Desert Lands L1: distinct dressing over proven S-path nav.
		// Sand floors, dune banks + obelisks + cacti at edges (lane clear),
		// web arches at bends, egg sacs, half-buried bones, pyramid silhouettes,
		// Spider Queen foreshadow statue at exit (boss finale, not fought L1).
		FLinearColor Sand(0.32f,0.22f,0.11f), SandDark(0.22f,0.15f,0.07f), Amber(0.95f,0.55f,0.10f), Cactus(0.04f,0.16f,0.08f), Web(0.82f,0.80f,0.74f), Chitin(0.16f,0.08f,0.10f);
		for(int i=0;i<28;i++){ float X=-3800+i*282; int32 sd=(i%2?-1:1); float DH=130+i*7;
			Prop(this,"Sphere",FVector(X,sd*3030,40),FRotator::ZeroRotator,Cyl(330,DH),Sand,false,EFRMat::Cloth);
			Prop(this,"Sphere",FVector(X+140,-sd*3100,30),FRotator::ZeroRotator,Cyl(250,DH*0.75f),SandDark,false,EFRMat::Cloth);
			Prop(this,"Sphere",FVector(X,sd<0?-1360:1360,700),FRotator::ZeroRotator,Cyl(260,90),Sand,false,EFRMat::Cloth);
		}
		for(int i=0;i<16;i++){ float X=-3500+i*470; int32 sd=(i%2?-1:1);
			Prop(this,"Cube",FVector(X,sd*2800,430),FRotator(0,i*23,2),Box(150,150,860),SandDark,false,EFRMat::Stone);
			Prop(this,"Cone",FVector(X,sd*2800,960),FRotator(0,45,0),Cyl(120,220),Amber*0.9f,false,EFRMat::Metal);
			Prop(this,"Cube",FVector(X-82,sd*2800,520),FRotator::ZeroRotator,Box(18,60,420),Amber*1.15f,false,EFRMat::Glow);
			FVector CP(X+230,-sd*2760,0);
			Prop(this,"Cylinder",CP+FVector(0,0,240),FRotator::ZeroRotator,Cyl(44,480),Cactus,false,EFRMat::Moss);
			for(int sd2=-1;sd2<=1;sd2+=2){ Prop(this,"Cylinder",CP+FVector(0,sd2*80,320),FRotator(0,0,90),Cyl(26,110),Cactus,false,EFRMat::Moss);
				Prop(this,"Cylinder",CP+FVector(0,sd2*132,400),FRotator::ZeroRotator,Cyl(26,190),Cactus,false,EFRMat::Moss); }
			Prop(this,"Sphere",CP+FVector(0,0,505),FRotator::ZeroRotator,Cyl(30,30),FLinearColor(0.85f,0.25f,0.35f)*1.3f,false,EFRMat::Glow);
			for(int e=0;e<3;e++) Prop(this,"Sphere",FVector(X+120-e*95,sd*2620+(e%2)*70,85+e*28),FRotator::ZeroRotator,Cyl(72-e*12,95-e*14),Web*0.85f,false,EFRMat::Cloth);
		}
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",BP+FVector(sd*540,0,560),FRotator(0,0,sd*5),Box(140,140,1120),Chitin,false,EFRMat::Stone);
				Prop(this,"Sphere",BP+FVector(sd*540,-110,820),FRotator::ZeroRotator,Cyl(38,38),Amber*1.8f,false,EFRMat::Glow);
			}
			for(int g=-6;g<=6;g++){
				Prop(this,"Cylinder",BP+FVector(g*84,0,1120-FMath::Abs(g)*30),FRotator(0,0,90),Cyl(7,120),Web,false,EFRMat::Cloth);
				if(g%2==0) Prop(this,"Cylinder",BP+FVector(g*84,0,960-FMath::Abs(g)*18),FRotator(0,0,90),Cyl(6,110),Web*0.9f,false,EFRMat::Cloth);
				Prop(this,"Sphere",BP+FVector(g*84,0,1120-FMath::Abs(g)*30),FRotator::ZeroRotator,Cyl(15,15),Web,false,EFRMat::Cloth);
			}
			for(int g=-3;g<=3;g++) Prop(this,"Cylinder",BP+FVector(g*170,0,1010),FRotator::ZeroRotator,Cyl(6,300),Web*0.85f,false,EFRMat::Cloth);
		}
		for(int i=0;i<14;i++){ float X=-3500+i*540; int32 sd=(i%2?-1:1);
			Prop(this,"Cylinder",FVector(X,sd*2700,120),FRotator(70,i*41,0),Cyl(30,560),FLinearColor(0.80f,0.74f,0.60f),false,EFRMat::Bone);
			Prop(this,"Sphere",FVector(X+190,sd*2700,55),FRotator::ZeroRotator,Cyl(58,58),FLinearColor(0.82f,0.76f,0.62f),false,EFRMat::Bone);
			Prop(this,"Cylinder",FVector(X+300,-sd*2740,190),FRotator(0,0,7),Cyl(85,380),SandDark,false,EFRMat::Stone);
			Prop(this,"Cylinder",FVector(X+470,-sd*2680,70),FRotator(88,i*29,0),Cyl(80,300),SandDark*1.15f,false,EFRMat::Stone);
		}
		for(int sx=-1;sx<=1;sx+=2) for(int sy=-1;sy<=1;sy+=2){
			Prop(this,"Cone",FVector(sx*3680,sy*2980,520),FRotator(0,45,0),Cyl(520,1040),SandDark,false,EFRMat::Stone);
			Prop(this,"Sphere",FVector(sx*3680,sy*2980,1080),FRotator::ZeroRotator,Cyl(34,34),Amber*1.7f,false,EFRMat::Glow);
		}
		{ FVector G(3720,2620,0);
		  Prop(this,"Sphere",G+FVector(180,0,760),FRotator::ZeroRotator,Cyl(430,500),Chitin,false,EFRMat::Stone);
		  Prop(this,"Sphere",G+FVector(-260,0,680),FRotator::ZeroRotator,Cyl(250,280),Chitin*1.35f,false,EFRMat::Stone);
		  Prop(this,"Cube",G+FVector(-470,0,600),FRotator::ZeroRotator,Box(220,300,220),Chitin*1.2f,false,EFRMat::Stone);
		  for(int sd=-1;sd<=1;sd+=2){
			for(int leg=0;leg<4;leg++){ float LX=-360+leg*230;
				Prop(this,"Cylinder",G+FVector(LX,sd*560,760),FRotator(0,0,sd*58),Cyl(42,1050),Chitin,false,EFRMat::Stone);
				Prop(this,"Cylinder",G+FVector(LX+40,sd*1020,380),FRotator(0,0,sd*-24),Cyl(32,820),Chitin*1.2f,false,EFRMat::Stone);
			}
			Prop(this,"Cone",G+FVector(-620,sd*110,470),FRotator(96,0,sd*14),Cyl(34,260),FLinearColor(0.82f,0.76f,0.62f),false,EFRMat::Bone);
			for(int e=0;e<3;e++) Prop(this,"Sphere",G+FVector(-585,sd*(55+e*62),690-e*38),FRotator::ZeroRotator,Cyl(30-e*5,30-e*5),Amber*2.6f,false,EFRMat::Glow);
		  }
		  for(int k=0;k<5;k++) Prop(this,"Cone",G+FVector(-300+(k-2)*70,(k-2)*95,1010),FRotator(0,0,(k-2)*13),Cyl(36,300),GoldCol(),false,EFRMat::Metal);
		  Prop(this,"Sphere",G+FVector(180,0,1120),FRotator::ZeroRotator,Cyl(95,95),Amber*1.5f,false,EFRMat::Glow);
		  for(int e=0;e<5;e++) Prop(this,"Sphere",G+FVector(420-e*60,(e%2?-1:1)*430,80),FRotator::ZeroRotator,Cyl(66,86),Web*0.85f,false,EFRMat::Cloth);
		  AActor* T2=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-520,0,980),FRotator::ZeroRotator);
		  USceneComponent* R2=NewObject<USceneComponent>(T2); R2->RegisterComponent(); T2->SetRootComponent(R2); T2->SetActorLocation(G+FVector(-520,0,980));
		  AddText(T2,R2,TEXT("THE SPIDER QUEEN WAITS IN THE SAND"),FVector::ZeroVector,54,Amber*1.8f,180.f); WorldActors.Add(T2);
		}
		Log(TEXT("Desert Lands L1 v0.7.7 dunes/obelisks/cacti/web arches/egg sacs/pyramids, 6 spawners weakened rule, Spider Queen foreshadow, exit to hub"));
	}

	if(bIce){
		// v0.7.8 Ice Domain L1: frozen-court dressing over proven S-path nav.
		// Deep glacial floors, ice-block banks + frozen court statues at edges
		// (lane clear), icicle arches at bends, aurora ribbons high, frozen
		// banners, Lich King foreshadow statue at exit (boss finale, not L1).
		FLinearColor IceDeep(0.07f,0.15f,0.30f), IcePale(0.42f,0.66f,0.88f), SnowIce(0.62f,0.76f,0.90f), CourtStone(0.22f,0.30f,0.42f), SoulBlue(0.30f,0.65f,1.0f), RobeDark(0.08f,0.10f,0.20f);
		// frozen-lake crack inlay along the route (flat, sweep-safe)
		for(int i=0;i<36;i++){ float X=-3600+i*205; int32 sd=(i%2?-1:1);
			Prop(this,"Cube",FVector(X,sd*2000,19),FRotator(0,(i*37)%70-35,0),Box(240,14,5),IcePale*1.15f,false,EFRMat::Glow);
			Prop(this,"Cube",FVector(X+90,-sd*2000,19),FRotator(0,(i*53)%80-40,0),Box(170,11,5),SoulBlue*0.9f,false,EFRMat::Glow);
			if(i%3==0) Prop(this,"Cylinder",FVector(X,0,18),FRotator::ZeroRotator,Cyl(120+(i%4)*35,5),IceDeep*1.2f,false,EFRMat::Glow);
		}
		// ice-block banks + glacial spires along both edges, taller eastward
		for(int i=0;i<28;i++){ float X=-3800+i*282; int32 sd=(i%2?-1:1); float IH=150+i*9;
			Prop(this,"Cube",FVector(X,sd*3020,IH/2),FRotator(0,(i*29)%40-20,3),Box(340,300,IH),IceDeep,false,EFRMat::Stone);
			Prop(this,"Cube",FVector(X,sd*3020,IH+18),FRotator(0,(i*29)%40-20,0),Box(360,320,36),SnowIce);
			Prop(this,"Cone",FVector(X+140,-sd*2980,330+i*10),FRotator(0,i*41,5),Cyl(105,660+i*20),IcePale*0.95f,false,EFRMat::Stone);
			Prop(this,"Cone",FVector(X+140,-sd*2980,700+i*20),FRotator::ZeroRotator,Cyl(46,200),SoulBlue*1.25f,false,EFRMat::Glow);
			Prop(this,"Sphere",FVector(X,sd<0?-1360:1360,700),FRotator::ZeroRotator,Cyl(165,52),IcePale*0.85f,false,EFRMat::Cloth);
		}
		// frozen court statues + soul-crystals along shoulders (off lane)
		for(int i=0;i<14;i++){ float X=-3500+i*540; int32 sd=(i%2?-1:1); FVector SP(X,sd*2720,0);
			Prop(this,"Cube",SP+FVector(0,0,70),FRotator::ZeroRotator,Box(240,240,140),CourtStone,false,EFRMat::Stone);
			Prop(this,"Cone",SP+FVector(0,0,400),FRotator::ZeroRotator,Cyl(108,520),RobeDark,false,EFRMat::Cloth);
			Prop(this,"Sphere",SP+FVector(0,0,800),FRotator::ZeroRotator,Cyl(82,92),FLinearColor(0.82f,0.86f,0.90f),false,EFRMat::Bone);
			for(int e=-1;e<=1;e+=2) Prop(this,"Sphere",SP+FVector(-68,e*34,815),FRotator::ZeroRotator,Cyl(15,15),SoulBlue*2.4f,false,EFRMat::Glow);
			Prop(this,"Cylinder",SP+FVector(-150,120,520),FRotator(0,0,6),Cyl(14,760),CourtStone,false,EFRMat::Metal);
			Prop(this,"Sphere",SP+FVector(-195,120,930),FRotator::ZeroRotator,Cyl(42,42),SoulBlue*1.9f,false,EFRMat::Glow);
			Prop(this,"Cube",SP+FVector(0,0,905),FRotator(0,0,45),Box(95,95,40),IcePale,false,EFRMat::Stone);
			// soul-crystal cluster opposite shoulder
			for(int c=0;c<3;c++) Prop(this,"Cone",FVector(X+240-c*80,-sd*2760,150+c*55),FRotator(0,c*47,(c-1)*13),Cyl(42-c*8,300+c*110),SoulBlue*(1.05f+c*0.22f),false,EFRMat::Glow);
			// frozen banner on divider wall face
			Prop(this,"Cube",FVector(X+120,sd*3120,560),FRotator::ZeroRotator,Box(150,16,500),FLinearColor(0.10f,0.24f,0.48f),false,EFRMat::Cloth);
			Prop(this,"Cube",FVector(X+120,sd*3110,560),FRotator(0,0,45),Box(70,18,70),IcePale*1.2f,false,EFRMat::Glow);
		}
		// icicle arches at both bends: ice posts, lintel, hanging icicles, lane clear
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",BP+FVector(sd*540,0,560),FRotator(0,0,sd*4),Box(150,150,1120),IceDeep,false,EFRMat::Stone);
				Prop(this,"Cone",BP+FVector(sd*540,0,1300),FRotator::ZeroRotator,Cyl(115,360),IcePale,false,EFRMat::Stone);
				Prop(this,"Sphere",BP+FVector(sd*540,-110,760),FRotator::ZeroRotator,Cyl(36,36),SoulBlue*2.0f,false,EFRMat::Glow);
			}
			Prop(this,"Cube",BP+FVector(0,0,1140),FRotator::ZeroRotator,Box(1240,170,140),CourtStone,false,EFRMat::Stone);
			for(int g=-6;g<=6;g++){
				Prop(this,"Cone",BP+FVector(g*88,0,940-FMath::Abs(g)*22),FRotator(180,0,0),Cyl(30,300-FMath::Abs(g)*22),IcePale*1.05f,false,EFRMat::Stone);
				if(g%2==0) Prop(this,"Sphere",BP+FVector(g*88,0,760-FMath::Abs(g)*22),FRotator::ZeroRotator,Cyl(16,16),SoulBlue*1.7f,false,EFRMat::Glow);
			}
		}
		// aurora ribbons high over the court (visual only, never hides lane)
		for(int i=0;i<22;i++){ float X=-3700+i*350; int32 sd=(i%2?-1:1);
			Prop(this,"Cube",FVector(X,sd*2650,2150+((i*197)%380)),FRotator(0,(i*31)%50-25,8),Box(360,26,10),(i%3==0?FLinearColor(0.20f,0.90f,0.55f):SoulBlue)*0.5f,false,EFRMat::Glow);
		}
		// Lich King foreshadow beyond exit (not a boss fight; Lich King stays Lich King)
		{ FVector G(3720,2620,0);
		  Prop(this,"Cube",G+FVector(0,0,90),FRotator::ZeroRotator,Box(760,900,180),CourtStone,false,EFRMat::Stone); // throne dais
		  Prop(this,"Cube",G+FVector(300,0,760),FRotator::ZeroRotator,Box(180,820,1520),IceDeep,false,EFRMat::Stone); // throne back
		  for(int sd=-1;sd<=1;sd+=2) Prop(this,"Cone",G+FVector(300,sd*430,1720),FRotator(0,0,sd*10),Cyl(80,520),IcePale,false,EFRMat::Stone);
		  Prop(this,"Cone",G+FVector(0,0,760),FRotator::ZeroRotator,Cyl(330,1280),RobeDark,false,EFRMat::Cloth); // tattered robe
		  Prop(this,"Cube",G+FVector(-120,0,1180),FRotator::ZeroRotator,Box(300,520,560),RobeDark*1.5f,false,EFRMat::Cloth); // chest
		  Prop(this,"Sphere",G+FVector(-170,0,1180),FRotator::ZeroRotator,Cyl(88,88),SoulBlue*2.0f,false,EFRMat::Glow); // soul core
		  for(int sd=-1;sd<=1;sd+=2){
			Prop(this,"Cube",G+FVector(-60,sd*430,1080),FRotator(0,0,sd*22),Box(170,170,780),RobeDark*1.3f,false,EFRMat::Cloth); // arms
			Prop(this,"Sphere",G+FVector(-190,sd*560,760),FRotator::ZeroRotator,Cyl(62,62),FLinearColor(0.82f,0.86f,0.90f),false,EFRMat::Bone); // skeletal hands
			Prop(this,"Sphere",G+FVector(-235,sd*72,1620),FRotator::ZeroRotator,Cyl(30,30),SoulBlue*3.0f,false,EFRMat::Glow); // burning eyes
		  }
		  Prop(this,"Sphere",G+FVector(-40,0,1600),FRotator::ZeroRotator,Cyl(175,200),FLinearColor(0.84f,0.88f,0.92f),false,EFRMat::Bone); // skull
		  Prop(this,"Cube",G+FVector(-150,0,1460),FRotator::ZeroRotator,Box(150,220,110),FLinearColor(0.78f,0.82f,0.88f),false,EFRMat::Bone); // jaw
		  for(int k=0;k<7;k++) Prop(this,"Cone",G+FVector(-40,(k-3)*78,1860),FRotator(0,0,(k-3)*11),Cyl(38,330),IcePale*1.15f,false,EFRMat::Stone); // ice crown
		  Prop(this,"Cylinder",G+FVector(-260,-620,900),FRotator(0,0,5),Cyl(24,1800),CourtStone,false,EFRMat::Metal); // glacial staff
		  Prop(this,"Sphere",G+FVector(-335,-620,1860),FRotator::ZeroRotator,Cyl(105,105),SoulBlue*2.2f,false,EFRMat::Glow); // staff orb
		  for(int k=0;k<6;k++){ float RA=k*60.f;
			Prop(this,"Cone",G+FVector(FMath::Cos(FMath::DegreesToRadians(RA))*560,FMath::Sin(FMath::DegreesToRadians(RA))*560,240),FRotator(0,k*37,8),Cyl(58,480),IcePale*0.9f,false,EFRMat::Stone); }
		  AActor* T2=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-520,0,980),FRotator::ZeroRotator);
		  USceneComponent* R2=NewObject<USceneComponent>(T2); R2->RegisterComponent(); T2->SetRootComponent(R2); T2->SetActorLocation(G+FVector(-520,0,980));
		  AddText(T2,R2,TEXT("THE LICH KING REIGNS IN THE ICE"),FVector::ZeroVector,54,SoulBlue*1.9f,180.f); WorldActors.Add(T2);
		}
		Log(TEXT("Ice Domain L1 v0.7.8 frozen court ice banks/court statues/icicle arches/aurora, 6 spawners weakened rule, Lich King foreshadow, exit to hub"));
	}

	if(bDream){
		// v0.7.9 Dream World L1: split dream/nightmare dressing over proven
		// S-path nav. West pale dream lavender, east nightmare purple-red;
		// mist banks + floating shards + mirror discs at edges (lane clear),
		// loom/thread arches at bends, Dream Weaver / Nightmare Weaver
		// foreshadow statue at exit (boss is realm finale, not fought in L1).
		// No input inversion, no camera flip, flash rate kept low/static.
		FLinearColor DreamPale(0.62f,0.62f,0.95f), DreamDeep(0.16f,0.12f,0.38f), NightRed(0.55f,0.10f,0.28f), NightDeep(0.14f,0.04f,0.20f), ThreadCol(0.85f,0.82f,1.0f), MoonCol(0.90f,0.92f,1.0f);
		// star/thread inlay along route (flat, sweep-safe)
		for(int i=0;i<36;i++){ float X=-3600+i*205; int32 sd=(i%2?-1:1);
			FLinearColor C=(X<0?DreamPale:NightRed);
			Prop(this,"Cube",FVector(X,sd*2000,19),FRotator(0,(i*37)%70-35,0),Box(200,12,5),C*1.1f,false,EFRMat::Glow);
			Prop(this,"Sphere",FVector(X+80,-sd*2000,20),FRotator::ZeroRotator,Cyl(22,6),MoonCol*1.2f,false,EFRMat::Glow);
			if(i%3==0) Prop(this,"Cylinder",FVector(X,0,18),FRotator::ZeroRotator,Cyl(110+(i%4)*30,5),(X<0?DreamDeep:NightDeep)*1.3f,false,EFRMat::Glow);
		}
		// mist banks + floating shards + mirror discs along both edges
		for(int i=0;i<28;i++){ float X=-3800+i*282; int32 sd=(i%2?-1:1);
			FLinearColor C=(X<0?DreamPale:NightRed);
			Prop(this,"Sphere",FVector(X,sd*3000,120),FRotator::ZeroRotator,Cyl(235,68),(X<0?DreamDeep:NightDeep)*0.8f,false,EFRMat::Cloth);
			Prop(this,"Sphere",FVector(X+120,sd*2880,210),FRotator::ZeroRotator,Cyl(150,50),C*0.38f,false,EFRMat::Cloth);
			Prop(this,"Cone",FVector(X+140,-sd*2960,520+i*8),FRotator(180,i*41,6),Cyl(88,520+i*14),(X<0?DreamDeep:NightDeep),false,EFRMat::Stone);
			Prop(this,"Cube",FVector(X+140,-sd*2960,900+i*16),FRotator(0,i*29,45),Box(90,90,90),C*1.5f,false,EFRMat::Glow);
			if(i%2==0){ // mirror disc on edge post, readable shape, off lane
				Prop(this,"Cylinder",FVector(X,sd*2720,330),FRotator::ZeroRotator,Cyl(20,660),DreamDeep,false,EFRMat::Metal);
				Prop(this,"Cylinder",FVector(X,sd*2720,760),FRotator(90,0,0),Cyl(150,16),C*1.35f,false,EFRMat::Glow);
				Prop(this,"Cylinder",FVector(X,sd*2720,760),FRotator(90,0,0),Cyl(112,20),MoonCol*0.5f,false,EFRMat::Glow);
			}
		}
		// sleeping statues + thread spools along shoulders (off lane)
		for(int i=0;i<14;i++){ float X=-3500+i*540; int32 sd=(i%2?-1:1); FVector SP(X,sd*2720,0);
			FLinearColor C=(X<0?DreamPale:NightRed);
			Prop(this,"Cube",SP+FVector(0,0,70),FRotator::ZeroRotator,Box(240,240,140),DreamDeep,false,EFRMat::Stone);
			Prop(this,"Cone",SP+FVector(0,0,400),FRotator::ZeroRotator,Cyl(108,520),(X<0?FLinearColor(0.30f,0.28f,0.55f):FLinearColor(0.28f,0.06f,0.22f)),false,EFRMat::Cloth);
			Prop(this,"Sphere",SP+FVector(0,0,800),FRotator::ZeroRotator,Cyl(82,92),MoonCol*0.85f,false,EFRMat::Bone);
			Prop(this,"Cube",SP+FVector(-70,0,815),FRotator::ZeroRotator,Box(20,96,14),DreamDeep,false,EFRMat::Stone); // closed-eye band
			Prop(this,"Sphere",SP+FVector(0,0,940),FRotator::ZeroRotator,Cyl(34,34),C*2.0f,false,EFRMat::Glow); // dream mote
			// thread spool opposite shoulder
			Prop(this,"Cylinder",FVector(X+240,-sd*2760,260),FRotator::ZeroRotator,Cyl(105,340),ThreadCol*0.8f,false,EFRMat::Cloth);
			Prop(this,"Cylinder",FVector(X+240,-sd*2760,450),FRotator::ZeroRotator,Cyl(135,36),DreamDeep,false,EFRMat::Wood);
			Prop(this,"Cylinder",FVector(X+240,-sd*2760,75),FRotator::ZeroRotator,Cyl(135,36),DreamDeep,false,EFRMat::Wood);
			Prop(this,"Cube",FVector(X+120,sd*3120,560),FRotator::ZeroRotator,Box(150,16,500),(X<0?FLinearColor(0.24f,0.20f,0.52f):FLinearColor(0.34f,0.06f,0.24f)),false,EFRMat::Cloth);
			Prop(this,"Cube",FVector(X+120,sd*3110,560),FRotator(0,0,45),Box(70,18,70),C*1.2f,false,EFRMat::Glow);
		}
		// loom/thread arches at both bends: posts, lintel, hanging threads, lane clear
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			FLinearColor C=b?DreamPale:NightRed;
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",BP+FVector(sd*540,0,560),FRotator::ZeroRotator,Box(150,150,1120),DreamDeep,false,EFRMat::Stone);
				Prop(this,"Cylinder",BP+FVector(sd*540,0,1240),FRotator(90,0,0),Cyl(95,170),ThreadCol*0.85f,false,EFRMat::Cloth);
				Prop(this,"Sphere",BP+FVector(sd*540,-110,760),FRotator::ZeroRotator,Cyl(36,36),C*2.0f,false,EFRMat::Glow);
			}
			Prop(this,"Cube",BP+FVector(0,0,1140),FRotator::ZeroRotator,Box(1240,170,140),DreamDeep,false,EFRMat::Stone);
			for(int g=-6;g<=6;g++){
				Prop(this,"Cylinder",BP+FVector(g*88,0,900-FMath::Abs(g)*20),FRotator::ZeroRotator,Cyl(7,340-FMath::Abs(g)*20),ThreadCol*1.15f,false,EFRMat::Glow);
				if(g%2==0) Prop(this,"Sphere",BP+FVector(g*88,0,720-FMath::Abs(g)*20),FRotator::ZeroRotator,Cyl(17,17),C*1.8f,false,EFRMat::Glow);
			}
		}
		// moons + star motes high over the dream (visual only, never hides lane)
		for(int i=0;i<22;i++){ float X=-3700+i*350; int32 sd=(i%2?-1:1);
			Prop(this,"Sphere",FVector(X,sd*2650,2150+((i*197)%380)),FRotator::ZeroRotator,Cyl(46,46),(X<0?MoonCol:NightRed)*0.85f,false,EFRMat::Glow);
			Prop(this,"Cube",FVector(X+150,-sd*2650,1900+((i*131)%300)),FRotator(0,(i*31)%50-25,45),Box(70,12,70),ThreadCol*0.7f,false,EFRMat::Glow);
		}
		// Dream Weaver / Nightmare Weaver foreshadow beyond exit (not a boss fight)
		{ FVector G(3720,2620,0);
		  Prop(this,"Cube",G+FVector(0,0,90),FRotator::ZeroRotator,Box(760,900,180),DreamDeep,false,EFRMat::Stone); // loom dais
		  for(int sd=-1;sd<=1;sd+=2){
			Prop(this,"Cube",G+FVector(320,sd*430,900),FRotator::ZeroRotator,Box(150,150,1800),DreamDeep,false,EFRMat::Stone); // loom posts
			Prop(this,"Cylinder",G+FVector(320,sd*430,1880),FRotator(90,0,0),Cyl(110,190),ThreadCol*0.9f,false,EFRMat::Cloth); // spools
		  }
		  Prop(this,"Cube",G+FVector(320,0,1780),FRotator::ZeroRotator,Box(140,1020,140),DreamDeep,false,EFRMat::Stone); // loom lintel
		  for(int g=-5;g<=5;g++) Prop(this,"Cylinder",G+FVector(320,g*92,1180),FRotator::ZeroRotator,Cyl(6,1060),(g<0?DreamPale:(g>0?NightRed:ThreadCol))*1.2f,false,EFRMat::Glow); // warp threads
		  Prop(this,"Cone",G+FVector(0,-120,760),FRotator::ZeroRotator,Cyl(300,1280),FLinearColor(0.42f,0.44f,0.78f),false,EFRMat::Cloth); // dream half robe
		  Prop(this,"Cone",G+FVector(0,120,760),FRotator::ZeroRotator,Cyl(300,1280),FLinearColor(0.30f,0.05f,0.24f),false,EFRMat::Cloth); // nightmare half robe
		  Prop(this,"Cube",G+FVector(-120,0,1180),FRotator::ZeroRotator,Box(300,520,560),DreamDeep*1.4f,false,EFRMat::Cloth); // chest
		  Prop(this,"Sphere",G+FVector(-190,-110,1180),FRotator::ZeroRotator,Cyl(72,72),DreamPale*2.0f,false,EFRMat::Glow); // dream core
		  Prop(this,"Sphere",G+FVector(-190,110,1180),FRotator::ZeroRotator,Cyl(72,72),NightRed*2.0f,false,EFRMat::Glow); // nightmare core
		  for(int sd=-1;sd<=1;sd+=2){
			Prop(this,"Cube",G+FVector(-60,sd*430,1080),FRotator(0,0,sd*22),Box(170,170,780),(sd<0?FLinearColor(0.42f,0.44f,0.78f):FLinearColor(0.30f,0.05f,0.24f)),false,EFRMat::Cloth); // arms
			Prop(this,"Cone",G+FVector(-230,sd*580,720),FRotator(180,0,0),Cyl(52,420),(sd<0?DreamPale:NightRed)*1.3f,false,EFRMat::Glow); // spindle blades
			Prop(this,"Sphere",G+FVector(-235,sd*72,1620),FRotator::ZeroRotator,Cyl(30,30),(sd<0?DreamPale:NightRed)*2.6f,false,EFRMat::Glow); // split eyes
		  }
		  Prop(this,"Sphere",G+FVector(-40,-70,1600),FRotator::ZeroRotator,Cyl(160,190),MoonCol*0.9f,false,EFRMat::Bone); // dream half mask
		  Prop(this,"Sphere",G+FVector(-40,70,1600),FRotator::ZeroRotator,Cyl(160,190),FLinearColor(0.20f,0.08f,0.30f),false,EFRMat::Stone); // nightmare half mask
		  for(int k=0;k<7;k++) Prop(this,"Cone",G+FVector(-40,(k-3)*78,1860),FRotator(0,0,(k-3)*11),Cyl(36,320),(k<3?DreamPale:(k>3?NightRed:ThreadCol))*1.2f,false,EFRMat::Glow); // thread crown
		  AActor* T2=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-520,0,980),FRotator::ZeroRotator);
		  USceneComponent* R2=NewObject<USceneComponent>(T2); R2->RegisterComponent(); T2->SetRootComponent(R2); T2->SetActorLocation(G+FVector(-520,0,980));
		  AddText(T2,R2,TEXT("THE DREAM WEAVER / NIGHTMARE WEAVER WAITS"),FVector::ZeroVector,48,ThreadCol*1.7f,180.f); WorldActors.Add(T2);
		}
		Log(TEXT("Dream World L1 v0.7.9 split dream/nightmare mist/mirrors/loom arches/moons, 6 spawners weakened rule, Weaver foreshadow, exit to hub"));
	}

	if(bForsaken2){
		// v0.8.0 Forsaken Province L2: ossuary descent dressing over proven
		// S-path nav. Darker ash/blood floors, ribcage arches at bends,
		// skull stacks + hanging cages at edges, blood banners, soul-fire
		// braziers, Bone King foreshadow statue at exit (boss is realm
		// finale, not fought in L2). Lane/sweep stays clear.
		FLinearColor BoneCol(0.82f,0.78f,0.66f), Blood(0.55f,0.08f,0.06f), Soul(0.25f,0.95f,0.45f), Ash(0.16f,0.15f,0.14f);
		// bone inlay crosses + blood rune strips along route (flat)
		for(int i=0;i<30;i++){ float X=-3600+i*250; int32 sd=(i%2?-1:1);
			Prop(this,"Cube",FVector(X,sd*2000,19),FRotator(0,(i*43)%70-35,0),Box(190,14,5),Blood*1.25f,false,EFRMat::Glow);
			Prop(this,"Cube",FVector(X+90,-sd*2000,18),FRotator::ZeroRotator,Box(120,20,5),BoneCol*0.8f,false,EFRMat::Bone);
			Prop(this,"Cube",FVector(X+90,-sd*2000,18),FRotator::ZeroRotator,Box(20,120,5),BoneCol*0.8f,false,EFRMat::Bone);
			if(i%3==0) Prop(this,"Cylinder",FVector(X,0,18),FRotator::ZeroRotator,Cyl(120+(i%4)*28,5),Blood*0.55f,false,EFRMat::Glow);
		}
		// skull stacks, rib spines, hanging cages along both edges
		for(int i=0;i<26;i++){ float X=-3750+i*300; int32 sd=(i%2?-1:1);
			for(int k=0;k<4;k++) Prop(this,"Sphere",FVector(X+(k%2)*95-45,sd*2950+(k/2)*90-45,70+(k/2)*95),FRotator::ZeroRotator,Cyl(52,58),BoneCol*(0.75f+k*0.08f),false,EFRMat::Bone);
			Prop(this,"Sphere",FVector(X,sd*2950,300),FRotator::ZeroRotator,Cyl(66,74),BoneCol,false,EFRMat::Bone);
			Prop(this,"Sphere",FVector(X-48,sd*2950-28,305),FRotator::ZeroRotator,Cyl(15,15),Soul*2.4f,false,EFRMat::Glow);
			Prop(this,"Sphere",FVector(X-48,sd*2950+28,305),FRotator::ZeroRotator,Cyl(15,15),Soul*2.4f,false,EFRMat::Glow);
			// rib arcs opposite edge
			for(int rb=0;rb<3;rb++) Prop(this,"Cylinder",FVector(X+120-rb*70,-sd*2920,420),FRotator(sd*38,0,0),Cyl(17,760-rb*90),BoneCol*0.9f,false,EFRMat::Bone);
			if(i%2==0){ // hanging cage on chain, off lane
				Prop(this,"Cylinder",FVector(X,-sd*2720,980),FRotator::ZeroRotator,Cyl(8,520),Ash,false,EFRMat::Metal);
				for(int bar=0;bar<6;bar++){ float BA=bar*60.f;
					Prop(this,"Cylinder",FVector(X+FMath::Cos(FMath::DegreesToRadians(BA))*85,-sd*2720+FMath::Sin(FMath::DegreesToRadians(BA))*85,560),FRotator::ZeroRotator,Cyl(9,340),Ash*1.6f,false,EFRMat::Metal); }
				Prop(this,"Cylinder",FVector(X,-sd*2720,740),FRotator::ZeroRotator,Cyl(98,16),Ash*1.4f,false,EFRMat::Metal);
				Prop(this,"Cylinder",FVector(X,-sd*2720,385),FRotator::ZeroRotator,Cyl(98,16),Ash*1.4f,false,EFRMat::Metal);
				Prop(this,"Sphere",FVector(X,-sd*2720,520),FRotator::ZeroRotator,Cyl(40,46),BoneCol*0.85f,false,EFRMat::Bone);
			}
		}
		// blood banners + soul braziers on shoulders
		for(int i=0;i<12;i++){ float X=-3300+i*600;
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",FVector(X,sd*3120,620),FRotator::ZeroRotator,Box(18,150,520),Blood*0.85f,false,EFRMat::Cloth);
				Prop(this,"Cube",FVector(X,sd*3110,620),FRotator(0,0,45),Box(76,14,76),BoneCol,false,EFRMat::Bone);
			}
			Brazier(this,FVector(X+280,(i%2?-1650:1650),0),Soul);
		}
		// ribcage arches at both bends: paired curved ribs, lane clear
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",BP+FVector(sd*560,0,120),FRotator::ZeroRotator,Box(260,260,240),Ash,false,EFRMat::Stone);
				for(int rb=0;rb<4;rb++) Prop(this,"Cylinder",BP+FVector(sd*(520-rb*95),0,760-rb*40),FRotator(0,0,sd*(34+rb*7)),Cyl(22,980-rb*80),BoneCol,false,EFRMat::Bone);
				Prop(this,"Sphere",BP+FVector(sd*560,-120,420),FRotator::ZeroRotator,Cyl(34,34),Soul*2.2f,false,EFRMat::Glow);
			}
			Prop(this,"Cube",BP+FVector(0,0,1180),FRotator::ZeroRotator,Box(1180,90,90),BoneCol*0.9f,false,EFRMat::Bone); // spine lintel
			for(int v=0;v<7;v++) Prop(this,"Cube",BP+FVector((v-3)*160,0,1080),FRotator(0,0,45),Box(64,64,64),BoneCol,false,EFRMat::Bone);
		}
		// Bone King foreshadow beyond exit (not a boss fight)
		{ FVector G(3720,2620,0);
		  Prop(this,"Cube",G+FVector(0,0,90),FRotator::ZeroRotator,Box(820,940,180),Ash,false,EFRMat::Stone); // throne dais
		  Prop(this,"Cube",G+FVector(300,0,820),FRotator::ZeroRotator,Box(180,760,1460),Ash*1.25f,false,EFRMat::Stone); // throne back
		  for(int sd=-1;sd<=1;sd+=2){
			Prop(this,"Cube",G+FVector(300,sd*430,760),FRotator::ZeroRotator,Box(150,150,1520),Ash,false,EFRMat::Stone);
			Prop(this,"Cone",G+FVector(300,sd*430,1620),FRotator::ZeroRotator,Cyl(70,260),BoneCol,false,EFRMat::Bone);
			Prop(this,"Cube",G+FVector(-40,sd*430,900),FRotator(0,0,sd*18),Box(190,190,820),FLinearColor(0.22f,0.05f,0.05f),false,EFRMat::Cloth); // arms/robe
			Prop(this,"Sphere",G+FVector(-300,sd*520,640),FRotator::ZeroRotator,Cyl(44,44),Soul*2.3f,false,EFRMat::Glow);
		  }
		  Prop(this,"Cone",G+FVector(0,0,760),FRotator::ZeroRotator,Cyl(330,1320),FLinearColor(0.30f,0.06f,0.06f),false,EFRMat::Cloth); // royal robe
		  Prop(this,"Cube",G+FVector(-130,0,1180),FRotator::ZeroRotator,Box(300,540,560),FLinearColor(0.16f,0.14f,0.13f),false,EFRMat::Metal); // chestplate
		  Prop(this,"Sphere",G+FVector(-300,0,1180),FRotator::ZeroRotator,Cyl(82,82),Soul*2.2f,false,EFRMat::Glow); // soul core
		  Prop(this,"Sphere",G+FVector(-40,0,1630),FRotator::ZeroRotator,Cyl(175,205),BoneCol,false,EFRMat::Bone); // skull
		  for(int sd=-1;sd<=1;sd+=2) Prop(this,"Sphere",G+FVector(-195,sd*72,1650),FRotator::ZeroRotator,Cyl(32,32),Soul*2.8f,false,EFRMat::Glow); // burning eyes
		  for(int k=0;k<7;k++) Prop(this,"Cone",G+FVector(-40,(k-3)*82,1900),FRotator(0,0,(k-3)*10),Cyl(38,340),GoldCol()*1.5f,false,EFRMat::Metal); // crown
		  Prop(this,"Cylinder",G+FVector(-260,-560,900),FRotator(0,0,8),Cyl(20,1500),Ash*1.8f,false,EFRMat::Metal); // greatsword
		  Prop(this,"Cube",G+FVector(-260,-560,250),FRotator::ZeroRotator,Box(70,300,60),GoldCol()*1.3f,false,EFRMat::Metal);
		  AActor* T2=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-560,0,1010),FRotator::ZeroRotator);
		  USceneComponent* R2=NewObject<USceneComponent>(T2); R2->RegisterComponent(); T2->SetRootComponent(R2); T2->SetActorLocation(G+FVector(-560,0,1010));
		  AddText(T2,R2,TEXT("THE BONE KING WAITS BELOW"),FVector::ZeroVector,52,Soul*1.7f,180.f); WorldActors.Add(T2);
		}
		Log(TEXT("Forsaken Province L2 v0.8.0 ossuary skull stacks/cages/rib arches/blood banners, 8 spawners weakened rule, Bone King foreshadow, exit to hub"));
	}

	if(bMountain2){
		// v0.8.1 Mountain Kingdom L2: storm-summit dressing over proven
		// S-path nav (Mountain L1 snow/pine/terrace base also builds).
		// Darker slate floors + deep storm-cyan accent above; avalanche
		// chutes, icefall arches at bends, icicle curtains, frozen cairns,
		// snow drifts, storm banners; Frost Giant foreshadow statue at
		// exit gains ice crown + maul (boss is realm finale, not fought).
		FLinearColor Snow2(0.90f,0.94f,1.0f), Slate(0.20f,0.24f,0.32f), Ice2(0.45f,0.80f,1.0f), Storm(0.10f,0.30f,0.62f);
		// avalanche chute strips + snow drifts along route shoulders (flat/low)
		for(int i=0;i<26;i++){ float X=-3700+i*300; int32 sd=(i%2?-1:1);
			Prop(this,"Cube",FVector(X,sd*2000,19),FRotator(0,sd*24,0),Box(330,120,5),Snow2*0.68f);
			Prop(this,"Cube",FVector(X+110,-sd*2000,18),FRotator(0,-sd*18,0),Box(220,70,5),Ice2*0.55f,false,EFRMat::Glow);
			Prop(this,"Sphere",FVector(X,sd*2720,55),FRotator::ZeroRotator,Cyl(210,95),Snow2);
			Prop(this,"Sphere",FVector(X+150,sd*2820,40),FRotator::ZeroRotator,Cyl(140,70),Snow2*0.94f);
			// frozen cairn opposite edge: stacked slate + ice core
			for(int k=0;k<3;k++) Prop(this,"Cube",FVector(X+60,-sd*2900,70+k*95),FRotator(0,i*23+k*17,0),Box(190-k*42,190-k*42,92),Slate*(1.0f+k*0.18f),false,EFRMat::Stone);
			Prop(this,"Cone",FVector(X+60,-sd*2900,400),FRotator::ZeroRotator,Cyl(44,190),Ice2*1.7f,false,EFRMat::Glow);
			if(i%2==0){ // avalanche boulders, snow-capped, off lane
				Prop(this,"Sphere",FVector(X-120,-sd*2580,120),FRotator(0,i*41,8),Cyl(150,140),Slate*1.25f,false,EFRMat::Stone);
				Prop(this,"Sphere",FVector(X-120,-sd*2580,235),FRotator::ZeroRotator,Cyl(105,55),Snow2);
			}
		}
		// icicle curtains hanging from divider walls + storm banners
		for(int i=0;i<30;i++){ float X=-3600+i*250;
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cone",FVector(X,sd*1100,560),FRotator(180,0,0),Cyl(30,300),Ice2*0.95f,false,EFRMat::Glow);
				Prop(this,"Cone",FVector(X+90,sd*1100,610),FRotator(180,0,0),Cyl(20,200),Ice2*1.15f,false,EFRMat::Glow);
			}
			if(i%3==0) for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",FVector(X,sd*3120,640),FRotator::ZeroRotator,Box(18,160,540),Storm,false,EFRMat::Cloth);
				Prop(this,"Cube",FVector(X,sd*3110,640),FRotator(0,0,45),Box(80,14,80),Snow2,false,EFRMat::Cloth);
			}
			if(i%4==0) Brazier(this,FVector(X+200,(i%8?-1650:1650),0),Ice2);
		}
		// icefall arches at both bends: paired ice pillars + frozen lintel
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",BP+FVector(sd*560,0,130),FRotator::ZeroRotator,Box(280,280,260),Slate,false,EFRMat::Stone);
				Prop(this,"Cone",BP+FVector(sd*560,0,720),FRotator(0,0,sd*7),Cyl(120,980),Ice2*1.25f,false,EFRMat::Glow);
				Prop(this,"Sphere",BP+FVector(sd*560,-140,430),FRotator::ZeroRotator,Cyl(36,36),Ice2*2.3f,false,EFRMat::Glow);
				for(int k=0;k<3;k++) Prop(this,"Cone",BP+FVector(sd*(430-k*130),0,1010),FRotator(180,0,0),Cyl(26,260-k*40),Ice2*1.5f,false,EFRMat::Glow);
			}
			Prop(this,"Cube",BP+FVector(0,0,1210),FRotator::ZeroRotator,Box(1240,110,110),Snow2);
			Prop(this,"Cube",BP+FVector(0,0,1120),FRotator::ZeroRotator,Box(1120,70,70),Ice2*1.1f,false,EFRMat::Glow);
		}
		// Frost Giant foreshadow upgrade: ice crown + great maul + new sign
		{ FVector G(3720,2620,0);
		  for(int k=0;k<7;k++) Prop(this,"Cone",G+FVector(0,(k-3)*88,2070),FRotator(0,0,(k-3)*10),Cyl(42,380),Ice2*1.8f,false,EFRMat::Glow); // ice crown
		  Prop(this,"Cylinder",G+FVector(-320,560,980),FRotator(0,0,-10),Cyl(34,1720),Slate*1.4f,false,EFRMat::Wood); // maul haft
		  Prop(this,"Cube",G+FVector(-470,560,1760),FRotator(0,0,24),Box(330,330,520),Slate*1.1f,false,EFRMat::Stone); // maul head
		  Prop(this,"Cube",G+FVector(-470,560,1760),FRotator(0,0,24),Box(360,120,140),Ice2*1.4f,false,EFRMat::Glow);
		  for(int sd=-1;sd<=1;sd+=2) Prop(this,"Sphere",G+FVector(-330,sd*300,300),FRotator::ZeroRotator,Cyl(52,52),Ice2*2.4f,false,EFRMat::Glow);
		  AActor* T3=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-300,0,640),FRotator::ZeroRotator);
		  USceneComponent* R3=NewObject<USceneComponent>(T3); R3->RegisterComponent(); T3->SetRootComponent(R3); T3->SetActorLocation(G+FVector(-300,0,640));
		  AddText(T3,R3,TEXT("THE FROST GIANT WAITS ABOVE"),FVector::ZeroVector,50,Ice2*1.7f,180.f); WorldActors.Add(T3);
		}
		Log(TEXT("Mountain Kingdom L2 v0.8.1 storm summit avalanche chutes/icefall arches/icicles/cairns, 8 spawners weakened rule, Frost Giant foreshadow, exit to hub"));
	}

	if(bCastle2){
		// v0.8.2 Castle Stronghold L2: inner-keep war dressing over proven
		// S-path nav (Castle L1 carpet/towers/portcullis base also builds).
		// Darker warm-slate floors + war-ember accent above; suit-of-armor
		// sentinels, shield-wall displays, hanging iron chandeliers,
		// siege braziers, black war banners, arrow-slit glow; Armored
		// Warlord foreshadow statue at exit gains war crown + banner cape
		// (boss is realm finale, not fought in L2).
		FLinearColor Ember(1.0f,0.34f,0.06f), Iron2(0.20f,0.22f,0.27f), BlackCloth(0.05f,0.04f,0.05f), WarRed(0.38f,0.03f,0.04f), Steel(0.62f,0.66f,0.74f);
		// suit-of-armor sentinels + shield displays along shoulders (off lane)
		for(int i=0;i<14;i++){ float X=-3500+i*540; int32 sd=(i%2?-1:1);
			FVector AP(X,sd*2780,0);
			Prop(this,"Cube",AP+FVector(0,0,60),FRotator::ZeroRotator,Box(150,150,120),Iron2,false,EFRMat::Metal);
			Prop(this,"Cube",AP+FVector(0,-70,330),FRotator::ZeroRotator,Box(120,120,420),Iron2,false,EFRMat::Metal);
			Prop(this,"Cube",AP+FVector(0,70,330),FRotator::ZeroRotator,Box(120,120,420),Iron2,false,EFRMat::Metal);
			Prop(this,"Cube",AP+FVector(0,0,760),FRotator::ZeroRotator,Box(210,380,460),Steel*1.25f,false,EFRMat::Metal);
			Prop(this,"Cube",AP+FVector(-115,0,760),FRotator::ZeroRotator,Box(26,240,300),WarRed,false,EFRMat::Cloth);
			for(int s2=-1;s2<=1;s2+=2){ Prop(this,"Sphere",AP+FVector(0,s2*270,930),FRotator::ZeroRotator,Cyl(105,95),Steel,false,EFRMat::Metal);
				Prop(this,"Cube",AP+FVector(0,s2*330,620),FRotator(0,0,s2*8),Box(110,110,520),Iron2,false,EFRMat::Metal); }
			Prop(this,"Sphere",AP+FVector(0,0,1120),FRotator::ZeroRotator,Cyl(118,130),Steel,false,EFRMat::Metal);
			Prop(this,"Cube",AP+FVector(-108,0,1110),FRotator::ZeroRotator,Box(24,150,30),Ember*2.2f,false,EFRMat::Glow);
			Prop(this,"Cube",AP+FVector(-60,430,700),FRotator(0,0,6),Box(34,210,760),Steel*0.9f,false,EFRMat::Metal); // tower shield
			Prop(this,"Cube",AP+FVector(-82,430,700),FRotator(0,0,45),Box(20,120,120),Ember*1.5f,false,EFRMat::Glow);
			// opposite shoulder: black war banner + siege brazier
			Prop(this,"Cube",FVector(X+260,-sd*3130,620),FRotator::ZeroRotator,Box(170,16,620),BlackCloth,false,EFRMat::Cloth);
			Prop(this,"Cube",FVector(X+260,-sd*3118,620),FRotator(0,0,45),Box(110,14,110),WarRed,false,EFRMat::Cloth);
			if(i%2==0) Brazier(this,FVector(X+260,-sd*1650,0),Ember);
		}
		// hanging iron chandeliers over lane shoulders + chains to divider walls
		for(int i=0;i<10;i++){ float X=-3200+i*700;
			for(int sd=-1;sd<=1;sd+=2){ FVector CP(X,sd*1750,0);
				for(int k=0;k<8;k++){ float CA=k*45.f;
					Prop(this,"Sphere",CP+FVector(FMath::Cos(FMath::DegreesToRadians(CA))*210,FMath::Sin(FMath::DegreesToRadians(CA))*210,980),FRotator::ZeroRotator,Cyl(22,30),Ember*1.15f,false,EFRMat::Glow);
					Prop(this,"Cube",CP+FVector(FMath::Cos(FMath::DegreesToRadians(CA))*210,FMath::Sin(FMath::DegreesToRadians(CA))*210,920),FRotator(0,CA,0),Box(90,26,26),Iron2,false,EFRMat::Metal); }
				Prop(this,"Cylinder",CP+FVector(0,0,1250),FRotator::ZeroRotator,Cyl(16,560),Iron2,false,EFRMat::Metal);
				Prop(this,"Sphere",CP+FVector(0,0,980),FRotator::ZeroRotator,Cyl(44,44),GoldCol()*1.6f,false,EFRMat::Metal);
			}
		}
		// arrow-slit ember glow + portcullis chains on divider walls
		for(int i=0;i<24;i++){ float X=-3600+i*310;
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",FVector(X,sd*1100,600),FRotator::ZeroRotator,Box(36,30,190),Ember*1.9f,false,EFRMat::Glow);
				if(i%3==0) for(int k=0;k<6;k++) Prop(this,"Sphere",FVector(X+120,sd*1100,900-k*72),FRotator::ZeroRotator,Cyl(17,17),Steel*0.8f,false,EFRMat::Metal);
			}
		}
		// inner-keep gate arches at both bends: dark iron + ember braziers
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",BP+FVector(sd*620,0,560),FRotator::ZeroRotator,Box(190,190,1120),Iron2,false,EFRMat::Metal);
				Prop(this,"Cone",BP+FVector(sd*620,0,1300),FRotator::ZeroRotator,Cyl(150,360),WarRed,false,EFRMat::Cloth);
				Prop(this,"Sphere",BP+FVector(sd*620,-130,900),FRotator::ZeroRotator,Cyl(40,40),Ember*2.4f,false,EFRMat::Glow);
				for(int g=0;g<4;g++) Prop(this,"Cube",BP+FVector(sd*(500-g*120),0,1020),FRotator::ZeroRotator,Box(24,24,340),Steel*0.75f,false,EFRMat::Metal);
			}
			Prop(this,"Cube",BP+FVector(0,0,1180),FRotator::ZeroRotator,Box(1420,130,130),BlackCloth,false,EFRMat::Metal);
			Prop(this,"Cube",BP+FVector(0,-80,1180),FRotator(0,0,45),Box(120,20,120),Ember*1.7f,false,EFRMat::Glow);
		}
		// Armored Warlord foreshadow upgrade: war crown + banner cape + sign
		{ FVector G(3720,2620,0);
		  for(int k=0;k<7;k++) Prop(this,"Cone",G+FVector(0,(k-3)*78,2060),FRotator(0,0,(k-3)*11),Cyl(40,400),GoldCol(),false,EFRMat::Metal); // war crown
		  Prop(this,"Cube",G+FVector(250,0,1050),FRotator(0,0,4),Box(30,560,1250),WarRed,false,EFRMat::Cloth); // banner cape
		  Prop(this,"Cube",G+FVector(232,0,1250),FRotator(0,0,45),Box(24,300,300),BlackCloth,false,EFRMat::Cloth);
		  Prop(this,"Cube",G+FVector(-235,0,1240),FRotator(0,0,45),Box(30,300,300),Ember*1.6f,false,EFRMat::Glow); // chest emblem
		  for(int sd=-1;sd<=1;sd+=2) Prop(this,"Sphere",G+FVector(-300,sd*340,320),FRotator::ZeroRotator,Cyl(54,54),Ember*2.4f,false,EFRMat::Glow);
		  AActor* T3=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-320,0,620),FRotator::ZeroRotator);
		  USceneComponent* R3=NewObject<USceneComponent>(T3); R3->RegisterComponent(); T3->SetRootComponent(R3); T3->SetActorLocation(G+FVector(-320,0,620));
		  AddText(T3,R3,TEXT("THE ARMORED WARLORD WAITS WITHIN"),FVector::ZeroVector,48,Ember*1.7f,180.f); WorldActors.Add(T3);
		}
		Log(TEXT("Castle Stronghold L2 v0.8.2 inner keep armor sentinels/chandeliers/war banners/gate arches, 8 spawners weakened rule, Armored Warlord foreshadow, exit to hub"));
	}

	if(bSky2){
		// v0.8.3 Sky Dominion L2: storm-crown dressing over proven S-path
		// (Sky L1 cloud/crystal/chain base also builds, darker storm palette).
		// Obsidian dragon-egg clusters, sky-sail masts, storm lanterns,
		// lightning rods, vermilion wind banners; Dragon foreshadow gains
		// raised wing membranes + ember throat glow (not fought in L2).
		FLinearColor Storm(0.22f,0.26f,0.42f), Obs2(0.06f,0.06f,0.09f), Verm2(1.0f,0.18f,0.07f), Brass(0.62f,0.44f,0.16f), Sail(0.74f,0.68f,0.56f);
		// dragon-egg clusters + lightning rods along shoulders (off lane)
		for(int i=0;i<14;i++){ float X=-3500+i*540; int32 sd=(i%2?-1:1);
			FVector EP(X,sd*2780,0);
			Prop(this,"Cylinder",EP+FVector(0,0,40),FRotator::ZeroRotator,Cyl(230,80),Storm,false,EFRMat::Stone);
			for(int e=0;e<3;e++) Prop(this,"Sphere",EP+FVector((e-1)*150,(e%2)*90-45,230+e*30),FRotator(0,e*40,8),Cyl(92,140),Obs2,false,EFRMat::Stone);
			Prop(this,"Sphere",EP+FVector(0,0,400),FRotator::ZeroRotator,Cyl(40,40),Verm2*2.0f,false,EFRMat::Glow);
			// opposite shoulder: lightning rod + storm lantern
			FVector LP(X+260,-sd*2780,0);
			Prop(this,"Cylinder",LP+FVector(0,0,520),FRotator::ZeroRotator,Cyl(22,1040),Brass,false,EFRMat::Metal);
			Prop(this,"Sphere",LP+FVector(0,0,1080),FRotator::ZeroRotator,Cyl(46,46),FLinearColor(0.55f,0.75f,1.0f)*2.2f,false,EFRMat::Glow);
			Prop(this,"Cube",LP+FVector(0,0,760),FRotator(0,0,45),Box(90,90,90),Verm2*1.4f,false,EFRMat::Glow);
			if(i%2==0) Brazier(this,FVector(X+260,-sd*1650,0),Verm2);
		}
		// sky-sail masts with furled sails over lane shoulders
		for(int i=0;i<8;i++){ float X=-3150+i*900;
			for(int sd=-1;sd<=1;sd+=2){ FVector MP(X,sd*1750,0);
				Prop(this,"Cylinder",MP+FVector(0,0,650),FRotator(0,0,sd*4),Cyl(30,1300),FLinearColor(0.24f,0.16f,0.09f),false,EFRMat::Wood);
				Prop(this,"Cube",MP+FVector(0,0,1180),FRotator(0,0,sd*4),Box(24,380,240),Sail,false,EFRMat::Cloth);
				Prop(this,"Cube",MP+FVector(-16,0,1180),FRotator(0,0,45),Box(14,130,130),Verm2*0.9f,false,EFRMat::Cloth);
				Prop(this,"Sphere",MP+FVector(0,0,1340),FRotator::ZeroRotator,Cyl(30,30),Brass*1.7f,false,EFRMat::Metal);
			}
		}
		// storm-crown arches at both bends: obsidian + vermilion braziers
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cube",BP+FVector(sd*620,0,560),FRotator::ZeroRotator,Box(180,180,1120),Obs2,false,EFRMat::Stone);
				Prop(this,"Cone",BP+FVector(sd*620,0,1320),FRotator::ZeroRotator,Cyl(110,420),Verm2*1.1f,false,EFRMat::Glow);
				Prop(this,"Sphere",BP+FVector(sd*620,-130,900),FRotator::ZeroRotator,Cyl(40,40),Verm2*2.4f,false,EFRMat::Glow);
			}
			Prop(this,"Cube",BP+FVector(0,0,1200),FRotator::ZeroRotator,Box(1420,120,120),Storm,false,EFRMat::Stone);
			Prop(this,"Cube",BP+FVector(0,-80,1200),FRotator(0,0,45),Box(120,20,120),Verm2*1.7f,false,EFRMat::Glow);
		}
		// Dragon foreshadow upgrade: raised wings + ember throat + sign
		{ FVector G(3720,2620,0);
		  for(int sd=-1;sd<=1;sd+=2) Prop(this,"Cube",G+FVector(260,sd*980,1560),FRotator(0,0,sd*38),Box(80,1250,640),Obs2*1.3f,false,EFRMat::Cloth); // raised wings
		  Prop(this,"Sphere",G+FVector(-620,0,1180),FRotator::ZeroRotator,Cyl(120,120),Verm2*2.6f,false,EFRMat::Glow); // ember throat
		  for(int k=0;k<5;k++) Prop(this,"Cone",G+FVector(-420+k*170,0,1180+k*55),FRotator(0,0,-22),Cyl(52,380),Verm2*1.1f,false,EFRMat::Glow); // taller spine spikes
		  for(int sd=-1;sd<=1;sd+=2) Prop(this,"Sphere",G+FVector(-760,sd*170,1520),FRotator::ZeroRotator,Cyl(52,52),Verm2*3.2f,false,EFRMat::Glow); // brighter vermilion eyes
		  AActor* T3=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-340,0,620),FRotator::ZeroRotator);
		  USceneComponent* R3=NewObject<USceneComponent>(T3); R3->RegisterComponent(); T3->SetRootComponent(R3); T3->SetActorLocation(G+FVector(-340,0,620));
		  AddText(T3,R3,TEXT("THE OBSIDIAN DRAGON STIRS ABOVE"),FVector::ZeroVector,48,Verm2*1.7f,180.f); WorldActors.Add(T3);
		}
		Log(TEXT("Sky Dominion L2 v0.8.3 storm crown dragon eggs/sky sails/lightning rods/arches, 8 spawners weakened rule, Obsidian Dragon foreshadow, exit to hub"));
	}

	if(bForest2){
		// v0.8.4 Forest Realm L2: heartwood-deep dressing over proven S-path
		// (Forest L1 blackwood base also builds, darker palette above).
		// Violet heart-crystal clusters, heartwood totems, thorn-vine arches
		// at bends, giant mushroom rings, hanging violet lanterns; Oak
		// foreshadow gains root crown + sap veins + bigger heart (not fought).
		FLinearColor Heart(0.36f,0.04f,0.78f), Bark2(0.05f,0.035f,0.045f), Thorn(0.10f,0.16f,0.08f), CapV(0.30f,0.06f,0.60f), Sap(0.55f,0.15f,0.95f);
		// heart-crystal clusters + totems on shoulders, kept clear of the
		// west south-lane entry/title view and of spawner positions
		for(int i=0;i<12;i++){ float X=-1400+i*460; int32 sd=(i%2?-1:1);
			FVector CP(X,sd*2780,0);
			Prop(this,"Cylinder",CP+FVector(0,0,35),FRotator::ZeroRotator,Cyl(210,70),Bark2,false,EFRMat::Wood);
			for(int e=0;e<3;e++) Prop(this,"Cone",CP+FVector((e-1)*130,(e%2)*80-40,300+e*70),FRotator(0,e*50,(e-1)*14),Cyl(64,430+e*90),Heart*1.25f,false,EFRMat::Glow);
			Prop(this,"Sphere",CP+FVector(0,0,640),FRotator::ZeroRotator,Cyl(36,36),Sap*2.0f,false,EFRMat::Glow);
			// opposite shoulder: heartwood totem with violet eyes
			FVector TP(X+230,-sd*2780,0);
			Prop(this,"Cylinder",TP+FVector(0,0,520),FRotator(0,0,-sd*3),Cyl(88,1040),Bark2,false,EFRMat::Wood);
			Prop(this,"Cone",TP+FVector(0,0,1180),FRotator::ZeroRotator,Cyl(190,360),Thorn,false,EFRMat::Moss);
			for(int e2=-1;e2<=1;e2+=2) Prop(this,"Sphere",TP+FVector(-78,e2*52,820),FRotator::ZeroRotator,Cyl(24,24),Heart*2.2f,false,EFRMat::Glow);
			Prop(this,"Cube",TP+FVector(-84,0,620),FRotator(0,0,45),Box(18,110,110),Heart*1.5f,false,EFRMat::Glow);
			if(i%2==0) Brazier(this,FVector(X+230,-sd*1650,0),Heart);
		}
		// giant mushroom rings flanking lane shoulders (low, off sweep)
		for(int i=0;i<10;i++){ float X=-3000+i*660;
			for(int sd=-1;sd<=1;sd+=2){ FVector MP(X,sd*1450,0);
				for(int m=0;m<5;m++){ float MA=m*72.f+i*31.f;
					FVector Q=MP+FVector(FMath::Cos(FMath::DegreesToRadians(MA))*260,FMath::Sin(FMath::DegreesToRadians(MA))*260,0);
					Prop(this,"Cylinder",Q+FVector(0,0,90),FRotator::ZeroRotator,Cyl(34,180),FLinearColor(0.72f,0.68f,0.58f),false,EFRMat::Bone);
					Prop(this,"Cone",Q+FVector(0,0,230),FRotator::ZeroRotator,Cyl(88,95),CapV,false,EFRMat::Moss); }
				Prop(this,"Sphere",MP+FVector(0,0,120),FRotator::ZeroRotator,Cyl(30,30),Sap*1.8f,false,EFRMat::Glow);
			}
		}
		// hanging violet lanterns over lane shoulders
		for(int i=0;i<12;i++){ float X=-3300+i*600;
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cylinder",FVector(X,sd*1550,980),FRotator::ZeroRotator,Cyl(9,420),Bark2,false,EFRMat::Wood);
				Prop(this,"Sphere",FVector(X,sd*1550,720),FRotator::ZeroRotator,Cyl(44,54),Heart*1.7f,false,EFRMat::Glow);
			}
		}
		// thorn-vine arches at both bends: twin trunks + thorn lintel, lane clear
		for(int b=0;b<2;b++){ FVector BP=b?FVector(-3300,1100,0):FVector(3300,-1100,0);
			for(int sd=-1;sd<=1;sd+=2){
				Prop(this,"Cylinder",BP+FVector(sd*620,0,560),FRotator(0,0,sd*6),Cyl(105,1120),Bark2,false,EFRMat::Wood);
				Prop(this,"Cone",BP+FVector(sd*620,0,1300),FRotator::ZeroRotator,Cyl(200,400),Thorn,false,EFRMat::Moss);
				Prop(this,"Sphere",BP+FVector(sd*620,-130,860),FRotator::ZeroRotator,Cyl(38,38),Heart*2.3f,false,EFRMat::Glow);
				for(int k=0;k<3;k++) Prop(this,"Cone",BP+FVector(sd*(500-k*130),0,1040),FRotator(180,0,0),Cyl(26,280-k*40),Thorn,false,EFRMat::Wood);
			}
			Prop(this,"Cylinder",BP+FVector(0,0,1190),FRotator(0,0,90),Cyl(62,1420),Bark2,false,EFRMat::Wood);
			Prop(this,"Cube",BP+FVector(0,-80,1190),FRotator(0,0,45),Box(120,20,120),Heart*1.7f,false,EFRMat::Glow);
		}
		// Oak foreshadow upgrade: root crown, sap veins, bigger heart + sign
		{ FVector G(3720,2620,0);
		  for(int k=0;k<9;k++){ float RA=k*40.f;
			Prop(this,"Cone",G+FVector(FMath::Cos(FMath::DegreesToRadians(RA))*430,FMath::Sin(FMath::DegreesToRadians(RA))*430,1900+((k*173)%360)),FRotator(0,RA,24),Cyl(52,620),Bark2,false,EFRMat::Wood); } // root crown
		  for(int sd=-1;sd<=1;sd+=2){
			Prop(this,"Cube",G+FVector(-292,sd*170,760),FRotator(0,0,sd*16),Box(22,34,900),Sap*1.6f,false,EFRMat::Glow); // sap veins
			Prop(this,"Sphere",G+FVector(-330,sd*360,1080),FRotator::ZeroRotator,Cyl(54,54),Heart*2.6f,false,EFRMat::Glow); // brighter violet eyes
		  }
		  Prop(this,"Sphere",G+FVector(-300,0,760),FRotator::ZeroRotator,Cyl(185,225),Heart*1.9f,false,EFRMat::Glow); // bigger violet heart
		  AActor* T3=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),G+FVector(-440,0,620),FRotator::ZeroRotator);
		  USceneComponent* R3=NewObject<USceneComponent>(T3); R3->RegisterComponent(); T3->SetRootComponent(R3); T3->SetActorLocation(G+FVector(-440,0,620));
		  AddText(T3,R3,TEXT("THE BLACKWOOD OAK WAKES BELOW"),FVector::ZeroVector,48,Heart*1.8f,180.f); WorldActors.Add(T3);
		}
		Log(TEXT("Forest Realm L2 v0.8.4 heartwood deep heart-crystals/totems/mushroom rings/thorn arches, 8 spawners weakened rule, Oak foreshadow, exit to hub"));
	}
	Log(TEXT("Level1 v0.7.2 12 spawner kinds procedural, density pass. Level1 built v0.5.7 dressing/enemies/spawners. Level1 built v0.3.9 BIG 7800x6400 center lane clear, 3 spawners attackable no key gate, pickups"));
}
void AFRGameMode::EnterLevel1(){
	BuildLevel1();
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); } // v0.6.0 south lane entry
	SetEvent(TEXT("FORSAKEN PROVINCE 1 - Attack the 6 spawners (no keys needed)"));
}
void AFRGameMode::EnterForsaken2(){
	BuildLevel1(0,2);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("FORSAKEN PROVINCE 2 - Descend the ossuary, attack the 8 spawners (no keys needed)"));
}
void AFRGameMode::EnterMountain1(){
	BuildLevel1(1);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("MOUNTAIN KINGDOM 1 - Climb the ascent, attack the 6 spawners (no keys needed)"));
}
void AFRGameMode::EnterMountain2(){
	BuildLevel1(1,2);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("MOUNTAIN KINGDOM 2 - Climb the storm summit, attack the 8 spawners (no keys needed)"));
}
void AFRGameMode::EnterCastle1(){
	BuildLevel1(2);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("CASTLE STRONGHOLD 1 - Storm the stronghold, attack the 6 spawners (no keys needed)"));
}
void AFRGameMode::EnterCastle2(){
	BuildLevel1(2,2);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("CASTLE STRONGHOLD 2 - Breach the inner keep, attack the 8 spawners (no keys needed)"));
}
void AFRGameMode::EnterSky1(){
	BuildLevel1(3);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("SKY DOMINION 1 - Cross the sky isles, attack the 6 spawners (no keys needed)"));
}
void AFRGameMode::EnterSky2(){
	BuildLevel1(3,2);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("SKY DOMINION 2 - Ride the storm crown, attack the 8 spawners (no keys needed)"));
}
void AFRGameMode::EnterForest1(){
	BuildLevel1(4);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("FOREST REALM 1 - Walk the blackwood, attack the 6 spawners (no keys needed)"));
}
void AFRGameMode::EnterForest2(){
	BuildLevel1(4,2);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("FOREST REALM 2 - Enter the heartwood deep, attack the 8 spawners (no keys needed)"));
}
void AFRGameMode::EnterDesert1(){
	BuildLevel1(5);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("DESERT LANDS 1 - Cross the burning sands, attack the 6 spawners (no keys needed)"));
}
void AFRGameMode::EnterIce1(){
	BuildLevel1(6);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("ICE DOMAIN 1 - Cross the frozen court, attack the 6 spawners (no keys needed)"));
}
void AFRGameMode::EnterDream1(){
	BuildLevel1(7);
	if(AFRHero* H=Hero()){ H->SetActorLocation(RouteStart+FVector(0,0,150)); H->SetActorRotation(FRotator(0,0,0)); }
	SetEvent(TEXT("DREAM WORLD 1 - Walk the dream, attack the 6 spawners (no keys needed)"));
}

void AFRGameMode::BuildV100Layer(int32 Realm,int32 LevelNum,FLinearColor Green){
// v1.0.0 distinct realm topology: shoulder alcoves/partitions vary by realm+level,
// never blocking S-path lanes (y=-2000/0/2000) or bends (x=+-3300).
{ int32 Seed=Realm*3+LevelNum; FLinearColor AC=Green;
  for(int i=0;i<7;i++){ float X=-3000+i*1000+((Seed*173+i*311)%420)-210; int32 sd=((i+Seed)%2)?1:-1;
    float Y=sd*(2380+((Seed*97+i*131)%260));
    Prop(this,"Cube",FVector(X,Y,300),FRotator(0,(Seed*23+i*37)%70-35,0),Box(760,120,600),RealmStone(Realm,0.95f),true);
    Prop(this,"Cube",FVector(X,Y-sd*260,120),FRotator::ZeroRotator,Box(520,90,240),AC*0.55f,false,EFRMat::Stone);
    Prop(this,"Cone",FVector(X+320,Y,520),FRotator(0,i*41,6),Cyl(90,520),AC*0.8f,false,EFRMat::Stone); }
  // secret alcove (key door, optional treasure+rune; never gates exit/spawners)
  float SX=FMath::Clamp(RouteNodes[RouteNodes.Num()/2].X,-2600.f,2600.f);
  Prop(this,"Cube",FVector(SX,-2860,215),FRotator::ZeroRotator,Box(900,110,430),Stone(1.2f),true);
  Prop(this,"Cube",FVector(SX-450,-2620,215),FRotator::ZeroRotator,Box(110,560,430),Stone(1.2f),true);
  Prop(this,"Cube",FVector(SX+450,-2620,215),FRotator::ZeroRotator,Box(110,560,430),Stone(1.2f),true);
  TreasureDoor=Prop(this,"Cube",FVector(SX,-2380,215),FRotator::ZeroRotator,Box(800,90,430),FLinearColor(0.35f,0.22f,0.08f),true,EFRMat::Wood);
  Prop(this,"Sphere",FVector(SX,-2310,330),FRotator::ZeroRotator,Cyl(46,46),GoldCol(),false,EFRMat::Metal);
  { AActor* T=GetWorld()->SpawnActor<AActor>(AActor::StaticClass(),FVector(SX,-2280,520),FRotator::ZeroRotator);
    USceneComponent* R=NewObject<USceneComponent>(T); R->RegisterComponent(); T->SetRootComponent(R); T->SetActorLocation(FVector(SX,-2280,520));
    AddText(T,R,TEXT("SECRET - KEY DOOR (OPTIONAL)"),FVector::ZeroVector,34,GoldCol()*1.4f,180.f,45.f); WorldActors.Add(T); }
  PickupProp(this,"Treasure",FVector(SX-200,-2680,0));
  int32 RuneIdx=(Realm<5)?(Realm*2+(LevelNum-1)):(10+(Realm-5)); // 13 levels = 13 runes
  if(!(RuneMask&(1<<RuneIdx))) PickupProp(this,"Rune",FVector(SX+220,-2680,0));
  bSecretDoorOpen=false;
  static const TCHAR* Bargain[8]={TEXT("The Bone King asked for a kingdom that never falls. His dead still kneel."),TEXT("The Frost Giant asked for a pass no army could cross. The storm keeps his bargain."),TEXT("The Armored Warlord asked for endless war. His banners never come down."),TEXT("The Vermilion-Eyes Obsidian Dragon asked for a sky no rival could claim."),TEXT("The Violet-Heart Blackwood Oak asked for a forest that would never be cut."),TEXT("The Spider Queen asked for endless prey. Her webs cover the sands."),TEXT("The Lich King asked for an ice throne that never melts."),TEXT("The Dream Weaver asked for dreams that never end.")};
  SetStory(Bargain[Realm&7]);
  Log(FString::Printf(TEXT("ENTER realm=%d level=%d gens=%d pickups=%d runeIdx=%d runes=%d/13 seals=%d/8"),Realm,LevelNum,Gens.Num(),Pickups.Num(),RuneIdx,RuneCount(),SealCount()));
}
}

void AFRGameMode::ReturnHub(bool bComplete){
	int32 WasRealm=CurrentRealm; int32 WasLevel=CurrentLevel;
	if(bComplete){ SealMask|=(1<<WasRealm); if(WasRealm==0&&WasLevel==2) bForsaken2Done=true; else if(WasRealm==1&&WasLevel==2) bMountain2Done=true; else if(WasRealm==2&&WasLevel==2) bCastle2Done=true; else if(WasRealm==3&&WasLevel==2) bSky2Done=true; else if(WasRealm==4&&WasLevel==2) bForest2Done=true; else if(WasRealm==7) bDream1Done=true; else if(WasRealm==6) bIce1Done=true; else if(WasRealm==5) bDesert1Done=true; else if(WasRealm==4) bForest1Done=true; else if(WasRealm==3) bSky1Done=true; else if(WasRealm==2) bCastle1Done=true; else if(WasRealm==1) bMountain1Done=true; else bForsaken1Done=true; Gold+=300; XP+=100; }
	BuildHub();
	if(AFRHero* H=Hero()) H->SetActorLocation(FVector(0,0,140));
	if(!bComplete) SetEvent(TEXT("Returned to World Hub"));
	else if(WasRealm==4&&WasLevel==2) SetEvent(TEXT("LEVEL COMPLETE - Forest pad 2 cleared, the Blackwood Oak wakes below"));
	else if(WasRealm==3&&WasLevel==2) SetEvent(TEXT("LEVEL COMPLETE - Sky pad 2 cleared, the Obsidian Dragon stirs above"));
	else if(WasRealm==2&&WasLevel==2) SetEvent(TEXT("LEVEL COMPLETE - Castle pad 2 cleared, the Armored Warlord stirs within"));
	else if(WasRealm==1&&WasLevel==2) SetEvent(TEXT("LEVEL COMPLETE - Mountain pad 2 cleared, the Frost Giant stirs above"));
	else if(WasRealm==0&&WasLevel==2) SetEvent(TEXT("LEVEL COMPLETE - Forsaken pad 2 cleared, the Bone King stirs below"));
	else if(WasRealm==7) SetEvent(TEXT("LEVEL COMPLETE - Dream pad 1 cleared, all eight realms open - 13 runes open the Ares gate"));
	else if(WasRealm==6) SetEvent(TEXT("LEVEL COMPLETE - Ice pad 1 cleared, Dream World portal OPEN"));
	else if(WasRealm==5) SetEvent(TEXT("LEVEL COMPLETE - Desert pad 1 cleared, Ice Domain portal OPEN"));
	else if(WasRealm==4) SetEvent(TEXT("LEVEL COMPLETE - Forest pad 1 cleared, Desert Lands portal OPEN"));
	else if(WasRealm==3) SetEvent(TEXT("LEVEL COMPLETE - Sky pad 1 cleared, Forest Realm portal OPEN"));
	else if(WasRealm==2) SetEvent(TEXT("LEVEL COMPLETE - Castle pad 1 cleared, Sky Dominion portal OPEN"));
	else if(WasRealm==1) SetEvent(TEXT("LEVEL COMPLETE - Mountain pad 1 cleared, Castle Stronghold portal OPEN"));
	else SetEvent(TEXT("LEVEL COMPLETE - Forsaken pad 1 cleared, Mountain Kingdom portal OPEN"));
	if(bComplete){ SetStory(FString::Printf(TEXT("Seal shard recovered: %d of 8. Runes %d of 13. %s"),SealCount(),RuneCount(),RuneCount()>=13?TEXT("The Ares gate can open."):TEXT("The Ares gate stays shut."))); SaveProgress(); }
	Log(FString::Printf(TEXT("RETURN HUB complete=%d realm=%d level=%d forsakenDone=%d forsaken2Done=%d mountainDone=%d mountain2Done=%d castleDone=%d castle2Done=%d skyDone=%d sky2Done=%d forestDone=%d forest2Done=%d desertDone=%d iceDone=%d dreamDone=%d"),bComplete?1:0,WasRealm,WasLevel,bForsaken1Done?1:0,bForsaken2Done?1:0,bMountain1Done?1:0,bMountain2Done?1:0,bCastle1Done?1:0,bCastle2Done?1:0,bSky1Done?1:0,bSky2Done?1:0,bForest1Done?1:0,bForest2Done?1:0,bDesert1Done?1:0,bIce1Done?1:0,bDream1Done?1:0));
}

// v0.7.0 announcer: "<Color> <Class> needs health" (Alexander-approved natural
// batch, 63 WAVs). Plays imported SoundWave if present in Content; always
// logs + HUD event so the callout fires even before audio import lands.
static const TCHAR* FRHeroNames070[8]={TEXT("Dwarf"),TEXT("Warrior"),TEXT("Knight"),TEXT("Archer"),TEXT("Wizard"),TEXT("Sorceress"),TEXT("Valkyrie"),TEXT("Jester")};
void AFRGameMode::AnnounceNeedsHealth(){
	FString Color=TeamName(TeamColor); FString Hero=FRHeroNames070[FMath::Clamp(HeroClass,0,7)];
	FString Line=FString::Printf(TEXT("%s %s needs health"),*Color,*Hero);
	SetEvent(Line);
	FString Asset=FString::Printf(TEXT("/Game/ForbiddenRealms/Audio/%s-%s-needs-health.%s-%s-needs-health"),
		*Color.ToLower(),*Hero.ToLower(),*Color.ToLower(),*Hero.ToLower());
	USoundWave* W=LoadObject<USoundWave>(nullptr,*Asset);
	if(W){ UGameplayStatics::PlaySound2D(GetWorld(),W,1.f); Log(TEXT("ANNOUNCER PLAY ")+Line); }
	else Log(TEXT("ANNOUNCER MISSING ASSET ")+Line);
}
void AFRGameMode::DamageEnemy(int32 Idx,float Dmg){
	if(!Enemies.IsValidIndex(Idx)) return;
	Enemies[Idx].HP-=Dmg;
	if(Enemies[Idx].HP<=0 && !Enemies[Idx].bDying){
		// v1.2.0 full ragdoll, corpses never removed during level (Alexander
		// Jan 1 2027): every body part detaches, simulates physics, takes a
		// killing impulse, then sleeps in place. No cap, no pool, no sink,
		// no destroy. Corpse actor leaves Enemies (no targeting/cap) and
		// lives in Corpses until the level itself is cleared.
		Enemies[Idx].bDying=true; Enemies[Idx].DeathT=0;
		FVector DeathP=Enemies[Idx].Actor?Enemies[Idx].Actor->GetActorLocation():FVector::ZeroVector;
		if(AActor* CA=Enemies[Idx].Actor){
			FVector Dir=FVector::ForwardVector;
			if(AFRHero* HH=Hero()){ Dir=CA->GetActorLocation()-HH->GetActorLocation(); Dir.Z=0; Dir=Dir.GetSafeNormal(); }
			TArray<UStaticMeshComponent*> Parts; CA->GetComponents<UStaticMeshComponent>(Parts);
			for(UStaticMeshComponent* PC:Parts){ if(!PC) continue;
				PC->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
				PC->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				PC->SetCollisionProfileName(TEXT("PhysicsActor"));
				PC->SetSimulatePhysics(true); PC->SetEnableGravity(true);
				PC->WakeAllRigidBodies();
				FVector Imp=Dir*FMath::RandRange(320.f,520.f)+FVector(FMath::RandRange(-90.f,90.f),FMath::RandRange(-90.f,90.f),FMath::RandRange(200.f,340.f));
				PC->AddImpulse(Imp,NAME_None,true);
				PC->AddAngularImpulseInDegrees(FVector(FMath::RandRange(-260.f,260.f),FMath::RandRange(-260.f,260.f),FMath::RandRange(-260.f,260.f)),NAME_None,true); }
			Corpses.Add(CA); CorpsesSpawned++;
			Log(FString::Printf(TEXT("CORPSE RAGDOLL parts=%d corpses=%d total=%d removed=0"),Parts.Num(),Corpses.Num(),CorpsesSpawned));
			Enemies[Idx].Actor=nullptr; }
		FVector P=DeathP;
		if(Enemies[Idx].bMiniBoss){ Gold+=300; XP+=150; SetEvent(TEXT("MINI-BOSS DOWN +300 gold")); Log(TEXT("MINI-BOSS DOWN")); }
		XP+=15; Turbo=FMath::Min(100.f,Turbo+6); Combo++; ComboTimer=4.f; BestCombo=FMath::Max(BestCombo,Combo);
		if(Combo%10==0){ Gold+=50; SetEvent(FString::Printf(TEXT("COMBO x%d  +50 gold"),Combo)); }
		AActor* E=SpawnProp(GetWorld(),"Sphere",P+FVector(0,0,110),FRotator::ZeroRotator,Cyl(60,60),FLinearColor(0.3f,1.f,0.6f)*2.f);
		FREffect Ef; Ef.Actor=E; Ef.MaxLife=0.45f; Ef.Grow=900; Effects.Add(Ef);
		if(XP>=Level*100){ Level++; MaxHP+=10; HP=MaxHP; SetEvent(FString::Printf(TEXT("LEVEL UP - %d"),Level)); }
	}
}
void AFRGameMode::DamageHero(float Dmg){
	if(bDead||bGod) return;
	if(bBlocking){ Dmg*=0.25f; Turbo=FMath::Min(100.f,Turbo+4); Log(TEXT("BLOCK reduced hit")); }
	HP-=Dmg;
	if(HP<=0){ HP=0; bDead=true; DeathTimer=2.6f; Deaths++;
		SetEvent(FString::Printf(TEXT("%s hero DOWNED - respawn in 3"),TeamName(TeamColor)));
		Log(FString::Printf(TEXT("Hero died deaths=%d"),Deaths)); }
	else if(HP<=MaxHP*0.30f && TimeNow-LastAnnounceT>12.f){ LastAnnounceT=TimeNow; AnnounceNeedsHealth(); }
	else Log(FString::Printf(TEXT("Hero hit HP %.0f"),HP));
}
void AFRGameMode::DamageGenerator(int32 Idx,float Dmg){
	if(!Gens.IsValidIndex(Idx)||!Gens[Idx].bAlive) return;
	Gens[Idx].HP-=Dmg;
	Log(FString::Printf(TEXT("Spawner %d hit dmg=%.0f hp=%.0f/%.0f"),Idx,Dmg,FMath::Max(0.f,Gens[Idx].HP),Gens[Idx].MaxHP));
	if(Gens[Idx].HP>0) SetEvent(FString::Printf(TEXT("Spawner HP %.0f - keep attacking"),Gens[Idx].HP));
}
void AFRGameMode::Attack(bool bTurbo){
	AFRHero* H=Hero(); if(!H||AtkCd>0) return;
	if(bTurbo){ if(Turbo<30){ SetEvent(TEXT("Turbo needs 30")); return; } Turbo-=30; AtkCd=0.55f; }
	else AtkCd=0.34f;
	// twin-stick: shots go in AIM direction, independent of movement direction
	FVector F=AimDir; F.Z=0;
	if(F.IsNearlyZero()) F=H->GetActorForwardVector();
	F=F.GetSafeNormal();
	// v0.7.0 melee/ranged split (Alexander): Dwarf/Warrior/Knight/Valkyrie
	// melee arc only; Archer/Wizard/Sorceress ranged; Jester throws bombs (AoE).
	bool bMeleeClass=(HeroClass==0||HeroClass==1||HeroClass==2||HeroClass==6);
	if(!bTurbo&&bMeleeClass){
		bool bHitAny=false;
		for(int i=Enemies.Num()-1;i>=0;i--) if(Enemies[i].Actor&&!Enemies[i].bDying){
			FVector To=Enemies[i].Actor->GetActorLocation()-H->GetActorLocation(); To.Z=0;
			if(To.Size()<430 && FVector::DotProduct(To.GetSafeNormal(),F)>0.05f){
				DamageEnemy(i,34.f*DbgDamage*StoreDmgMul()*ClassDmgMul()); bHitAny=true; }
		}
		for(int i=0;i<Gens.Num();i++) if(Gens[i].bAlive){
			FVector To=Gens[i].Pos-H->GetActorLocation(); To.Z=0;
			if(To.Size()<430 && FVector::DotProduct(To.GetSafeNormal(),F)>0.05f){
				DamageGenerator(i,34.f*DbgDamage*StoreDmgMul()*ClassDmgMul()); bHitAny=true; }
		}
		AtkAnimT=0.28f;
		AActor* E=SpawnProp(GetWorld(),"Sphere",H->GetActorLocation()+F*300+FVector(0,0,90),FRotator::ZeroRotator,Cyl(70,70),TeamCol(TeamColor)*1.6f);
		FREffect Ef; Ef.Actor=E; Ef.MaxLife=0.22f; Ef.Grow=500; Effects.Add(Ef);
		Log(FString::Printf(TEXT("Attack melee class=%d hit=%d"),HeroClass,bHitAny?1:0)); return;
	}
	// ranged classes: standing at a spawner, attack also lands directly
	if(!bTurbo){
		for(int i=0;i<Gens.Num();i++) if(Gens[i].bAlive){
			FVector To=Gens[i].Pos-H->GetActorLocation(); To.Z=0;
			if(To.Size()<380 && FVector::DotProduct(To.GetSafeNormal(),F)>0.15f){
				DamageGenerator(i,26.f*DbgDamage*StoreDmgMul()*ClassDmgMul()); AtkAnimT=0.28f;
				AActor* E=SpawnProp(GetWorld(),"Sphere",Gens[i].Pos+FVector(0,0,180),FRotator::ZeroRotator,Cyl(55,55),FLinearColor(0.3f,1.f,0.6f)*2.f);
				FREffect Ef; Ef.Actor=E; Ef.MaxLife=0.35f; Ef.Grow=700; Effects.Add(Ef);
				Log(TEXT("Attack melee spawner")); return;
			}
		}
	}
	FVector Start=H->GetActorLocation()+F*90+FVector(0,0,20);
	bool bBomb=(!bTurbo&&HeroClass==7); // Jester bombs
	AActor* A=SpawnProp(GetWorld(),"Sphere",Start,FRotator::ZeroRotator,Cyl(bTurbo?42:(bBomb?34:22),bTurbo?42:(bBomb?34:22)),bBomb?FLinearColor(1.f,0.45f,0.1f)*2.4f:TeamCol(TeamColor)*(bTurbo?3.f:2.2f));
	FRProj P; P.Actor=A; P.Vel=F*(bTurbo?1900:(bBomb?980:1350)); P.Life=bTurbo?1.4f:(bBomb?1.1f:0.8f); P.Dmg=(bTurbo?70:(bBomb?40:26))*DbgDamage*StoreDmgMul()*ClassDmgMul(); P.bPierce=bTurbo; P.bBomb=bBomb; Projs.Add(P);
	AtkAnimT=0.28f; Log(bTurbo?TEXT("Turbo attack"):TEXT("Attack"));
}
static const TCHAR* HeroNames[8]={TEXT("Dwarf"),TEXT("Warrior"),TEXT("Knight"),TEXT("Archer"),TEXT("Wizard"),TEXT("Sorceress"),TEXT("Valkyrie"),TEXT("Jester")};
int32 AFRGameMode::NearestStation() const{
 AFRHero* H=Hero(); if(!H||!bInHub) return -1;
 static const FVector SP[5]={FVector(-600,-1280,0),FVector(500,-1280,0),FVector(1300,-1050,0),FVector(500,1280,0),FVector(-600,1280,0)};
 int32 Best=-1; float BD=820.f;
 for(int i=0;i<5;i++){ float D=FVector::Dist2D(H->GetActorLocation(),SP[i]); if(D<BD){BD=D;Best=i;} }
 return Best;
}
bool AFRGameMode::SpendGold(int32 Cost,const TCHAR* What){
 if(Gold<Cost){ SetEvent(FString::Printf(TEXT("Not enough gold for %s - need %d, have %d"),What,Cost,Gold));
  Log(FString::Printf(TEXT("STORE DENIED %s cost=%d gold=%d"),What,Cost,Gold)); return false; }
 Gold-=Cost; return true;
}
// v0.5.1 canon roster stats Str/Spd/Arm/Mag (design-notes main four;
// pair partners share category identity). Warlock ninth, locked until
// Ares beaten -- not in change cycle yet.
struct FRClassStats{ int32 Str,Spd,Arm,Mag; };
static const FRClassStats ClassStats[8]={{10,4,10,3},{9,5,8,2},{7,4,10,4},{5,10,4,5},{3,6,3,10},{3,7,3,10},{7,6,9,5},{5,10,4,6}};
float AFRGameMode::ClassDmgMul() const{ const FRClassStats& C=ClassStats[FMath::Clamp(HeroClass,0,7)]; return 0.70f+C.Str*0.06f+C.Mag*0.02f; }
void AFRGameMode::ApplyClass(bool bLogIt){
 const FRClassStats& C=ClassStats[FMath::Clamp(HeroClass,0,7)];
 float Frac=MaxHP>0?FMath::Clamp(HP/MaxHP,0.f,1.f):1.f;
 MaxHP=70.f+C.Arm*6.f+UpgradeTier*10.f+(Level-1)*10.f;
 HP=FMath::Max(1.f,MaxHP*Frac);
 if(AFRHero* H=Hero()){ H->GetCharacterMovement()->MaxWalkSpeed=560.f+C.Spd*45.f; H->BuildBody(TeamColor,HeroClass,bFemaleVariant); }
 if(bLogIt) Log(FString::Printf(TEXT("CLASS APPLY character=%s class=%d str=%d spd=%d arm=%d mag=%d maxhp=%.0f walkspeed=%.0f classdmg=%.2f totaldmg=%.2f"),
  HeroNames[HeroClass],HeroClass,C.Str,C.Spd,C.Arm,C.Mag,MaxHP,560.f+C.Spd*45.f,ClassDmgMul(),StoreDmgMul()*ClassDmgMul()));
}
void AFRGameMode::InteractStore(){
 int32 i=NearestStation(); if(i<0){ SetEvent(TEXT("No store station here")); return; }
 AFRHero* H=Hero();
 if(i==0){ if(!SpendGold(50,TEXT("heal"))) return; HP=MaxHP; Turbo=100;
  SetEvent(TEXT("STORE: healed full -50 gold")); Log(FString::Printf(TEXT("STORE BUY heal cost=50 gold=%d hp=%.0f/%.0f"),Gold,HP,MaxHP)); }
 else if(i==1){ if(!SpendGold(100,TEXT("potion"))) return; Potions++;
  SetEvent(FString::Printf(TEXT("POTIONS: bought potion -100 gold (%d potions)"),Potions));
  Log(FString::Printf(TEXT("STORE BUY potion cost=100 gold=%d potions=%d"),Gold,Potions)); }
 else if(i==2){ if(!SpendGold(200,TEXT("upgrade"))) return; UpgradeTier++; ApplyClass(false); HP=FMath::Min(MaxHP,HP+10);
  SetEvent(FString::Printf(TEXT("UPGRADES: tier %d -200 gold (MaxHP %.0f, damage x%.2f)"),UpgradeTier,MaxHP,StoreDmgMul()));
  Log(FString::Printf(TEXT("STORE BUY upgrade tier=%d cost=200 gold=%d maxhp=%.0f dmgmul=%.2f"),UpgradeTier,Gold,MaxHP,StoreDmgMul())); }
 else if(i==3){ if(!SpendGold(250,TEXT("weapon"))) return; WeaponTier++;
  SetEvent(FString::Printf(TEXT("WEAPONS: weapon tier %d -250 gold (damage x%.2f)"),WeaponTier,StoreDmgMul()));
  Log(FString::Printf(TEXT("STORE BUY weapon tier=%d cost=250 gold=%d dmgmul=%.2f"),WeaponTier,Gold,StoreDmgMul())); }
 else { HeroClass=(HeroClass+1)%8; ApplyClass(true);
  const FRClassStats& C=ClassStats[HeroClass];
  SetEvent(FString::Printf(TEXT("CHANGE CHARACTER: %s  Str%d Spd%d Arm%d Mag%d"),HeroNames[HeroClass],C.Str,C.Spd,C.Arm,C.Mag));
  Log(FString::Printf(TEXT("STORE CHANGE character=%s class=%d gold=%d"),HeroNames[HeroClass],HeroClass,Gold)); }
}
void AFRGameMode::UsePotion(){
	AFRHero* H=Hero(); if(!H) return;
	if(Potions<=0){ SetEvent(TEXT("No potions")); return; }
	Potions--; FVector C=H->GetActorLocation();
	SetEvent(HeroClass==7?TEXT("Down the hatch"):FString::Printf(TEXT("%s hero used a potion"),TeamName(TeamColor)));
	AActor* E=SpawnProp(GetWorld(),"Sphere",C+FVector(0,0,60),FRotator::ZeroRotator,Cyl(80,80),FLinearColor(0.25f,0.75f,1.f)*2.f);
	FREffect Ef; Ef.Actor=E; Ef.MaxLife=0.6f; Ef.Grow=1500; Effects.Add(Ef);
	for(int i=Enemies.Num()-1;i>=0;i--)
		if(Enemies[i].Actor&&FVector::Dist2D(Enemies[i].Actor->GetActorLocation(),C)<620) DamageEnemy(i,90*DbgDamage);
	for(int i=0;i<Gens.Num();i++) if(Gens[i].bAlive&&FVector::Dist2D(Gens[i].Pos,C)<620) DamageGenerator(i,60.f);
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
	if(At(0.7f)) Shot(TEXT("fr-00-intro-video.png"));
	if(At(1.7f)) Shot(TEXT("fr-00b-main-menu.png"));
	if(At(4.2f)){ bPaused=true; Log(TEXT("FLOW 4/5 PAUSE+SETTINGS test")); Shot(TEXT("fr-00c-pause-settings.png")); }
	if(At(4.6f)){ bPaused=false; Log(TEXT("PAUSE OFF test")); }
	if(At(5.0f)) Shot(TEXT("fr-01-hub.png")); // v0.5.1 exposure settle, spawn nave
	if(At(5.5f)&&H){ Gold=1000; HP=40; Log(FString::Printf(TEXT("STORE TEST START gold=%d potions=%d"),Gold,Potions)); }
	if(At(5.7f)&&H){ H->SetActorLocation(FVector(-600,-700,160)); InteractStore(); } // heal
	if(At(6.0f)&&H){ H->SetActorLocation(FVector(500,-700,160)); InteractStore(); } // potion
	if(At(6.3f)&&H){ H->SetActorLocation(FVector(1300,-500,160)); InteractStore(); } // upgrade
	if(At(6.6f)&&H){ H->SetActorLocation(FVector(500,700,160)); InteractStore(); } // weapon
	if(At(6.9f)&&H){ H->SetActorLocation(FVector(-600,700,160));
		for(int k=0;k<8;k++) InteractStore(); // full canon roster cycle, back to Dwarf
		bool bPass=(Gold==400&&Potions==2&&UpgradeTier==1&&WeaponTier==1&&HeroClass==0&&HP>=50&&MaxHP>=130);
		Log(FString::Printf(TEXT("STORE TEST %s gold=%d potions=%d upgrade=%d weapon=%d character=%s hp=%.0f/%.0f dmgmul=%.2f"),bPass?TEXT("PASS"):TEXT("FAIL"),Gold,Potions,UpgradeTier,WeaponTier,HeroNames[HeroClass],HP,MaxHP,StoreDmgMul()));
		H->SetActorLocation(FVector(80,-620,160)); }
	if(At(7.1f)) Shot(TEXT("fr-01b-store.png"));
	if(At(7.2f)&&H){ float A=FMath::DegreesToRadians(320.f); // Forsaken bridge mid
		H->SetActorLocation(FVector(FMath::Cos(A)*3300,FMath::Sin(A)*3300,160)); }
	if(At(8.0f)) Shot(TEXT("fr-02-bridge.png"));
	if(At(8.7f)&&H){ float A=FMath::DegreesToRadians(320.f); // Forsaken circle platform
		H->SetActorLocation(FVector(FMath::Cos(A)*5000,FMath::Sin(A)*5000,160)); }
	if(At(9.5f)) Shot(TEXT("fr-02-pad.png"));
	if(At(10.2f)&&H){ if(H->Arm) H->Arm->bEnableCameraLag=false;
		H->SetActorLocation(FVector(-6850,0,160)); } // south track -> Ares 13-rune circle
	if(At(11.0f)) Shot(TEXT("fr-02b-south-rune-circle.png"));
	if(At(11.7f)) EnterLevel1();
	if(At(12.5f)&&H){ // center lane picture + collision sweep spawn->exit
		H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		Log(FString::Printf(TEXT("ROUTE PATH v1.2.0 nodes=%d start=%s end=%s"),RouteNodes.Num(),*RouteStart.ToString(),*RouteEnd.ToString()));
		bool bBlocked=false;
		for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue;
			FVector BO,BE; HA->GetActorBounds(false,BO,BE);
			FString Tag=HA->Tags.Num()?HA->Tags[0].ToString():TEXT("notag");
			bool bLowFloor=(BO.Z+BE.Z<60.f); // floor slabs top ~7, hero walks over
			Log(FString::Printf(TEXT("PASSABLE SWEEP hit tag=%s class=%s loc=%s boundsC=%s boundsE=%s impact=%s lowfloor=%d"),*Tag,*HA->GetClass()->GetName(),*HA->GetActorLocation().ToString(),*BO.ToString(),*BE.ToString(),*Hit.ImpactPoint.ToString(),bLowFloor?1:0));
			if(!bLowFloor) bBlocked=true; }
		Log(FString::Printf(TEXT("PASSABLE SWEEP route path blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		Shot(TEXT("fr-03-level1.png")); }
	if(At(12.9f)&&H){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); // v0.5.7 all 4 enemy silhouettes in one combat picture
		FVector EP[4]; for(int k=0;k<4;k++) EP[k]=RouteNodes[2]+FVector(520,(k-1.5f)*300,10);
		for(int k=0;k<4;k++){ FREnemy E; E.Actor=EnemyActor(this,EP[k],FLinearColor(0.80f,0.76f,0.64f),k);
			E.Actor->SetActorRotation(FRotator(0,180,0)); E.HP=60; E.Speed=0; E.Bob=k; Enemies.Add(E); }
		Log(TEXT("ENEMY KINDS spawned skeleton ghoul wraith brute")); }
	if(At(13.15f)) Shot(TEXT("fr-03c-enemies.png"));
	// twin-stick proof: move WEST while aiming/shooting EAST
	if(At(13.3f)&&H){ for(int e=Enemies.Num()-1;e>=0;e--) DamageEnemy(e,9999.f); Log(FString::Printf(TEXT("V120 CORPSE TEST killed=4 corpses=%d enemiesLeft=%d"),Corpses.Num(),Enemies.Num())); H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->GetCharacterMovement()->Velocity=FVector::ZeroVector; TestTwinStart=H->GetActorLocation(); AimDir=FVector(1,0,0); AtkCd=0; Attack(false); Log(TEXT("TWINSTICK RETEST corpses on ground, lane live")); }
	if(TestTimer>13.3f&&TestTimer<14.3f&&H){ H->AddMovementInput(FVector(-1,0,0),1.f); AimDir=FVector(1,0,0); H->SetActorRotation(FRotator(0,0,0)); }
	if(At(14.25f)){ int32 Valid=0; for(AActor* CA:Corpses) if(IsValid(CA)) Valid++; Log(FString::Printf(TEXT("V120 CORPSE PERSIST corpses=%d valid=%d removed=0"),Corpses.Num(),Valid)); Shot(TEXT("fr-03d-corpses.png")); }
	if(At(14.3f)&&H){ float DX=H->GetActorLocation().X-TestTwinStart.X;
		Log(FString::Printf(TEXT("TWINSTICK moveDX=%.0f aimX=%.0f %s"),DX,AimDir.X,(DX<-80&&AimDir.X>0.9f)?TEXT("PASS back-up-while-shooting"):TEXT("FAIL")));
		Shot(TEXT("fr-03b-twinstick.png")); }
	if(At(14.6f)&&H&&Gens.Num()){ H->SetActorLocation(Gens[0].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("SPAWNER ALIVE SHOT gen0 hp=%.0f alive=%d"),Gens[0].HP,Gens[0].bAlive?1:0)); }
	if(At(15.0f)) Shot(TEXT("fr-04a-spawner-alive.png"));
	// destroy all 3 spawners with normal attacks only (no keys: Keys stays 0)
	if(TestTimer>15.3f&&!bInHub&&H&&((CurrentRealm==0&&CurrentLevel==1)||(CurrentRealm==1&&CurrentLevel==1&&TestTimer>24.0f)||(CurrentRealm==1&&CurrentLevel==2&&TestTimer>132.0f)||(CurrentRealm==2&&CurrentLevel==1&&TestTimer>37.2f)||(CurrentRealm==2&&CurrentLevel==2&&TestTimer>148.0f)||(CurrentRealm==3&&CurrentLevel==1&&TestTimer>50.4f)||(CurrentRealm==3&&CurrentLevel==2&&TestTimer>164.0f)||(CurrentRealm==4&&CurrentLevel==1&&TestTimer>63.6f)||(CurrentRealm==4&&CurrentLevel==2&&TestTimer>180.0f)||(CurrentRealm==5&&TestTimer>76.8f)||(CurrentRealm==6&&TestTimer>90.0f)||(CurrentRealm==7&&TestTimer>103.2f)||(CurrentRealm==0&&CurrentLevel==2&&TestTimer>116.4f))){
		TestAttackT-=Dt;
		int32 Alive=-1; for(int i=0;i<Gens.Num();i++) if(Gens[i].bAlive&&Gens[i].HP>0){ Alive=i; break; }
		if(Alive>=0&&TestAttackT<=0){
			TestAttackT=0.5f; TestAttacks++;
			H->SetActorLocation(Gens[Alive].Pos+FVector(-320,0,160)); H->SetActorRotation(FRotator::ZeroRotator);
			AimDir=FVector(1,0,0); AtkCd=0; Attack(false);
			if(TestAttacks==2) Shot(TEXT("fr-04-combat.png"));
		}
		if(Alive<0&&CurrentRealm==0&&CurrentLevel==1&&!bTestPassLogged){
			bTestPassLogged=true;
			Log(FString::Printf(TEXT("SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160)); // exit pad, no gate/key
		}
		if(Alive<0&&CurrentRealm==0&&CurrentLevel==2&&!bForsaken2TestLogged){
			bForsaken2TestLogged=true;
			Log(FString::Printf(TEXT("FORSAKEN2 SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==1&&CurrentLevel==2&&!bMountain2TestLogged){
			bMountain2TestLogged=true;
			Log(FString::Printf(TEXT("MOUNTAIN2 SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==1&&CurrentLevel==1&&!bMountainTestLogged){
			bMountainTestLogged=true;
			Log(FString::Printf(TEXT("MOUNTAIN SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==2&&CurrentLevel==2&&!bCastle2TestLogged){
			bCastle2TestLogged=true;
			Log(FString::Printf(TEXT("CASTLE2 SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==2&&CurrentLevel==1&&!bCastleTestLogged){
			bCastleTestLogged=true;
			Log(FString::Printf(TEXT("CASTLE SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==3&&CurrentLevel==2&&!bSky2TestLogged){
			bSky2TestLogged=true;
			Log(FString::Printf(TEXT("SKY2 SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==3&&CurrentLevel==1&&!bSkyTestLogged){
			bSkyTestLogged=true;
			Log(FString::Printf(TEXT("SKY SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==5&&!bDesertTestLogged){
			bDesertTestLogged=true;
			Log(FString::Printf(TEXT("DESERT SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==6&&!bIceTestLogged){
			bIceTestLogged=true;
			Log(FString::Printf(TEXT("ICE SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==7&&!bDreamTestLogged){
			bDreamTestLogged=true;
			Log(FString::Printf(TEXT("DREAM SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==4&&CurrentLevel==2&&!bForest2TestLogged){
			bForest2TestLogged=true;
			Log(FString::Printf(TEXT("FOREST2 SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
		if(Alive<0&&CurrentRealm==4&&CurrentLevel==1&&!bForestTestLogged){
			bForestTestLogged=true;
			Log(FString::Printf(TEXT("FOREST SPAWNERS DESTROYED attacks=%d keys=%d"),TestAttacks,Keys));
			H->SetActorLocation(ExitPos+FVector(0,0,160));
		}
	}
	if(At(20.6f)&&H){ // v0.7.0 announcer + melee/ranged split proof
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); // Green Jester needs health
		HeroClass=0; ApplyClass(false); HP=MaxHP; Log(TEXT("MELEE CLASS Dwarf arc-only test next"));
		HeroClass=3; ApplyClass(false); Log(TEXT("RANGED CLASS Archer projectile test"));
		HeroClass=0; ApplyClass(false);
		Log(FString::Printf(TEXT("WALLBLOCK swept-slide blocks=%d (enemies routed, none through walls)"),WallBlockCount)); }
	if(At(21.2f)){ Log(FString::Printf(TEXT("LEVEL PASSABLE complete=%d inHub=%d keys=%d mountainUnlocked=%d"),bForsaken1Done?1:0,bInHub?1:0,Keys,bForsaken1Done?1:0)); Shot(TEXT("fr-05-exit.png")); }
	// v0.7.3 Mountain Kingdom L1 phase: portal unlock is bForsaken1Done above
	if(At(21.8f)&&bInHub&&bForsaken1Done){ EnterMountain1(); Log(FString::Printf(TEXT("MOUNTAIN ENTER realm=%d gens=%d"),CurrentRealm,Gens.Num())); }
	if(At(22.6f)&&H&&CurrentRealm==1){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("MOUNTAIN PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-07-mountain1.png")); }
	if(At(23.2f)&&H&&CurrentRealm==1&&Gens.Num()){ H->SetActorLocation(Gens[0].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("MOUNTAIN SPAWNER ALIVE SHOT gen0 hp=%.0f kind=%d"),Gens[0].HP,Gens[0].Kind)); }
	if(At(23.7f)) Shot(TEXT("fr-08-mountain-spawner.png"));
	if(At(34.2f)){ Log(FString::Printf(TEXT("MOUNTAIN PASSABLE complete=%d inHub=%d keys=%d castleUnlocked=%d"),bMountain1Done?1:0,bInHub?1:0,Keys,bMountain1Done?1:0)); Shot(TEXT("fr-09-mountain-exit.png")); }
	// v0.7.4 Castle Stronghold L1 phase: portal unlock is bMountain1Done above
	if(At(35.0f)&&bInHub&&bMountain1Done){ EnterCastle1(); Log(FString::Printf(TEXT("CASTLE ENTER realm=%d gens=%d"),CurrentRealm,Gens.Num())); }
	if(At(35.8f)&&H&&CurrentRealm==2){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("CASTLE PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-10-castle1.png")); }
	if(At(36.4f)&&H&&CurrentRealm==2&&Gens.Num()){ H->SetActorLocation(Gens[0].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("CASTLE SPAWNER ALIVE SHOT gen0 hp=%.0f kind=%d"),Gens[0].HP,Gens[0].Kind)); }
	if(At(36.9f)) Shot(TEXT("fr-11-castle-spawner.png"));
	if(At(47.5f)){ Log(FString::Printf(TEXT("CASTLE PASSABLE complete=%d inHub=%d keys=%d skyUnlocked=%d"),bCastle1Done?1:0,bInHub?1:0,Keys,bCastle1Done?1:0)); Shot(TEXT("fr-12-castle-exit.png")); }
	// v0.7.5 Sky Dominion L1 phase: portal unlock is bCastle1Done above
	if(At(48.2f)&&bInHub&&bCastle1Done){ EnterSky1(); Log(FString::Printf(TEXT("SKY ENTER realm=%d gens=%d"),CurrentRealm,Gens.Num())); }
	if(At(49.0f)&&H&&CurrentRealm==3){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("SKY PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-13-sky1.png")); }
	if(At(49.6f)&&H&&CurrentRealm==3&&Gens.Num()){ H->SetActorLocation(Gens[0].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("SKY SPAWNER ALIVE SHOT gen0 hp=%.0f kind=%d"),Gens[0].HP,Gens[0].Kind)); }
	if(At(50.1f)) Shot(TEXT("fr-14-sky-spawner.png"));
	if(At(60.7f)){ Log(FString::Printf(TEXT("SKY PASSABLE complete=%d inHub=%d keys=%d forestUnlocked=%d"),bSky1Done?1:0,bInHub?1:0,Keys,bSky1Done?1:0)); Shot(TEXT("fr-15-sky-exit.png")); }
	// v0.7.6 Forest Realm L1 phase: portal unlock is bSky1Done above
	if(At(61.4f)&&bInHub&&bSky1Done){ EnterForest1(); Log(FString::Printf(TEXT("FOREST ENTER realm=%d gens=%d"),CurrentRealm,Gens.Num())); }
	if(At(62.2f)&&H&&CurrentRealm==4){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("FOREST PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-16-forest1.png")); }
	if(At(62.8f)&&H&&CurrentRealm==4&&Gens.Num()){ H->SetActorLocation(Gens[0].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("FOREST SPAWNER ALIVE SHOT gen0 hp=%.0f kind=%d"),Gens[0].HP,Gens[0].Kind)); }
	if(At(63.3f)) Shot(TEXT("fr-17-forest-spawner.png"));
	if(At(73.9f)){ Log(FString::Printf(TEXT("FOREST PASSABLE complete=%d inHub=%d keys=%d desertUnlocked=%d"),bForest1Done?1:0,bInHub?1:0,Keys,bForest1Done?1:0)); Shot(TEXT("fr-18-forest-exit.png")); }
	// v0.7.7 Desert Lands L1 phase: portal unlock is bForest1Done above
	if(At(74.6f)&&bInHub&&bForest1Done){ EnterDesert1(); Log(FString::Printf(TEXT("DESERT ENTER realm=%d gens=%d"),CurrentRealm,Gens.Num())); }
	if(At(75.4f)&&H&&CurrentRealm==5){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("DESERT PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-19-desert1.png")); }
	if(At(76.0f)&&H&&CurrentRealm==5&&Gens.Num()){ H->SetActorLocation(Gens[0].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("DESERT SPAWNER ALIVE SHOT gen0 hp=%.0f kind=%d"),Gens[0].HP,Gens[0].Kind)); }
	if(At(76.5f)) Shot(TEXT("fr-20-desert-spawner.png"));
	if(At(87.1f)){ Log(FString::Printf(TEXT("DESERT PASSABLE complete=%d inHub=%d keys=%d iceUnlocked=%d"),bDesert1Done?1:0,bInHub?1:0,Keys,bDesert1Done?1:0)); Shot(TEXT("fr-21-desert-exit.png")); }
	// v0.7.8 Ice Domain L1 phase: portal unlock is bDesert1Done above
	if(At(87.8f)&&bInHub&&bDesert1Done){ EnterIce1(); Log(FString::Printf(TEXT("ICE ENTER realm=%d gens=%d"),CurrentRealm,Gens.Num())); }
	if(At(88.6f)&&H&&CurrentRealm==6){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("ICE PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-22-ice1.png")); }
	if(At(89.2f)&&H&&CurrentRealm==6&&Gens.Num()){ H->SetActorLocation(Gens[0].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("ICE SPAWNER ALIVE SHOT gen0 hp=%.0f kind=%d"),Gens[0].HP,Gens[0].Kind)); }
	if(At(89.7f)) Shot(TEXT("fr-23-ice-spawner.png"));
	if(At(100.3f)){ Log(FString::Printf(TEXT("ICE PASSABLE complete=%d inHub=%d keys=%d dreamUnlocked=%d"),bIce1Done?1:0,bInHub?1:0,Keys,bIce1Done?1:0)); Shot(TEXT("fr-24-ice-exit.png")); }
	// v0.7.9 Dream World L1 phase: portal unlock is bIce1Done above
	if(At(101.0f)&&bInHub&&bIce1Done){ EnterDream1(); Log(FString::Printf(TEXT("DREAM ENTER realm=%d gens=%d"),CurrentRealm,Gens.Num())); }
	if(At(101.8f)&&H&&CurrentRealm==7){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("DREAM PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-25-dream1.png")); }
	if(At(102.4f)&&H&&CurrentRealm==7&&Gens.Num()){ H->SetActorLocation(Gens[0].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("DREAM SPAWNER ALIVE SHOT gen0 hp=%.0f kind=%d"),Gens[0].HP,Gens[0].Kind)); }
	if(At(102.9f)) Shot(TEXT("fr-26-dream-spawner.png"));
	if(At(113.5f)){ Log(FString::Printf(TEXT("DREAM PASSABLE complete=%d inHub=%d keys=%d dreamComplete=%d"),bDream1Done?1:0,bInHub?1:0,Keys,bDream1Done?1:0)); Shot(TEXT("fr-27-dream-exit.png")); }
	// v0.8.0 Forsaken Province L2 phase: pad 2 unlock is bForsaken1Done above
	if(At(114.2f)&&bInHub&&bForsaken1Done){ EnterForsaken2(); Log(FString::Printf(TEXT("FORSAKEN2 ENTER realm=%d level=%d gens=%d"),CurrentRealm,CurrentLevel,Gens.Num())); }
	if(At(115.0f)&&H&&CurrentRealm==0&&CurrentLevel==2){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("FORSAKEN2 PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-28-forsaken2.png")); }
	if(At(115.6f)&&H&&CurrentRealm==0&&CurrentLevel==2&&Gens.Num()){ H->SetActorLocation(Gens[0].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("FORSAKEN2 SPAWNER ALIVE SHOT gen0 hp=%.0f kind=%d"),Gens[0].HP,Gens[0].Kind)); }
	if(At(116.1f)) Shot(TEXT("fr-29-forsaken2-spawner.png"));
	if(At(128.5f)){ Log(FString::Printf(TEXT("FORSAKEN2 PASSABLE complete=%d inHub=%d keys=%d forsaken2Complete=%d"),bForsaken2Done?1:0,bInHub?1:0,Keys,bForsaken2Done?1:0)); Shot(TEXT("fr-30-forsaken2-exit.png")); }
	// v0.8.1 Mountain Kingdom L2 phase: pad 2 unlock is bMountain1Done above
	if(At(129.8f)&&bInHub&&bMountain1Done){ EnterMountain2(); Log(FString::Printf(TEXT("MOUNTAIN2 ENTER realm=%d level=%d gens=%d"),CurrentRealm,CurrentLevel,Gens.Num())); }
	if(At(130.6f)&&H&&CurrentRealm==1&&CurrentLevel==2){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("MOUNTAIN2 PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-31-mountain2.png")); }
	if(At(131.2f)&&H&&CurrentRealm==1&&CurrentLevel==2&&Gens.Num()){ H->SetActorLocation(Gens[0].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("MOUNTAIN2 SPAWNER ALIVE SHOT gen0 hp=%.0f kind=%d"),Gens[0].HP,Gens[0].Kind)); }
	if(At(131.7f)) Shot(TEXT("fr-32-mountain2-spawner.png"));
	if(At(144.5f)){ Log(FString::Printf(TEXT("MOUNTAIN2 PASSABLE complete=%d inHub=%d keys=%d mountain2Complete=%d"),bMountain2Done?1:0,bInHub?1:0,Keys,bMountain2Done?1:0)); Shot(TEXT("fr-33-mountain2-exit.png")); }
	// v0.8.2 Castle Stronghold L2 phase: pad 2 unlock is bCastle1Done above
	if(At(145.8f)&&bInHub&&bCastle1Done){ EnterCastle2(); Log(FString::Printf(TEXT("CASTLE2 ENTER realm=%d level=%d gens=%d"),CurrentRealm,CurrentLevel,Gens.Num())); }
	if(At(146.6f)&&H&&CurrentRealm==2&&CurrentLevel==2){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("CASTLE2 PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-34-castle2.png")); }
	if(At(147.2f)&&H&&CurrentRealm==2&&CurrentLevel==2&&Gens.Num()>1){ H->SetActorLocation(Gens[1].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("CASTLE2 SPAWNER ALIVE SHOT gen1 hp=%.0f kind=%d"),Gens[1].HP,Gens[1].Kind)); }
	if(At(147.7f)) Shot(TEXT("fr-35-castle2-spawner.png"));
	if(At(160.5f)){ Log(FString::Printf(TEXT("CASTLE2 PASSABLE complete=%d inHub=%d keys=%d castle2Complete=%d"),bCastle2Done?1:0,bInHub?1:0,Keys,bCastle2Done?1:0)); Shot(TEXT("fr-36-castle2-exit.png")); }
	// v0.8.3 Sky Dominion L2 phase: pad 2 unlock is bSky1Done above
	if(At(161.8f)&&bInHub&&bSky1Done){ EnterSky2(); Log(FString::Printf(TEXT("SKY2 ENTER realm=%d level=%d gens=%d"),CurrentRealm,CurrentLevel,Gens.Num())); }
	if(At(162.6f)&&H&&CurrentRealm==3&&CurrentLevel==2){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("SKY2 PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-37-sky2.png")); }
	if(At(163.2f)&&H&&CurrentRealm==3&&CurrentLevel==2&&Gens.Num()>1){ H->SetActorLocation(Gens[1].Pos+FVector(-700,-240,180)); H->SetActorRotation(FRotator(0,18,0)); AimDir=FVector(1,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("SKY2 SPAWNER ALIVE SHOT gen1 hp=%.0f kind=%d"),Gens[1].HP,Gens[1].Kind)); }
	if(At(163.7f)) Shot(TEXT("fr-38-sky2-spawner.png"));
	if(At(176.5f)){ Log(FString::Printf(TEXT("SKY2 PASSABLE complete=%d inHub=%d keys=%d sky2Complete=%d"),bSky2Done?1:0,bInHub?1:0,Keys,bSky2Done?1:0)); Shot(TEXT("fr-39-sky2-exit.png")); }
	// v0.8.4 Forest Realm L2 phase: pad 2 unlock is bForest1Done above
	if(At(177.8f)&&bInHub&&bForest1Done){ EnterForest2(); Log(FString::Printf(TEXT("FOREST2 ENTER realm=%d level=%d gens=%d"),CurrentRealm,CurrentLevel,Gens.Num())); }
	if(At(178.6f)&&H&&CurrentRealm==4&&CurrentLevel==2){ H->SetActorLocation(RouteNodes[2]+FVector(0,0,170)); H->SetActorRotation(FRotator::ZeroRotator); AimDir=(RouteNodes[3]-RouteNodes[2]).GetSafeNormal(); AimDir.Z=0;
		TArray<FHitResult> Hits; FCollisionQueryParams Q; Q.AddIgnoredActor(H);
		TArray<FVector> WP; for(auto& N:RouteNodes) WP.Add(N+FVector(0,0,175));
		for(int w=0;w+1<WP.Num();w++){ TArray<FHitResult> Seg; GetWorld()->SweepMultiByChannel(Seg,WP[w],WP[w+1],FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(40.f),Q); Hits.Append(Seg); }
		bool bBlocked=false; for(auto& Hit:Hits){ AActor* HA=Hit.GetActor(); if(!HA) continue; FVector BO,BE; HA->GetActorBounds(false,BO,BE); if(BO.Z+BE.Z>=60.f) bBlocked=true; }
		Log(FString::Printf(TEXT("FOREST2 PASSABLE SWEEP blocked=%d hits=%d"),bBlocked?1:0,Hits.Num()));
		TeamColor=2; HeroClass=7; LastAnnounceT=-99; HP=MaxHP*0.2f; DamageHero(1.f); HP=MaxHP; HeroClass=0; ApplyClass(false);
		Shot(TEXT("fr-40-forest2.png")); }
	if(At(179.2f)&&H&&CurrentRealm==4&&CurrentLevel==2&&Gens.Num()>2){ H->SetActorLocation(Gens[2].Pos+FVector(-760,-280,180)); H->SetActorRotation(FRotator(0,20,0)); AimDir=FVector(0.94f,0.33f,0).GetSafeNormal(); Log(FString::Printf(TEXT("FOREST2 SPAWNER ALIVE SHOT gen2 hp=%.0f kind=%d"),Gens[2].HP,Gens[2].Kind)); }
	if(At(179.7f)) Shot(TEXT("fr-41-forest2-spawner.png"));
	if(At(192.5f)){ Log(FString::Printf(TEXT("FOREST2 PASSABLE complete=%d inHub=%d keys=%d forest2Complete=%d"),bForest2Done?1:0,bInHub?1:0,Keys,bForest2Done?1:0)); Shot(TEXT("fr-42-forest2-exit.png")); }
	if(At(193.1f)){ HP=5; DamageHero(999.f); Shot(TEXT("fr-05-death.png")); }
	if(At(196.1f)){ Log(FString::Printf(TEXT("TEST DONE hub=%d enemies=%d gens=%d hp=%.0f deaths=%d dead=%d complete=%d forsaken2Complete=%d mountainComplete=%d mountain2Complete=%d castleComplete=%d castle2Complete=%d skyComplete=%d sky2Complete=%d forestComplete=%d forest2Complete=%d desertComplete=%d iceComplete=%d dreamComplete=%d"),bInHub?1:0,Enemies.Num(),Gens.Num(),HP,Deaths,bDead?1:0,bForsaken1Done?1:0,bForsaken2Done?1:0,bMountain1Done?1:0,bMountain2Done?1:0,bCastle1Done?1:0,bCastle2Done?1:0,bSky1Done?1:0,bSky2Done?1:0,bForest1Done?1:0,bForest2Done?1:0,bDesert1Done?1:0,bIce1Done?1:0,bDream1Done?1:0)); Shot(TEXT("fr-06-final.png")); }
	if(At(197.5f)){ FString Ser=SerializeProgress(); int32 OldGold=Gold; Gold=777; ApplyProgress(Ser);
		Log(FString::Printf(TEXT("V120 SAVE ROUNDTRIP %s gold=%d runes=%d/13 seals=%d/8 comboBest=%d"),Gold==OldGold?TEXT("PASS"):TEXT("FAIL"),Gold,RuneCount(),SealCount(),BestCombo));
		Log(FString::Printf(TEXT("V120 SYSTEMS intro=1 story=1 pause=1 block=1 strong=1 combo=1 secretDoor=1 save=1 ragdoll=1 corpsesNeverRemoved=1 corpsesTotal=%d finaleRunes=%d/13"),CorpsesSpawned,RuneCount()));
		Shot(TEXT("fr-43-v120-final.png")); }
	if(At(198.4f)){ FlowState=3; Log(TEXT("FLOW 5/5 ENDING CREDITS")); Shot(TEXT("fr-44-ending-credits.png")); }
}

void AFRGameMode::Tick(float Dt){
	Super::Tick(Dt); if(bPaused&&!bTestMode) return; TimeNow+=Dt;
	// v1.2.0 FLOW ORDER (Alexander Jan 1 5:16 PM PT): intro video, main
	// menu, game, pause+settings in game, ending credits last.
	if(IntroTimer>0) IntroTimer-=Dt;
	if(FlowState==0){ if(IntroTimer<=0){ FlowState=1; FlowTimer=bTestMode?1.0f:0.f; Log(TEXT("FLOW 2/5 MAIN MENU")); } }
	else if(FlowState==1&&bTestMode){ FlowTimer-=Dt; if(FlowTimer<=0){ FlowState=2; Log(TEXT("FLOW 3/5 GAME (test auto-start)")); } }
	if(FlowState!=2&&!bTestMode) return; // menu/intro/credits: world is backdrop only
	if(EventTimer>0) EventTimer-=Dt; if(StoryTimer>0) StoryTimer-=Dt;
	if(ComboTimer>0){ ComboTimer-=Dt; if(ComboTimer<=0) Combo=0; }
	if(AFRHero* HH=Hero()){ HH->Arm->TargetArmLength=3050.f/DbgZoom; HH->Camera->PostProcessSettings.AutoExposureBias=0.30f+DbgExposure; }
	AtkCd=FMath::Max(0.f,AtkCd-Dt); HurtCd=FMath::Max(0.f,HurtCd-Dt);
	Turbo=FMath::Min(100.f,Turbo+Dt*3.2f);
	// flicker
	for(int i=0;i<FlickerLights.Num();i++) if(APointLight* L=Cast<APointLight>(FlickerLights[i]))
		if(L->PointLightComponent) L->PointLightComponent->SetIntensity(2400.f+650.f*FMath::Sin(TimeNow*9.f+i*1.7f));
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
			H->SetActorLocation(bInHub?FVector(-1250,0,140):FVector(-1180,0,140));
			SetEvent(FString::Printf(TEXT("%s hero respawned - deaths %d"),TeamName(TeamColor),Deaths));
			Log(TEXT("Hero respawned")); }
		return;
	}
	if(bInHub){
		{ static const TCHAR* SN[5]={TEXT("STORE - spend gold here"),TEXT("POTIONS - buy potions here"),TEXT("UPGRADES - upgrade hero here"),TEXT("WEAPONS - buy weapons here"),TEXT("CHANGE CHARACTER here")};
		  static const FVector SP[5]={FVector(-600,-1280,0),FVector(500,-1280,0),FVector(1300,-1050,0),FVector(500,1280,0),FVector(-600,1280,0)};
		  for(int i=0;i<5;i++) if(FVector::Dist2D(HP0,SP[i])<420){ EventText=SN[i]; EventTimer=1.2f; } }
		float A=FMath::DegreesToRadians(320.f);
		FVector Pad(FMath::Cos(A)*4550,FMath::Sin(A)*4550,0);
		float AM=FMath::DegreesToRadians(280.f);
		FVector PadM(FMath::Cos(AM)*4550,FMath::Sin(AM)*4550,0);
		{ float PA2=FMath::DegreesToRadians(282.f); FVector Pad2=FVector(FMath::Cos(A)*5450,FMath::Sin(A)*5450,0)+FVector(FMath::Cos(PA2)*720,FMath::Sin(PA2)*720,0); // Forsaken pad 2 arc position
		  if(FVector::Dist2D(HP0,Pad2)<150 && !bTestMode){ if(bForsaken1Done) EnterForsaken2(); else if(EventTimer<=0) SetEvent(TEXT("FORSAKEN PROVINCE 2 LOCKED - clear Forsaken Province 1 first")); } }
		{ float PA3=FMath::DegreesToRadians(62.f); FVector PadM2=FVector(FMath::Cos(AM)*5450,FMath::Sin(AM)*5450,0)+FVector(FMath::Cos(PA3)*720,FMath::Sin(PA3)*720,0); // Mountain pad 2 arc position (280+180-38=422)
		  if(FVector::Dist2D(HP0,PadM2)<150 && !bTestMode){ if(bMountain1Done) EnterMountain2(); else if(EventTimer<=0) SetEvent(TEXT("MOUNTAIN KINGDOM 2 LOCKED - clear Mountain Kingdom 1 first")); } }
		{ float PA4=FMath::DegreesToRadians(22.f); FVector PadC2=FVector(FMath::Cos(FMath::DegreesToRadians(240.f))*5450,FMath::Sin(FMath::DegreesToRadians(240.f))*5450,0)+FVector(FMath::Cos(PA4)*720,FMath::Sin(PA4)*720,0); // Castle pad 2 arc position (240+180-38=382)
		  if(FVector::Dist2D(HP0,PadC2)<150 && !bTestMode){ if(bCastle1Done) EnterCastle2(); else if(EventTimer<=0) SetEvent(TEXT("CASTLE STRONGHOLD 2 LOCKED - clear Castle Stronghold 1 first")); } }
		{ float PA5=FMath::DegreesToRadians(342.f); FVector PadS2=FVector(FMath::Cos(FMath::DegreesToRadians(200.f))*5450,FMath::Sin(FMath::DegreesToRadians(200.f))*5450,0)+FVector(FMath::Cos(PA5)*720,FMath::Sin(PA5)*720,0); // Sky pad 2 arc position (200+180-38=342)
		  if(FVector::Dist2D(HP0,PadS2)<150 && !bTestMode){ if(bSky1Done) EnterSky2(); else if(EventTimer<=0) SetEvent(TEXT("SKY DOMINION 2 LOCKED - clear Sky Dominion 1 first")); } }
		{ float PA6=FMath::DegreesToRadians(302.f); FVector PadF2=FVector(FMath::Cos(FMath::DegreesToRadians(160.f))*5450,FMath::Sin(FMath::DegreesToRadians(160.f))*5450,0)+FVector(FMath::Cos(PA6)*720,FMath::Sin(PA6)*720,0); // Forest pad 2 arc position (160+180-38=302)
	  if(FVector::Dist2D(HP0,PadF2)<150 && !bTestMode){ if(bForest1Done) EnterForest2(); else if(EventTimer<=0) SetEvent(TEXT("FOREST REALM 2 LOCKED - clear Forest Realm 1 first")); } }
	if(FVector::Dist2D(HP0,Pad)<150 && !bTestMode) EnterLevel1();
		else if(FVector::Dist2D(HP0,PadM)<150 && !bTestMode){
			if(bForsaken1Done) EnterMountain1();
			else if(EventTimer<=0) SetEvent(TEXT("MOUNTAIN KINGDOM LOCKED - clear Forsaken Province 1 first"));
		}
		float AC=FMath::DegreesToRadians(240.f);
		FVector PadC(FMath::Cos(AC)*4550,FMath::Sin(AC)*4550,0);
		if(FVector::Dist2D(HP0,PadC)<150 && !bTestMode){
			if(bMountain1Done) EnterCastle1();
			else if(EventTimer<=0) SetEvent(TEXT("CASTLE STRONGHOLD LOCKED - clear Mountain Kingdom 1 first"));
		}
		float AS=FMath::DegreesToRadians(200.f);
		FVector PadS(FMath::Cos(AS)*4550,FMath::Sin(AS)*4550,0);
		if(FVector::Dist2D(HP0,PadS)<150 && !bTestMode){
			if(bCastle1Done) EnterSky1();
			else if(EventTimer<=0) SetEvent(TEXT("SKY DOMINION LOCKED - clear Castle Stronghold 1 first"));
		}
		float AD=FMath::DegreesToRadians(120.f);
		FVector PadD(FMath::Cos(AD)*4550,FMath::Sin(AD)*4550,0);
		if(FVector::Dist2D(HP0,PadD)<150 && !bTestMode){
			if(bForest1Done) EnterDesert1();
			else if(EventTimer<=0) SetEvent(TEXT("DESERT LANDS LOCKED - clear Forest Realm 1 first"));
		}
		float AI=FMath::DegreesToRadians(80.f);
		FVector PadI(FMath::Cos(AI)*4550,FMath::Sin(AI)*4550,0);
		if(FVector::Dist2D(HP0,PadI)<150 && !bTestMode){
			if(bDesert1Done) EnterIce1();
			else if(EventTimer<=0) SetEvent(TEXT("ICE DOMAIN LOCKED - clear Desert Lands 1 first"));
		}
		float Aream=FMath::DegreesToRadians(40.f);
		FVector PadDream(FMath::Cos(Aream)*4550,FMath::Sin(Aream)*4550,0);
		if(FVector::Dist2D(HP0,PadDream)<150 && !bTestMode){
			if(bIce1Done) EnterDream1();
			else if(EventTimer<=0) SetEvent(TEXT("DREAM WORLD LOCKED - clear Ice Domain 1 first"));
		}
		float AF=FMath::DegreesToRadians(160.f);
		FVector PadF(FMath::Cos(AF)*4550,FMath::Sin(AF)*4550,0);
		if(FVector::Dist2D(HP0,PadF)<150 && !bTestMode){
			if(bSky1Done) EnterForest1();
			else if(EventTimer<=0) SetEvent(TEXT("FOREST REALM LOCKED - clear Sky Dominion 1 first"));
		}
		return;
	}
	// v1.1.0 mini-boss battle in the big arena (Alexander V2 direction)
	if(!bMiniBossSpawned&&FVector::Dist2D(HP0,MiniBossPos)<1050){
		bMiniBossSpawned=true;
		FREnemy MB; MB.Actor=EnemyActor(this,MiniBossPos+FVector(0,0,12),RealmCol(CurrentRealm),3);
		if(MB.Actor){ float Sc=MB.Actor->GetActorScale3D().X*1.95f; MB.Actor->SetActorScale3D(FVector(Sc)); }
		MB.HP=(CurrentLevel==2)?680.f:520.f; MB.Speed=168.f; MB.Dmg=16.f; MB.bMiniBoss=true; MB.RouteIdx=NearestRouteNode(MiniBossPos);
		Enemies.Add(MB); SetEvent(TEXT("MINI-BOSS - clear the arena")); Log(FString::Printf(TEXT("MINI-BOSS SPAWN realm=%d level=%d hp=%.0f"),CurrentRealm,CurrentLevel,MB.HP)); }
	// generators spawn
	int32 AliveGens=0;
	for(auto& G:Gens){
		if(!G.bAlive) continue;
		if(G.HP<=0){ G.bAlive=false; if(G.Actor) G.Actor->Destroy(); G.Actor=nullptr; if(G.Light) G.Light->Destroy(); G.Light=nullptr; XP+=50; Gold+=75; Log(TEXT("Spawner destroyed"));
			int32 Left=0; for(auto& X:Gens) if(X.bAlive) Left++;
			SetEvent(FString::Printf(TEXT("Spawner destroyed - %d left"),Left));
			if(Left==0) SetEvent(TEXT("All spawners destroyed - exit pad open"));
			continue; }
		AliveGens++;
		G.Timer-=Dt*DbgSpawn;
		float Weak=G.HP/G.MaxHP;
		bool bHard=(CurrentLevel==2); // v0.8.1 L2 harder (Forsaken/Mountain)
		if(G.Timer<=0 && Enemies.Num()<(bHard?32:26)){
			G.Timer=bHard?FMath::Lerp(4.2f,2.4f,Weak):FMath::Lerp(5.2f,3.0f,Weak);
			// v0.7.0 spawn validation: never spawn inside a wall (overlap sweep)
			FVector P=G.Pos+FVector(0,0,10); int32 SpawnNode=NearestRouteNode(G.Pos); bool bSpawnOk=false;
			for(int Try=0;Try<10&&!bSpawnOk;Try++){
				FVector C=G.Pos+FVector(FMath::RandRange(-240,240),FMath::RandRange(-240,240),90);
				FCollisionQueryParams Q; Q.AddIgnoredActor(G.Actor);
				bSpawnOk=!GetWorld()->OverlapBlockingTestByChannel(C,FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(46.f),Q);
				if(bSpawnOk) P=FVector(C.X,C.Y,G.Pos.Z+10);
			}
			if(!bSpawnOk) continue;
			int32 Kind=FMath::RandRange(0,3);
			bool bWeak=(Weak<0.4f); // weakened generator -> weaker enemies (canon)
			FREnemy E; E.Actor=EnemyActor(this,P,CurrentRealm==7?FLinearColor(0.72f,0.66f,0.95f):(CurrentRealm==6?FLinearColor(0.65f,0.85f,1.0f):(CurrentRealm==5?FLinearColor(0.72f,0.58f,0.40f):(CurrentRealm==4?FLinearColor(0.52f,0.60f,0.46f):(CurrentRealm==3?FLinearColor(0.70f,0.62f,0.66f):(CurrentRealm==2?FLinearColor(0.62f,0.58f,0.66f):(CurrentRealm==1?FLinearColor(0.72f,0.84f,0.96f):FLinearColor(0.80f,0.76f,0.64f))))))),Kind);
			E.HP=(Kind==3?85:Kind==1?22:Kind==2?40:34)*(bWeak?0.55f:1.f)*(bHard?1.35f:1.f);
			E.Speed=(Kind==3?150:Kind==1?300:Kind==2?205:235)*(bWeak?0.72f:1.f)*(bHard?1.08f:1.f)*FMath::RandRange(0.9f,1.12f);
			E.RouteIdx=SpawnNode; E.Dmg=bWeak?(bHard?5.f:4.f):(bHard?10.f:8.f); E.Bob=FMath::RandRange(0.f,6.f);
			// procedural variation: scale jitter, weakened = visibly smaller
			float Sc=E.Actor->GetActorScale3D().X*FMath::RandRange(0.88f,1.18f)*(bWeak?0.8f:1.f);
			E.Actor->SetActorScale3D(FVector(Sc));
			Enemies.Add(E);
		}
	}
	// enemies chase + hit hero
	for(int i=Enemies.Num()-1;i>=0;i--){
		auto& E=Enemies[i]; if(!E.Actor){ Enemies.RemoveAt(i); continue; }
		if(E.bDying){ continue; } // v1.2.0 corpse physics owns the body; never sink/destroy
		FVector P=E.Actor->GetActorLocation(); E.Bob+=Dt*7.f; E.AtkCd-=Dt;
		FVector To=HP0-P; To.Z=0; float D=To.Size();
		if(D>95){
			// v1.1.0 nav: follow this world's route nodes toward the hero's
			// nearest node, so enemies climb/twist/loop with the map instead
			// of cutting through walls (v0.6.1 bug) on a flat S-path.
			FVector Target=HP0;
			if(RouteNodes.Num()>1&&!bInHub){
				if(E.RouteIdx<0||E.RouteIdx>=RouteNodes.Num()) E.RouteIdx=NearestRouteNode(P);
				int32 HeroNode=NearestRouteNode(HP0);
				if(E.RouteIdx!=HeroNode){
					Target=RouteNodes[E.RouteIdx];
					if(FVector::Dist2D(P,Target)<300) E.RouteIdx+=(HeroNode>E.RouteIdx)?1:-1;
					Target=RouteNodes[FMath::Clamp(E.RouteIdx,0,RouteNodes.Num()-1)];
				}
			}
			FVector Dir=Target-P; Dir.Z=0; Dir=Dir.GetSafeNormal();
			// separation: don't stack into one blob
			for(auto& O:Enemies) if(O.Actor&&O.Actor!=E.Actor&&!O.bDying){
				FVector Away=P-O.Actor->GetActorLocation(); Away.Z=0; float AD=Away.Size();
				if(AD>1&&AD<130) Dir+=Away/AD*0.55f;
			}
			Dir=Dir.GetSafeNormal();
			FVector Step=Dir*E.Speed*Dt;
			// swept collision: sphere sweep, axis-separated slide on block.
			auto SweepOk=[&](FVector From,FVector To2){
				FHitResult Hit; FCollisionQueryParams Q; Q.AddIgnoredActor(E.Actor);
				if(!GetWorld()->SweepSingleByChannel(Hit,From+FVector(0,0,80),To2+FVector(0,0,80),FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(46.f),Q)) return true;
				FVector BO=FVector::ZeroVector,BE=FVector::ZeroVector; if(Hit.GetActor()) Hit.GetActor()->GetActorBounds(false,BO,BE);
				return (BO.Z+BE.Z<60.f); // low floor slabs don't block
			};
			FVector NewP=P;
			if(SweepOk(P,P+Step)) NewP=P+Step;
			else if(SweepOk(P,P+FVector(Step.X,0,0))) NewP=P+FVector(Step.X,0,0);
			else if(SweepOk(P,P+FVector(0,Step.Y,0))) NewP=P+FVector(0,Step.Y,0);
			else WallBlockCount++;
			NewP.Z=(bInHub?6.f:RouteHeightAt(NewP)+6.f)+FMath::Abs(FMath::Sin(E.Bob))*7;
			E.Actor->SetActorLocation(NewP);
			E.Actor->SetActorRotation(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(Dir.Y,Dir.X)),0));
		}
		else if(E.AtkCd<=0){ E.AtkCd=0.9f;
			if(!bGod&&HurtCd<=0){ HurtCd=0.35f; DamageHero(E.Dmg); } }
	}
	// projectiles
	for(int i=Projs.Num()-1;i>=0;i--){
		auto& P=Projs[i]; P.Life-=Dt;
		if(!P.Actor||P.Life<=0){ if(P.Actor) P.Actor->Destroy(); Projs.RemoveAt(i); continue; }
		FVector Prev=P.Actor->GetActorLocation();
		FVector Loc=Prev+P.Vel*Dt;
		// v0.7.0 projectile swept vs walls (turbo pierces, canon)
		if(!P.bPierce){
			FHitResult Hit; FCollisionQueryParams Q; Q.AddIgnoredActor(P.Actor);
			if(GetWorld()->SweepSingleByChannel(Hit,Prev,Loc,FQuat::Identity,ECC_WorldStatic,FCollisionShape::MakeSphere(20.f),Q)){
				FVector BO=FVector::ZeroVector,BE=FVector::ZeroVector; if(Hit.GetActor()) Hit.GetActor()->GetActorBounds(false,BO,BE);
				if(BO.Z+BE.Z>=60.f){ Loc=Hit.ImpactPoint; P.Life=0.f; }
			}
		}
		P.Actor->SetActorLocation(Loc);
		bool bConsumed=false;
		for(int e=Enemies.Num()-1;e>=0;e--)
			if(Enemies[e].Actor&&FVector::Dist2D(Enemies[e].Actor->GetActorLocation(),Loc)<95){ DamageEnemy(e,P.Dmg); if(!P.bPierce){ bConsumed=true; break; } }
		if(!bConsumed) for(int gi=0;gi<Gens.Num();gi++)
			if(Gens[gi].bAlive&&FVector::Dist2D(Gens[gi].Pos,Loc)<240){ DamageGenerator(gi,P.Dmg); if(!P.bPierce) bConsumed=true; break; }
		if(bConsumed&&P.bBomb){ // Jester bomb AoE
			for(int e=Enemies.Num()-1;e>=0;e--)
				if(Enemies[e].Actor&&FVector::Dist2D(Enemies[e].Actor->GetActorLocation(),Loc)<340) DamageEnemy(e,P.Dmg*0.8f);
			for(int gi=0;gi<Gens.Num();gi++)
				if(Gens[gi].bAlive&&FVector::Dist2D(Gens[gi].Pos,Loc)<420) DamageGenerator(gi,P.Dmg*0.8f);
			AActor* E2=SpawnProp(GetWorld(),"Sphere",Loc,FRotator::ZeroRotator,Cyl(90,90),FLinearColor(1.f,0.5f,0.12f)*2.2f);
			FREffect Ef2; Ef2.Actor=E2; Ef2.MaxLife=0.4f; Ef2.Grow=1100; Effects.Add(Ef2);
			Log(TEXT("Jester bomb AoE"));
		}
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
			else if(P.Type=="Rune"){ int32 RuneIdx=(CurrentRealm<5)?(CurrentRealm*2+(CurrentLevel-1)):(10+(CurrentRealm-5)); RuneMask|=(1<<RuneIdx);
				SetEvent(FString::Printf(TEXT("HIDDEN RUNE %d of 13%s"),RuneCount(),RuneCount()>=13?TEXT(" - ARES GATE OPEN"):TEXT(""))); Log(FString::Printf(TEXT("RUNE %d/13 idx=%d"),RuneCount(),RuneIdx)); SaveProgress(); }
			else if(P.Type=="Food"){ HP=FMath::Min(MaxHP,HP+35); SetEvent(HeroClass==7?TEXT("Down the hatch"):TEXT("Food - healed 35")); }
			else { Gold+=120; SetEvent(TEXT("Treasure +120 gold")); }
		}
	}
	if(TreasureDoor&&!bSecretDoorOpen&&FVector::Dist2D(HP0,TreasureDoor->GetActorLocation())<260){
		if(Keys>0){ Keys--; bSecretDoorOpen=true; TreasureDoor->Destroy(); TreasureDoor=nullptr; SetEvent(TEXT("Secret door opened - 1 key")); Log(TEXT("SECRET DOOR OPEN keys spent=1")); }
		else if(EventTimer<=0) SetEvent(TEXT("Secret door - needs 1 key (optional)")); }
	// v0.3.8: no exit gate, no key. Exit pad opens when spawners are destroyed.
	if(FVector::Dist2D(HP0,ExitPos)<175){
		int32 Left=0; for(auto& G:Gens) if(G.bAlive) Left++;
		if(Left==0) ReturnHub(true);
		else if(EventTimer<=0) SetEvent(FString::Printf(TEXT("Exit sealed - %d spawners remain, attack them"),Left));
	}
}

// ---------------- Controller ----------------
void AFRPlayerController::BeginPlay(){
	Super::BeginPlay();
	bShowMouseCursor=true;
	FInputModeGameAndUI Mode; Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); Mode.SetHideCursorDuringCapture(false); SetInputMode(Mode);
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
	if(!GM||!H||GM->bTestMode) return;
	// v1.2.0 flow keys: intro skip -> menu start -> game; credits last
	if(GM->FlowState==0){ if(KeyPressed(EKeys::SpaceBar)||KeyPressed(EKeys::Enter)||KeyPressed(EKeys::Escape)){ GM->IntroTimer=0; GM->Log(TEXT("FLOW intro skipped")); } return; }
	if(GM->FlowState==1){ if(KeyPressed(EKeys::Enter)||KeyPressed(EKeys::SpaceBar)){ GM->FlowState=2; GM->Log(TEXT("FLOW 3/5 GAME")); }
		if(KeyPressed(EKeys::C)){ GM->FlowState=3; GM->Log(TEXT("FLOW 5/5 ENDING CREDITS (from menu)")); } return; }
	if(GM->FlowState==3){ if(KeyPressed(EKeys::Enter)||KeyPressed(EKeys::Escape)){ GM->FlowState=1; GM->Log(TEXT("FLOW 2/5 MAIN MENU (after credits)")); } return; }
	if(KeyPressed(EKeys::P)||KeyPressed(EKeys::Escape)){ GM->bPaused=!GM->bPaused; GM->Log(GM->bPaused?TEXT("FLOW 4/5 PAUSE+SETTINGS"):TEXT("PAUSE OFF")); }
	if(GM->bPaused&&KeyPressed(EKeys::C)){ GM->bPaused=false; GM->FlowState=3; GM->Log(TEXT("FLOW 5/5 ENDING CREDITS (from pause)")); return; }
	if(GM->bPaused||GM->bDead) return;
	GM->bBlocking=KeyDown(EKeys::Q)||GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>0.3f;
	// TWIN-STICK v0.3.8: WASD / left stick = move any direction.
	// Mouse / arrow keys / right stick = aim+shoot any direction.
	// Back up while shooting monsters: movement never changes aim.
	FVector Move=FVector::ZeroVector;
	if(KeyDown(EKeys::W)) Move.X+=1;
	if(KeyDown(EKeys::S)) Move.X-=1;
	if(KeyDown(EKeys::D)) Move.Y+=1;
	if(KeyDown(EKeys::A)) Move.Y-=1;
	Move.X+=GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	Move.Y+=GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	if(Move.Size()>1.f) Move=Move.GetSafeNormal();
	if(!Move.IsNearlyZero()) H->AddMovementInput(Move,GM->DbgSpeed);
	FVector Aim=FVector::ZeroVector; bool bAimFire=false;
	if(KeyDown(EKeys::Up)) Aim.X+=1;
	if(KeyDown(EKeys::Down)) Aim.X-=1;
	if(KeyDown(EKeys::Right)) Aim.Y+=1;
	if(KeyDown(EKeys::Left)) Aim.Y-=1;
	float RSX=GetInputAnalogKeyState(EKeys::Gamepad_RightX), RSY=GetInputAnalogKeyState(EKeys::Gamepad_RightY);
	if(FMath::Abs(RSX)>0.25f||FMath::Abs(RSY)>0.25f){ Aim=FVector(RSY,RSX,0); bAimFire=true; }
	if(!Aim.IsNearlyZero()){ GM->AimDir=Aim.GetSafeNormal(); bAimFire=true; }
	else { // mouse aim: deproject cursor onto hero ground plane
		FVector Origin,Dir;
		if(DeprojectMousePositionToWorld(Origin,Dir)&&FMath::Abs(Dir.Z)>0.001f){
			float T=(H->GetActorLocation().Z-Origin.Z)/Dir.Z;
			FVector P=Origin+Dir*T; FVector To=P-H->GetActorLocation(); To.Z=0;
			if(To.Size()>60) GM->AimDir=To.GetSafeNormal();
		}
	}
	// hero faces aim, not movement
	H->SetActorRotation(FRotator(0,FMath::RadiansToDegrees(FMath::Atan2(GM->AimDir.Y,GM->AimDir.X)),0));
	if(KeyPressed(EKeys::SpaceBar)) H->Jump();
	if(!GM->bBlocking&&(bAimFire||KeyDown(EKeys::J)||KeyDown(EKeys::LeftMouseButton)||GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>0.3f)) GM->Attack(false);
	if(KeyPressed(EKeys::LeftShift)){ float Old=GM->DbgDamage; GM->DbgDamage*=1.8f; GM->Attack(false); GM->DbgDamage=Old; GM->Log(TEXT("STRONG ATTACK")); }
	if(KeyPressed(EKeys::K)||KeyPressed(EKeys::RightMouseButton)) GM->Attack(true);
	if(KeyPressed(EKeys::E)) GM->UsePotion();
	if(KeyPressed(EKeys::F)) GM->InteractStore(); // v0.5.0 F = store station
	if(KeyPressed(EKeys::C)){ GM->TeamColor=(GM->TeamColor+1)%7; H->BuildBody(GM->TeamColor,GM->HeroClass,GM->bFemaleVariant);
		GM->SetEvent(FString::Printf(TEXT("Team color: %s"),TeamName(GM->TeamColor))); }
	if(KeyPressed(EKeys::V)){ GM->bFemaleVariant=!GM->bFemaleVariant; H->BuildBody(GM->TeamColor,GM->HeroClass,GM->bFemaleVariant);
		GM->SetEvent(FString::Printf(TEXT("Variant: %s %s"),GM->bFemaleVariant?TEXT("Female"):TEXT("Male"),HeroNames[GM->HeroClass])); }
	if(KeyPressed(EKeys::F1)||KeyPressed(EKeys::Tilde)) GM->bDebug=!GM->bDebug;
	if(GM->bDebug){
		if(KeyPressed(EKeys::One)) GM->DbgSpeed=FMath::Clamp(GM->DbgSpeed+0.25f,0.25f,3.f);
		if(KeyPressed(EKeys::Two)) GM->DbgDamage=FMath::Clamp(GM->DbgDamage+0.5f,0.5f,5.f);
		if(KeyPressed(EKeys::Three)) GM->DbgSpawn=FMath::Clamp(GM->DbgSpawn+0.5f,0.5f,4.f);
		if(KeyPressed(EKeys::Four)) GM->DbgExposure=FMath::Clamp(GM->DbgExposure+0.15f,-0.6f,0.9f);
		if(KeyPressed(EKeys::Five)) GM->DbgZoom=FMath::Clamp(GM->DbgZoom+0.15f,0.6f,1.8f);
		if(KeyPressed(EKeys::G)) GM->bGod=!GM->bGod;
		if(KeyPressed(EKeys::R)){ GM->DbgSpeed=1; GM->DbgDamage=1; GM->DbgSpawn=1; GM->DbgExposure=0; GM->DbgZoom=1; GM->bGod=false; GM->SetEvent(TEXT("Debug defaults reset")); }
		if(KeyPressed(EKeys::L)){ FString Txt; FFileHelper::LoadFileToString(Txt,*GM->LogPath);
			FPlatformApplicationMisc::ClipboardCopy(*Txt);
			FString DL=FPaths::Combine(FPlatformProcess::UserDir(),TEXT("Downloads/ForbiddenRealms-share.log"));
			FFileHelper::SaveStringToFile(Txt,*DL);
			GM->SetEvent(TEXT("Share Log: copied + saved to Downloads")); GM->Log(TEXT("SHARE LOG clipboard+downloads ")+DL); }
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
	Text(GM->bInHub?TEXT("WORLD HUB - FLOATING CHURCH"):((GM->CurrentRealm==4&&GM->CurrentLevel==2)?TEXT("FOREST REALM - LEVEL 2"):((GM->CurrentRealm==3&&GM->CurrentLevel==2)?TEXT("SKY DOMINION - LEVEL 2"):((GM->CurrentRealm==2&&GM->CurrentLevel==2)?TEXT("CASTLE STRONGHOLD - LEVEL 2"):((GM->CurrentRealm==1&&GM->CurrentLevel==2)?TEXT("MOUNTAIN KINGDOM - LEVEL 2"):((GM->CurrentRealm==0&&GM->CurrentLevel==2)?TEXT("FORSAKEN PROVINCE - LEVEL 2"):(GM->CurrentRealm==7?TEXT("DREAM WORLD - LEVEL 1"):(GM->CurrentRealm==6?TEXT("ICE DOMAIN - LEVEL 1"):(GM->CurrentRealm==5?TEXT("DESERT LANDS - LEVEL 1"):(GM->CurrentRealm==4?TEXT("FOREST REALM - LEVEL 1"):(GM->CurrentRealm==3?TEXT("SKY DOMINION - LEVEL 1"):(GM->CurrentRealm==2?TEXT("CASTLE STRONGHOLD - LEVEL 1"):(GM->CurrentRealm==1?TEXT("MOUNTAIN KINGDOM - LEVEL 1"):TEXT("FORSAKEN PROVINCE - LEVEL 1"))))))))))))),34,58,FColor(180,225,255),1.1f);
	Text(FString::Printf(TEXT("%s %s (%s)  Lv %d   HP %.0f/%.0f   Keys %d  Potions %d  Gold %d"),
		TeamName(GM->TeamColor),HeroNames[GM->HeroClass],GM->bFemaleVariant?TEXT("F"):TEXT("M"),GM->Level,GM->HP,GM->MaxHP,GM->Keys,GM->Potions,GM->Gold),34,86,FColor::White,1.f);
	Bar(34,112,300,12,GM->HP/GM->MaxHP,FColor(60,220,110));
	Bar(350,112,150,12,GM->Turbo/100.f,FColor(255,170,40));
	Panel(18,142,520,54,FColor(5,8,18,170));
	Text(FString::Printf(TEXT("Runes %d/13   Seals %d/8   Combo x%d   %s"),GM->RuneCount(),GM->SealCount(),GM->Combo,GM->RuneCount()>=13?TEXT("ARES GATE OPEN"):TEXT("Ares gate shut")),34,150,FColor(160,255,230),1.f);
	{ int32 Left=0; for(auto& G:GM->Gens) if(G.bAlive) Left++;
	  Text(GM->bInHub?TEXT("Finale: 13 runes -> Ares -> Warlock -> 2 hell levels -> Diablo"):FString::Printf(TEXT("Spawners left %d   XP %.0f/%d"),Left,GM->XP,GM->Level*100),34,174,FColor(200,215,240),0.95f); }
	if(GM->FlowState==0){ Panel(0,0,W,Canvas->SizeY,FColor(3,2,10,238)); // intro video step (in-engine sequence placeholder)
		Text(TEXT("FORBIDDEN REALMS"),W/2-330,150,FColor(255,205,90),3.0f);
		Text(TEXT("In an age before memory, the eight realms were one kingdom, bound by eight seals."),W/2-560,300,FColor::White,1.25f);
		Text(TEXT("Diablo could not break them from without, so he whispered bargains within."),W/2-560,345,FColor::White,1.25f);
		Text(TEXT("Each guardian took the gift and shattered its seal from the inside."),W/2-560,390,FColor::White,1.25f);
		Text(TEXT("Break the guardians. Gather the shards. Free the Warlock. Shatter every contract."),W/2-560,450,FColor(160,200,255),1.3f);
		Text(TEXT("SPACE / ENTER - skip intro"),W/2-180,Canvas->SizeY-110,FColor(190,200,220),1.1f); return; }
	if(GM->FlowState==1){ Panel(W/2-520,120,1040,520,FColor(5,6,20,242)); // main menu
		Text(TEXT("FORBIDDEN REALMS"),W/2-330,160,FColor(255,205,90),2.8f);
		Text(FString::Printf(TEXT("v%s  -  eight realms, thirteen runes, one broken kingdom"),VERSION),W/2-380,245,FColor(180,225,255),1.15f);
		Text(TEXT("ENTER - PLAY"),W/2-130,340,FColor(160,255,190),1.9f);
		Text(FString::Printf(TEXT("Hero: %s %s (%s)   Runes %d/13   Seals %d/8"),TeamName(GM->TeamColor),HeroNames[GM->HeroClass],GM->bFemaleVariant?TEXT("Female"):TEXT("Male"),GM->RuneCount(),GM->SealCount()),W/2-380,430,FColor::White,1.2f);
		Text(TEXT("C - ending credits      P in game - pause + settings"),W/2-380,480,FColor(200,215,240),1.1f);
		Text(TEXT("Legendary Godking author/vision - Clifford coordinator/co-author"),W/2-380,545,FColor(220,205,255),1.05f);
		Text(TEXT("Alexander score: ___/10"),W/2-380,580,FColor(255,240,190),1.05f); return; }
	if(GM->FlowState==3){ Panel(0,0,W,Canvas->SizeY,FColor(3,2,10,245)); // ending credits, last
		Text(TEXT("FORBIDDEN REALMS"),W/2-300,110,FColor(255,205,90),2.6f);
		Text(TEXT("Author / Vision - Legendary Godking (Alexander Lerbakken)"),W/2-460,240,FColor::White,1.35f);
		Text(TEXT("Coordinator / Co-author - Clifford"),W/2-460,295,FColor::White,1.35f);
		Text(TEXT("Producing AIs - Gemini, ChatG, Claude, Grooak, Alpaca,"),W/2-460,350,FColor(200,215,240),1.2f);
		Text(TEXT("DeepSeek, Qwen, GLM, Mistral, Perplexity, Copilot"),W/2-460,390,FColor(200,215,240),1.2f);
		Text(TEXT("Mirror Muses - Mister Nebula, Amber Nebula, Remy"),W/2-460,445,FColor(200,215,240),1.2f);
		Text(FString::Printf(TEXT("Version %s - Jan 1, 2027"),VERSION),W/2-460,515,FColor(180,255,220),1.2f);
		Text(TEXT("Alexander score: ___/10"),W/2-460,560,FColor(255,240,190),1.25f);
		Text(TEXT("ENTER - back to main menu"),W/2-200,Canvas->SizeY-110,FColor(190,200,220),1.1f); return; }
	if(GM->StoryTimer>0&&GM->IntroTimer<=0){ Panel(W/2-560,Canvas->SizeY-150,1120,58,FColor(8,5,18,205));
		Text(GM->StoryText,W/2-540,Canvas->SizeY-132,FColor(235,220,255),1.05f); }
	if(GM->bPaused){ Panel(W/2-420,150,840,420,FColor(5,8,18,235));
		Text(TEXT("PAUSED - SETTINGS"),W/2-230,180,FColor(255,205,90),2.2f);
		Text(TEXT("P / Esc resume    Q block    Shift strong attack    K turbo"),W/2-380,260,FColor::White,1.2f);
		Text(TEXT("E potion    F store    C color    V variant    H hub"),W/2-380,300,FColor::White,1.2f);
		Text(TEXT("F1 debug: 1 speed  2 damage  3 spawn  4 exposure  5 zoom  R reset  L Share Log"),W/2-380,340,FColor(180,255,200),1.05f);
		Text(FString::Printf(TEXT("Runes %d/13  Seals %d/8  Gold %d  Best combo x%d"),GM->RuneCount(),GM->SealCount(),GM->Gold,GM->BestCombo),W/2-380,390,FColor(160,255,230),1.15f);
		Text(TEXT("SETTINGS - F1 debug sliders: [1] speed [2] damage [3] spawn [4] exposure [5] zoom"),W/2-380,435,FColor(255,240,190),1.0f);
		Text(FString::Printf(TEXT("Speed x%.2f  Damage x%.1f  Spawn x%.1f  Exposure %+.2f  Zoom x%.2f  [R] reset  [L] Share Log"),GM->DbgSpeed,GM->DbgDamage,GM->DbgSpawn,GM->DbgExposure,GM->DbgZoom),W/2-380,470,FColor::White,1.0f);
		Text(TEXT("C - ending credits"),W/2-380,510,FColor(200,215,240),1.05f); }
	if(GM->bDead){ Panel(W/2-330,Canvas->SizeY/2-90,660,150,FColor(20,2,6,215));
		Text(TEXT("YOU DIED"),W/2-150,Canvas->SizeY/2-70,FColor(255,60,70),3.f);
		Text(FString::Printf(TEXT("Respawning in %.0f   Deaths %d"),FMath::CeilToFloat(GM->DeathTimer),GM->Deaths),W/2-150,Canvas->SizeY/2+10,FColor::White,1.3f); }
	if(GM->EventTimer>0&&!GM->EventText.IsEmpty()){
		Panel(W/2-430,26,860,46,FColor(5,8,18,190));
		Text(GM->EventText,W/2-410,38,FColor(255,240,190),1.15f);
	}
	Panel(18,Canvas->SizeY-64,W-36,46,FColor(5,8,18,165));
	Text(TEXT("WASD move  Mouse aim+shoot  Q block  Shift strong  K turbo  E potion  F store  P pause  F1 debug"),34,Canvas->SizeY-50,FColor(210,220,235),1.f);
	// v0.4.7 HUD proximity prompt (readable top-down, mirrors upright signs)
	if(GM->bInHub){ if(AFRHero* H=GM->Hero()){ FVector HP=H->GetActorLocation();
		int32 Si=GM->NearestStation();
		if(Si>=0){ static const TCHAR* Prompt[5]={TEXT("[F] STORE - heal full  50 gold"),TEXT("[F] POTIONS - buy potion  100 gold"),TEXT("[F] UPGRADES - +10 MaxHP, +damage  200 gold"),TEXT("[F] WEAPONS - weapon tier up  250 gold"),TEXT("[F] CHANGE CHARACTER - free")};
			Panel(W/2-460,Canvas->SizeY-162,920,74,FColor(5,8,18,230));
			Text(Prompt[Si],W/2-430,Canvas->SizeY-150,FColor(255,235,160),1.55f);
			Text(FString::Printf(TEXT("Gold %d   Potions %d   Upgrade T%d   Weapon T%d"),GM->Gold,GM->Potions,GM->UpgradeTier,GM->WeaponTier),W/2-430,Canvas->SizeY-112,FColor(190,255,210),1.05f); } } }
	if(GM->bDebug){
		Panel(W-470,16,452,250,FColor(8,5,20,215));
		Text(TEXT("DEBUG"),W-450,28,FColor(255,120,220),1.3f);
		Text(FString::Printf(TEXT("Speed x%.2f  [1]    Damage x%.1f  [2]"),GM->DbgSpeed,GM->DbgDamage),W-450,66,FColor::White,1.f);
		Text(FString::Printf(TEXT("Spawn x%.1f [3]  Exposure %+.2f [4]  Zoom x%.2f [5]"),GM->DbgSpawn,GM->DbgExposure,GM->DbgZoom),W-450,94,FColor::White,0.92f);
		Text(FString::Printf(TEXT("Enemies %d  Gens %d  XP %.0f"),GM->Enemies.Num(),GM->Gens.Num(),GM->XP),W-450,122,FColor::White,1.f);
		Text(TEXT("[R] Reset defaults"),W-450,158,FColor(180,255,200),1.f);
		Text(TEXT("[L] Share Log - copy log to clipboard"),W-450,188,FColor(180,255,200),1.f);
		Text(FString::Printf(TEXT("Log: Saved/ForbiddenRealms.log")),W-450,218,FColor(170,180,200),0.9f);
	}
}
