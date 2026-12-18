#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "EchoGame.generated.h"

class UCameraComponent;
class USpotLightComponent;
class UStaticMeshComponent;

UCLASS()
class ECHO9_API AEchoProp : public AActor {
 GENERATED_BODY()
 public:
 AEchoProp();
 UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
 int Kind=0; // 0 static, 1 fuse, 2 generator, 3 airlock, 4 sentinel, 5 resupply
 int Integrity=3;
 FVector Home;
 bool Alert=false;
 float NextHit=0.f;
 virtual void Tick(float DeltaSeconds) override;
};

UCLASS()
class ECHO9_API AEchoPlayer : public ACharacter {
 GENERATED_BODY()
 public:
 AEchoPlayer();
 UPROPERTY() TObjectPtr<UCameraComponent> Camera;
 UPROPERTY() TObjectPtr<USpotLightComponent> Lamp;
 int Health=100, Charge=8, Reserve=32, Fuses=0;
 bool Powered=false, Ended=false, Won=false, Reloading=false;
 FString Message;
 float LastShot=-10.f;
 FTimerHandle ReloadTimer;
 virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
 void Forward(float N);
 void Right(float N);
 void Fire();
 void Reload();
 void FinishReload();
 void ToggleLamp();
 void Interact();
 void Restart();
 void ReceiveHit(int Amount);
 AEchoProp* Nearby() const;
};

UCLASS()
class ECHO9_API AEchoHUD : public AHUD {
 GENERATED_BODY()
 public:
 virtual void DrawHUD() override;
};

UCLASS()
class ECHO9_API AEchoMode : public AGameModeBase {
 GENERATED_BODY()
 public:
 AEchoMode();
 virtual void StartPlay() override;
 void BuildLevel();
};
