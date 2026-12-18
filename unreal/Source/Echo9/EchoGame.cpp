#include "EchoGame.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"

AEchoProp::AEchoProp() {
 PrimaryActorTick.bCanEverTick=true;
 Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
 SetRootComponent(Mesh);
 Mesh->SetMobility(EComponentMobility::Movable);
}
void AEchoProp::Tick(float Dt) {
 Super::Tick(Dt);
 if(Kind!=4)return;
 AEchoPlayer* P=Cast<AEchoPlayer>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!P||P->Ended)return;
 FVector Goal=P->GetActorLocation();
 FVector Delta=Goal-GetActorLocation(); Delta.Z=0;
 const float D=Delta.Size();
 FHitResult Hit;
 FCollisionQueryParams Q(SCENE_QUERY_STAT(EchoEnemy),false,this);
 const FVector Eyes=GetActorLocation()+FVector(0,0,45);
 bool Clear=!GetWorld()->LineTraceSingleByChannel(Hit,Eyes,Goal,ECC_Visibility,Q)||Hit.GetActor()==P;
 Alert|=D<680&&Clear;
 if(Alert&&Clear&&D>115) {
   SetActorRotation(Delta.Rotation()+FRotator(0,90,0));
   AddActorWorldOffset(Delta.GetSafeNormal()*Dt*145.f,true);
 } else if(Alert&&Clear&&GetWorld()->TimeSeconds>NextHit&&D<130) {
   NextHit=GetWorld()->TimeSeconds+1.15f; P->ReceiveHit(14);
 }
 if(!Alert) {
   FVector L=GetActorLocation(); L.Z=Home.Z+8.f*FMath::Sin(GetWorld()->TimeSeconds*2.7f+Home.X*.009f);
   SetActorLocation(L);
 }
}
AEchoPlayer::AEchoPlayer() {
 Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
 Camera->SetupAttachment(GetCapsuleComponent());
 Camera->SetRelativeLocation(FVector(0,0,64));
 Camera->bUsePawnControlRotation=true;
 Lamp=CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamp"));
 Lamp->SetupAttachment(Camera);
 Lamp->SetRelativeLocation(FVector(12,0,-12));
 Lamp->Intensity=18500; Lamp->AttenuationRadius=1900;
 Lamp->OuterConeAngle=39; Lamp->InnerConeAngle=17;
 Lamp->SetLightColor(FLinearColor(1.f,.88f,.72f));
 GetCharacterMovement()->MaxWalkSpeed=365;
}
void AEchoPlayer::SetupPlayerInputComponent(UInputComponent* Input) {
 Super::SetupPlayerInputComponent(Input);
 Input->BindAxis("Forward",this,&AEchoPlayer::Forward);
 Input->BindAxis("Right",this,&AEchoPlayer::Right);
 Input->BindAxis("Turn",this,&APawn::AddControllerYawInput);
 Input->BindAxis("Look",this,&APawn::AddControllerPitchInput);
 Input->BindKey(EKeys::F,IE_Pressed,this,&AEchoPlayer::ToggleLamp);
 Input->BindKey(EKeys::E,IE_Pressed,this,&AEchoPlayer::Interact);
 Input->BindKey(EKeys::R,IE_Pressed,this,&AEchoPlayer::Reload);
 Input->BindKey(EKeys::Enter,IE_Pressed,this,&AEchoPlayer::Restart);
 Input->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&AEchoPlayer::Fire);
}
void AEchoPlayer::Forward(float N){if(!Ended && Controller)AddMovementInput(FRotationMatrix(FRotator(0,Controller->GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::X),N);}
void AEchoPlayer::Right(float N){if(!Ended && Controller)AddMovementInput(FRotationMatrix(FRotator(0,Controller->GetControlRotation().Yaw,0)).GetUnitAxis(EAxis::Y),N);}
void AEchoPlayer::ToggleLamp(){if(!Ended)Lamp->ToggleVisibility();}
void AEchoPlayer::Fire(){
 if(Ended||Reloading||GetWorld()->TimeSeconds-LastShot<.23f)return;
 if(!Charge){Reload();return;}
 --Charge;LastShot=GetWorld()->TimeSeconds;
 const FVector S=Camera->GetComponentLocation();
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(EchoPulse),false,this);
 if(GetWorld()->LineTraceSingleByChannel(Hit,S,S+Camera->GetForwardVector()*2600,ECC_Visibility,Q))
   if(AEchoProp* A=Cast<AEchoProp>(Hit.GetActor());A&&A->Kind==4){A->Alert=true;if(--A->Integrity<=0){A->Destroy();Message=TEXT("Sentinel disabled");}}
}
void AEchoPlayer::Reload(){if(Ended||Reloading||Charge==8||!Reserve)return;Reloading=true;GetWorldTimerManager().SetTimer(ReloadTimer,this,&AEchoPlayer::FinishReload,.8f,false);}
void AEchoPlayer::FinishReload(){const int N=FMath::Min(8-Charge,Reserve);Charge+=N;Reserve-=N;Reloading=false;}
void AEchoPlayer::Restart(){if(Ended)UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this,true)));}
void AEchoPlayer::ReceiveHit(int Amount){if(Ended)return;Health=FMath::Max(0,Health-Amount);Message=TEXT("Sentinel contact");if(!Health){Ended=true;Message=TEXT("SIGNAL LOST  |  ENTER: RETRY");}}
AEchoProp* AEchoPlayer::Nearby() const {
 const FVector V=GetActorLocation();
 float D2=180.f*180.f;AEchoProp* Closest=nullptr;
 for(TActorIterator<AEchoProp> It(GetWorld());It;++It) {
  if(It->Kind==0||It->Kind==4)continue;
  const float N=FVector::DistSquared2D(It->GetActorLocation(),V);
  if(N<D2){FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(EchoUse),false,this);
   if(!GetWorld()->LineTraceSingleByChannel(Hit,Camera->GetComponentLocation(),It->GetActorLocation()+FVector(0,0,30),ECC_Visibility,Q)||Hit.GetActor()==*It){D2=N;Closest=*It;}
  }
 }
 return Closest;
}
void AEchoPlayer::Interact(){
 if(Ended)return;
 if(AEchoProp* A=Nearby())switch(A->Kind){
  case 1: ++Fuses;A->Destroy();Message=TEXT("Emergency cell recovered");break;
  case 2: Powered=Fuses==3;Message=Powered?TEXT("Power restored. Return to the airlock."):TEXT("Generator needs all three cells");break;
  case 3: if(Powered){Won=Ended=true;Message=TEXT("SIGNAL RESTORED  |  ENTER: REPLAY");}else Message=TEXT("Airlock has no power");break;
  case 5: Health=FMath::Min(100,Health+30);Reserve+=16;A->Destroy();Message=TEXT("Supplies acquired");break;
  default: break;
 }
}
void AEchoHUD::DrawHUD(){
 Super::DrawHUD();
 auto* P=Cast<AEchoPlayer>(GetOwningPawn());
 if(!P||!Canvas)return;
 UFont* Font=GEngine->GetSmallFont();
 const auto White=FLinearColor(.94f,.87f,.75f), Amber=FLinearColor(1.f,.57f,.23f);
 DrawText(TEXT("ECHO-9   /   SERVICE DECK"),Amber,35.f,27.f,Font,1.35f);
 FString Goal=P->Powered?TEXT("RETURN TO THE AIRLOCK"):(P->Fuses==3?TEXT("ACTIVATE THE GENERATOR"):FString::Printf(TEXT("RECOVER EMERGENCY CELLS   %d / 3"),P->Fuses));
 DrawText(Goal,White,35.f,56.f,Font,1.16f);
 DrawText(FString::Printf(TEXT("VITALS %03d    PULSE %02d / %02d%s"),P->Health,P->Charge,P->Reserve,P->Reloading?TEXT("  RECHARGING"):TEXT("")),White,35,Canvas->ClipY-61,Font,1.26f);
 DrawText(TEXT("WASD / Mouse  |  F Lamp  |  E Interact  |  R Recharge"),Amber,35,Canvas->ClipY-34,Font,.95f);
 const float X=Canvas->ClipX*.5f,Y=Canvas->ClipY*.5f;
 DrawLine(X-5,Y,X+5,Y,White);DrawLine(X,Y-5,X,Y+5,White);
 if(!P->Ended&&P->Nearby())DrawText(TEXT("[ E ]"),Amber,X-13,Y+41,Font,1.32f);
 if(!P->Message.IsEmpty())DrawText(P->Message,Amber,35,Canvas->ClipY-90,Font,1.22f);
}
AEchoMode::AEchoMode(){
 DefaultPawnClass=AEchoPlayer::StaticClass();
 HUDClass=AEchoHUD::StaticClass();
}
void AEchoMode::StartPlay(){
 BuildLevel();Super::StartPlay();
 if(APlayerController* PC=GetWorld()->GetFirstPlayerController();PC&&!PC->GetPawn())RestartPlayer(PC);
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("Echo9SmokeTest"))) {
  GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,[this](){
   auto Check=[](bool Ok,const TCHAR* Stage){
    UE_LOG(LogTemp,Display,TEXT("ECHO9_SMOKE %s %s"), Ok?TEXT("PASS"):TEXT("FAIL"),Stage);
    return Ok;
   };
   AEchoPlayer* P=Cast<AEchoPlayer>(UGameplayStatics::GetPlayerPawn(this,0));
   bool Ok=Check(P!=nullptr,TEXT("player spawn"));
   if(!P){ FPlatformMisc::RequestExitWithStatus(false,1); return; }
   bool WasLit=P->Lamp->IsVisible();
   P->ToggleLamp();
   Ok&=Check(WasLit!=P->Lamp->IsVisible(),TEXT("flashlight"));
   P->ToggleLamp();
   const int OldCharge=P->Charge;
   P->Fire();
   Ok&=Check(P->Charge==OldCharge-1,TEXT("fire"));
   P->Reload();
   Ok&=Check(P->Reloading,TEXT("reload initiated"));
   TArray<FVector> CellPositions;
   FVector Generator=FVector::ZeroVector, Airlock=FVector::ZeroVector;
   int Meshes=0, Drones=0;
   for(TActorIterator<AEchoProp> It(GetWorld());It;++It) {
    if(It->Kind==1)CellPositions.Add(It->GetActorLocation());
    if(It->Kind==2)Generator=It->GetActorLocation();
    if(It->Kind==3)Airlock=It->GetActorLocation();
    if(It->Kind==4){++Drones;It->SetActorTickEnabled(false);}
    if(const UStaticMesh* Mesh=It->Mesh->GetStaticMesh(); Mesh && Mesh->GetPathName().StartsWith(TEXT("/Game/Echo9/Meshes/")))++Meshes;
   }
   Ok&=Check(CellPositions.Num()==3 && Drones==4 && !Generator.IsZero() && !Airlock.IsZero(),TEXT("objectives and sentinels"));
   Ok&=Check(Meshes==10,TEXT("Blender meshes in live level"));
   auto UseAt=[P](FVector Point){
    P->SetActorLocation(FVector(Point.X,Point.Y+88,100),false,nullptr,ETeleportType::TeleportPhysics);
    P->Interact();
   };
   UseAt(Airlock);
   Ok&=Check(!P->Ended,TEXT("airlock locked before power"));
   for(FVector Point:CellPositions)UseAt(Point);
   Ok&=Check(P->Fuses==3,TEXT("collected three cells"));
   UseAt(Generator);
   Ok&=Check(P->Powered,TEXT("generator restored power"));
   UseAt(Airlock);
   Ok&=Check(P->Won&&P->Ended,TEXT("escape and win"));
   FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
  }));
 }
#endif
}
void AEchoMode::BuildLevel(){
 UWorld* W=GetWorld();
 UStaticMesh* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 UStaticMesh* Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 UStaticMesh* Cell=FindObject<UStaticMesh>(nullptr,TEXT("/Game/Echo9/Meshes/SM_EmergencyCell.SM_EmergencyCell"));
 if(!Cell)Cell=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Echo9/Meshes/SM_EmergencyCell.SM_EmergencyCell"));
 UStaticMesh* Sentinel=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Echo9/Meshes/SM_SentinelDrone.SM_SentinelDrone"));
 UStaticMesh* Bay=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Echo9/Meshes/SM_CorridorBay.SM_CorridorBay"));
 auto Place=[&](FVector Pos,FVector Scale,UStaticMesh* Mesh,int Kind,FRotator Rot=FRotator::ZeroRotator){
  AEchoProp* P=W->SpawnActor<AEchoProp>(Pos,Rot);
  P->Mesh->SetStaticMesh(Mesh);P->SetActorScale3D(Scale);P->Home=Pos;P->Kind=Kind;
  P->Mesh->SetCollisionProfileName(Kind==0||Kind==4?TEXT("BlockAllDynamic"):TEXT("NoCollision"));
  P->SetActorTickEnabled(Kind==4);
  return P;
 };
 auto Light=[&](FVector V,FLinearColor Color,float Intensity,float Radius) {
  AActor* A=W->SpawnActor<AActor>(V,FRotator::ZeroRotator);
  UPointLightComponent* L=NewObject<UPointLightComponent>(A);A->SetRootComponent(L);
  L->SetMobility(EComponentMobility::Movable);L->SetIntensity(Intensity);L->SetLightColor(Color);L->SetAttenuationRadius(Radius);
  L->RegisterComponent();A->SetActorLocation(V);
 };
 W->SpawnActor<APlayerStart>(FVector(0,0,102),FRotator(0,0,0));
 // Cross-shaped service deck. The 4 m source module has origin centred on floor.
 for(int I=-1;I<=7;++I) {
  const float X=I*400.f;
  if(Bay && (I==0 || I==1 || I==6)) Place(FVector(X,0,0),FVector(1),Bay,0,FRotator(0,90,0))->Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Place(FVector(X,0,-24),FVector(4,3.8,.46),Box,0);
  Place(FVector(X,0,310),FVector(4,3.8,.20),Box,0);
  for(float S:{-1.f,1.f})if(I!=2&&I!=4)Place(FVector(X,S*182,153),FVector(4,.22,3.10),Box,0);
  Light(FVector(X,0,263),I%3==0?FLinearColor(.24f,.72f,.66f):FLinearColor(1,.49f,.21f),I%3==0?690.f:970.f,650);
 }
 for(int I:{2,4})for(float S:{-1.f,1.f}) {
  float X=I*400.f,Y=S*460.f;
  Place(FVector(X,Y,-21),FVector(4,5.55,.40),Box,0);
  Place(FVector(X,Y,310),FVector(4,5.55,.20),Box,0);
  Place(FVector(X-195,Y,153),FVector(.2,5.55,3.10),Box,0);
  Place(FVector(X+195,Y,153),FVector(.2,5.55,3.10),Box,0);
  Place(FVector(X,S*740.f,153),FVector(4,.22,3.10),Box,0);
  Light(FVector(X,Y,240),FLinearColor(.9f,.33f,.13f),760,690);
 }
 Place(FVector(-605,0,153),FVector(.20,3.82,3.1),Box,0);
 Place(FVector(3005,0,153),FVector(.20,3.82,3.1),Box,0);
 for(FVector V:{FVector(800,-570,25),FVector(1600,555,25),FVector(2650,112,25)}) {
   Place(V,Cell?FVector(1):FVector(.49,.39,.45),Cell?Cell:Box,1);
   Light(V+FVector(0,0,48),FLinearColor(1,.38f,.06f),360,260);
 }
 Place(FVector(1600,-590,55),FVector(.76,.55,.88),Box,2);
 Light(FVector(1600,-590,125),FLinearColor(.11,.67,.59),440,290);
 Place(FVector(-540,0,96),FVector(.22,1.3,1.83),Box,3);
 Place(FVector(800,545,36),FVector(.5,.4,.45),Box,5);
 Place(FVector(2110,-100,36),FVector(.5,.4,.45),Box,5);
 for(FVector V:{FVector(840,-440,28),FVector(1580,435,28),FVector(1650,-443,28),FVector(2490,-60,28)}) {
  Place(V,Sentinel?FVector(1):FVector(.82,.82,.8),Sentinel?Sentinel:Sphere,4);
 }
}
