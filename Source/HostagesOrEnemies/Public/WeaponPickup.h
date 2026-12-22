
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponPickup.generated.h"

UCLASS()
class HOSTAGESORENEMIES_API AWeaponPickup : public AActor
{
	GENERATED_BODY()
	
public:	
	AWeaponPickup();
	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;


};
