

#include "WeaponPickup.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HostagesOrEnemiesCharacter.h"
#include "Weapon.h"

AWeaponPickup::AWeaponPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	OverlapSphere = CreateDefaultSubobject<USphereComponent>(TEXT("OverlapSphere"));
	SetRootComponent(OverlapSphere);
	OverlapSphere->SetSphereRadius(100.0f);
	OverlapSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	OverlapSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	OverlapSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	PickupMesh->SetupAttachment(OverlapSphere);
	PickupMesh->SetCollisionProfileName(TEXT("NoCollision"));
}
void AWeaponPickup::BeginPlay()
{
	Super::BeginPlay();

	OverlapSphere->OnComponentBeginOverlap.AddDynamic(this, &AWeaponPickup::OnBeginOverlap);
	OverlapSphere->OnComponentEndOverlap.AddDynamic(this, &AWeaponPickup::OnEndOverlap);

	UpdatePreviewMesh();
}

void AWeaponPickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AWeaponPickup::SetupWeaponPickup(TSubclassOf<AWeapon> NewWeaponClass)
{
	WeaponClass = NewWeaponClass;
	UpdatePreviewMesh();
}

void AWeaponPickup::UpdatePreviewMesh()
{
	if (WeaponClass && PickupMesh) 
	{
		if (const AWeapon* DefaultWeapon = WeaponClass->GetDefaultObject<AWeapon>())
		{
			if (UStaticMeshComponent* DefaultMeshComp = DefaultWeapon->GetWeaponMesh())
			{
				PickupMesh->SetStaticMesh(DefaultMeshComp->GetStaticMesh());
			}
		}
	}
}

#if WITH_EDITOR
void AWeaponPickup::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(AWeaponPickup, WeaponClass))
	{
		UpdatePreviewMesh();
	}
}
#endif

void AWeaponPickup::OnBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (AHostagesOrEnemiesCharacter* PlayerCharacter = Cast<AHostagesOrEnemiesCharacter>(OtherActor))
	{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green, TEXT("Overlapping weapon pickup"));
	}

		
		PlayerCharacter->SetOverlappingPickup(this);
	}
}

void AWeaponPickup::OnEndOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	if (AHostagesOrEnemiesCharacter* PlayerCharacter = Cast<AHostagesOrEnemiesCharacter>(OtherActor))
	{
		if (PlayerCharacter->GetOverlappingPickup() == this)
		{
			PlayerCharacter->SetOverlappingPickup(nullptr);
		}
	}
}

