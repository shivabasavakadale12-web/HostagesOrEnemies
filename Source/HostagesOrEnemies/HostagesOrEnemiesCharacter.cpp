// Copyright Epic Games, Inc. All Rights Reserved.

#include "HostagesOrEnemiesCharacter.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "DrawDebugHelpers.h"
#include "Weapon.h"
#include "Engine/Engine.h"
#include "WeaponPickup.h"
#include "InputCoreTypes.h"
#include "HostagesOrEnemies.h"

AHostagesOrEnemiesCharacter::AHostagesOrEnemiesCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;
}

void AHostagesOrEnemiesCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AHostagesOrEnemiesCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AHostagesOrEnemiesCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AHostagesOrEnemiesCharacter::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AHostagesOrEnemiesCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AHostagesOrEnemiesCharacter::LookInput);

		// Interact
		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &AHostagesOrEnemiesCharacter::DoInteract);

		PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, this, &AHostagesOrEnemiesCharacter::EquipSlot1);
		PlayerInputComponent->BindKey(EKeys::Two, IE_Pressed, this, &AHostagesOrEnemiesCharacter::EquipSlot2);
	}
	else
	{
		UE_LOG(LogHostagesOrEnemies, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void AHostagesOrEnemiesCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void AHostagesOrEnemiesCharacter::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// pass the axis values to the aim input
	DoAim(LookAxisVector.X, LookAxisVector.Y);

}

void AHostagesOrEnemiesCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AHostagesOrEnemiesCharacter::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void AHostagesOrEnemiesCharacter::DoJumpStart()
{
	// pass Jump to the character
	Jump();
}

void AHostagesOrEnemiesCharacter::DoJumpEnd()
{
	// pass StopJumping to the character
	StopJumping();
}

void AHostagesOrEnemiesCharacter::SetOverlappingPickup(AWeaponPickup* NewPickup)
{
	OverlappingPickup = NewPickup;

	if (GEngine)
	{
		if (OverlappingPickup)
		{
			GEngine->AddOnScreenDebugMessage(1, 999.f, FColor::Yellow, TEXT("Press E to equip"));
		}
		else
		{
			GEngine->RemoveOnScreenDebugMessage(1);
		}
	}
}

void AHostagesOrEnemiesCharacter::DoInteract()
{
	if (!OverlappingPickup || !OverlappingPickup->GetWeaponClass())
	{
		return;
	}

	for (int32 i = 0; i < 2; i++)
	{
		if (WeaponSlots[i] && WeaponSlots[i]->GetClass() == OverlappingPickup->GetWeaponClass())
		{
			EquipSlot(i);
			SetOverlappingPickup(nullptr);
			return;
		}
	}

	int32 TargetSlot = !WeaponSlots[0] ? 0 : (!WeaponSlots[1] ? 1 : EquippedSlot);

	if (WeaponSlots[TargetSlot])
	{
		WeaponSlots[TargetSlot]->Destroy();
		WeaponSlots[TargetSlot] = nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AWeapon* NewWeapon = GetWorld()->SpawnActor<AWeapon>(
		OverlappingPickup->GetWeaponClass(),
		FirstPersonCameraComponent->GetComponentTransform(),
		SpawnParams);

	if (!NewWeapon)
	{
		return;
	}

	NewWeapon->GetWeaponMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	UE_LOG(LogTemp, Warning, TEXT("body weapon_r: %d"), GetMesh()->DoesSocketExist(TEXT("weapon_r")));
	NewWeapon->AttachToComponent(FirstPersonMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
	NewWeapon->SetActorRelativeLocation(NewWeapon->EquipOffset);
	NewWeapon->SetActorRelativeRotation(NewWeapon->EquipRotation);
	NewWeapon->SetActorEnableCollision(false);

	WeaponSlots[TargetSlot] = NewWeapon;
	EquipSlot(TargetSlot);
	SetOverlappingPickup(nullptr);

	UE_LOG(LogTemp, Warning, TEXT("Body weapon_r: %d"),
		GetMesh()->DoesSocketExist(TEXT("weapon_r")));

	UE_LOG(LogTemp, Warning, TEXT("FP hand_r: %d"),
		FirstPersonMesh->DoesSocketExist(TEXT("hand_r")));

	UE_LOG(LogTemp, Warning, TEXT("FP weapon_r: %d"),
		FirstPersonMesh->DoesSocketExist(TEXT("weapon_r")));
}
void AHostagesOrEnemiesCharacter::EquipSlot(int32 SlotIndex)
{
	if (SlotIndex < 0 || SlotIndex > 1 || !WeaponSlots[SlotIndex])
	{
		return;
	}

	EquippedSlot = SlotIndex;

	for (int32 i = 0; i < 2; i++)
	{
		if (WeaponSlots[i])
		{
			WeaponSlots[i]->SetActorHiddenInGame(i != SlotIndex);
		}
	}

	CurrentWeapon = WeaponSlots[SlotIndex];

	if (CurrentWeapon->FPAnimClass)
	{
		FirstPersonMesh->SetAnimInstanceClass(CurrentWeapon->FPAnimClass);
	}

	if (CurrentWeapon->TPAnimClass)
	{
		GetMesh()->SetAnimInstanceClass(CurrentWeapon->TPAnimClass);
	}
}

void AHostagesOrEnemiesCharacter::EquipSlot1()
{
	EquipSlot(0);
}

void AHostagesOrEnemiesCharacter::EquipSlot2()
{
	EquipSlot(1);
}

FTransform AHostagesOrEnemiesCharacter::GetLeftHandTargetTransform() const
{
	if (!CurrentWeapon || !FirstPersonMesh || !CurrentWeapon->GetWeaponMesh())
	{
		UE_LOG(LogTemp, Error, TEXT("IK: Missing CurrentWeapon or Mesh"));
		return FTransform::Identity;
	}

	UE_LOG(LogTemp, Warning, TEXT("IK OFFSET: %s"),
		*CurrentWeapon->LeftHandOffset.ToString());

	UE_LOG(LogTemp, Warning, TEXT("IK ROTATION: %s"),
		*CurrentWeapon->LeftHandRotation.ToString());

	const FTransform LocalTarget(
		CurrentWeapon->LeftHandRotation,
		CurrentWeapon->LeftHandOffset
	);

	const FTransform WorldTarget =
		LocalTarget * CurrentWeapon->GetWeaponMesh()->GetComponentTransform();

	const FTransform FinalTarget =
		WorldTarget.GetRelativeTransform(
			FirstPersonMesh->GetComponentTransform()
		);

	DrawDebugSphere(GetWorld(), WorldTarget.GetLocation(), 2.f, 12, FColor::Green);

	UE_LOG(LogTemp, Warning, TEXT("IK FINAL TARGET: %s"),
		*FinalTarget.ToString());

	return FinalTarget;
}