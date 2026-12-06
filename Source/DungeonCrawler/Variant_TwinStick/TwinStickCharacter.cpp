// Copyright Epic Games, Inc. All Rights Reserved.


#include "TwinStickCharacter.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/World.h"
#include "TimerManager.h"

ATwinStickCharacter::ATwinStickCharacter()
{
 	PrimaryActorTick.bCanEverTick = true;

	// create the spring arm
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Spring Arm"));
	SpringArm->SetupAttachment(RootComponent);

	SpringArm->SetRelativeRotation(FRotator(-50.0f, 0.0f, 0.0f));

	SpringArm->TargetArmLength = 2200.0f;
	SpringArm->bDoCollisionTest = false;
	SpringArm->bInheritYaw = false;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 0.5f;

	// create the camera
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm);

	Camera->SetFieldOfView(75.0f);

	// configure the character movement
	GetCharacterMovement()->GravityScale = 1.5f;
	GetCharacterMovement()->MaxAcceleration = 1000.0f;
	GetCharacterMovement()->BrakingFrictionFactor = 1.0f;
	GetCharacterMovement()->bCanWalkOffLedges = false;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 640.0f, 0.0f);
	GetCharacterMovement()->bConstrainToPlane = true;
	GetCharacterMovement()->bSnapToPlaneAtStart = true;
}

void ATwinStickCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

void ATwinStickCharacter::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	/** Clear the autofire timer */
	GetWorld()->GetTimerManager().ClearTimer(AutoFireTimer);
}

void ATwinStickCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// set the player controller reference
	PlayerController = Cast<APlayerController>(GetController());
}

void ATwinStickCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// get the current rotation
	const FRotator OldRotation = GetActorRotation();

	// are we aiming with the mouse?
		if (bUsingMouse)
		{
			if (PlayerController)
			{
				// get the cursor world location
				FHitResult OutHit;
				PlayerController->GetHitResultUnderCursorByChannel(MouseAimTraceChannel, true, OutHit);

				// find the aim rotation 
				const FRotator AimRot = UKismetMathLibrary::FindLookAtRotation(GetActorLocation(), OutHit.Location);

				// save the aim angle
				AimAngle = AimRot.Yaw;



				// update the yaw, reuse the pitch and roll
				GetController()->SetControlRotation(FRotator(OldRotation.Pitch, AimAngle, OldRotation.Roll));
				//SetActorRotation(FRotator(OldRotation.Pitch, AimAngle, OldRotation.Roll));
				//Server_SendRotation(FRotator(OldRotation.Pitch, AimAngle, OldRotation.Roll));
			}

		}
		else {

			// use quaternion interpolation to blend between our current rotation
			// and the desired aim rotation using the shortest path
			const FRotator TargetRot = FRotator(OldRotation.Pitch, AimAngle, OldRotation.Roll);
			//SetActorRotation(TargetRot);
			GetController()->SetControlRotation(TargetRot);
			//Server_SendRotation(TargetRot);
		}
	
	/* Timers */ //Maybe use timer in the future
	StandardAttackCooldownTimer -= DeltaTime;
	SpecialAttackCooldownTimer -= DeltaTime;
	UltimateAttackCooldownTimer -= DeltaTime;
	DashDelayTimer -= DeltaTime;
}

void ATwinStickCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// set up the enhanced input action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{

		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATwinStickCharacter::Move);
		EnhancedInputComponent->BindAction(StickAimAction, ETriggerEvent::Triggered, this, &ATwinStickCharacter::StickAim);
		EnhancedInputComponent->BindAction(MouseAimAction, ETriggerEvent::Triggered, this, &ATwinStickCharacter::MouseAim);
		EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Triggered, this, &ATwinStickCharacter::Dash);

		EnhancedInputComponent->BindAction(StandardAttackAction, ETriggerEvent::Triggered, this, &ATwinStickCharacter::StandardAttack);
		EnhancedInputComponent->BindAction(SpecialAttackAction, ETriggerEvent::Triggered, this, &ATwinStickCharacter::SpecialAttack);
		EnhancedInputComponent->BindAction(UltimateAttackAction, ETriggerEvent::Triggered, this, &ATwinStickCharacter::UltimateAttack);

	}

}

void ATwinStickCharacter::Move(const FInputActionValue& Value)
{
	// save the input vector
	FVector2D InputVector = Value.Get<FVector2D>();

	// route the input
	DoMove(InputVector.X, InputVector.Y);
}

void ATwinStickCharacter::StickAim(const FInputActionValue& Value)
{
	// get the input vector
	FVector2D InputVector = Value.Get<FVector2D>();

	// route the input
	DoAim(InputVector.X, InputVector.Y);
}

void ATwinStickCharacter::MouseAim(const FInputActionValue& Value)
{
	// raise the mouse controls flag
	bUsingMouse = true;

	// show the mouse cursor
	if (PlayerController)
	{
		PlayerController->SetShowMouseCursor(true);
	}
}

void ATwinStickCharacter::Dash(const FInputActionValue& Value)
{
	// route the input
	if (DashDelayTimer > 0.0f) return;
	DashDelayTimer = DashDelay;
	DoDash();
}

void ATwinStickCharacter::StandardAttack(const FInputActionValue& Value)
{
	// route the input
	if (bCanAttack && (bOverrideStandardAttackCooldown || StandardAttackCooldownTimer <= 0))
	{
		bCanAttack = false;
		ROS_DoStandardAttack();
	}
	
	
}

void ATwinStickCharacter::FinishStandardAttack(float offset)
{
	ROC_FinishStandardAttack(offset);
}
void ATwinStickCharacter::ROC_FinishStandardAttack_Implementation(float offset)
{
	StandardAttackCooldownTimer = StandardAttackCooldown;
	bCanAttack = true;
}

void ATwinStickCharacter::SpecialAttack(const FInputActionValue& Value)
{
	// route the input
	if (bCanAttack && (bOverrideSpecialAttackCooldown || SpecialAttackCooldownTimer <= 0))
	{
		bCanAttack = false;
		ROS_DoSpecialAttack();
	}
}

void ATwinStickCharacter::FinishSpecialAttack(float offset)
{
	ROC_FinishSpecialAttack(offset);
}

void ATwinStickCharacter::ROC_FinishSpecialAttack_Implementation(float offset)
{
	SpecialAttackCooldownTimer = SpecialAttackCooldown + offset;
	bCanAttack = true;
}

void ATwinStickCharacter::UltimateAttack(const FInputActionValue& Value)
{
	// route the input
	if (bCanAttack && (bOverrideUltimateAttackCooldown || UltimateAttackCooldownTimer <= 0))
	{
		bCanAttack = false;
		ROS_DoUltimateAttack();
	}

}

void ATwinStickCharacter::FinishUltimateAttack(float offset)
{
	ROC_FinishUltimateAttack(offset);
}

void ATwinStickCharacter::ROC_FinishUltimateAttack_Implementation(float offset)
{
	UltimateAttackCooldownTimer = UltimateAttackCooldown;
	bCanAttack = true;
}

void ATwinStickCharacter::DoMove(float AxisX, float AxisY)
{
	// save the input
	LastMoveInput.X = AxisX;
	LastMoveInput.Y = AxisY;

	// calculate the forward component of the input
	FRotator FlatRot = FRotator();//GetControlRotation();
	FlatRot.Pitch = 0.0f;


	// apply the forward input
	AddMovementInput(FlatRot.RotateVector(FVector::ForwardVector), AxisX);

	// apply the right input
	AddMovementInput(FlatRot.RotateVector(FVector::RightVector), AxisY);

	
}

void ATwinStickCharacter::DoAim(float AxisX, float AxisY)
{
	// calculate the aim angle from the inputs
	AimAngle = FMath::RadiansToDegrees(FMath::Atan2(AxisY, -AxisX));

	// lower the mouse controls flag
	bUsingMouse = false;

	// hide the mouse cursor
	if (PlayerController)
	{
		PlayerController->SetShowMouseCursor(false);
	}

	// are we on autofire cooldown?
	if (!bAutoFireActive)
	{
		// set ourselves on cooldown
		bAutoFireActive = true;

		// fire a projectile
		//DoShoot();

		// schedule autofire cooldown reset
		GetWorld()->GetTimerManager().SetTimer(AutoFireTimer, this, &ATwinStickCharacter::ResetAutoFire, AutoFireDelay, false);
	}
}

//void ATwinStickCharacter::DoShoot()
//{
//	// get the actor transform
//	FTransform ProjectileTransform = GetActorTransform();
//
//	// apply the projectile spawn offset
//	FVector ProjectileLocation = ProjectileTransform.GetLocation() + ProjectileTransform.GetRotation().RotateVector(FVector::ForwardVector * ProjectileOffset);
//	ProjectileTransform.SetLocation(ProjectileLocation);
//
//	if (GEngine)
//	{
//		GEngine->AddOnScreenDebugMessage(0, 1.0f, FColor::Green, TEXT("Fire"));
//	}
//
//
//	ATwinStickProjectile* Projectile = GetWorld()->SpawnActor<ATwinStickProjectile>(ProjectileClass, ProjectileTransform);
//}



float ATwinStickCharacter::GetStandardAttackCooldown()
{
	return StandardAttackCooldownTimer;
}

float ATwinStickCharacter::GetSpecialAttackCooldown()
{
	return SpecialAttackCooldownTimer;
}

void ATwinStickCharacter::ResetAutoFire()
{
	// reset the autofire flag
	bAutoFireActive = false;
}

void ATwinStickCharacter::Server_SendRotation_Implementation(FRotator rotation)
{
	SetActorRotation(rotation);
}



void ATwinStickCharacter::ROS_DoStandardAttack_Implementation()
{
	DoStandardAttack();
}

void ATwinStickCharacter::ROS_DoSpecialAttack_Implementation()
{
	DoSpecialAttack();
}

void ATwinStickCharacter::ROS_DoUltimateAttack_Implementation()
{
	DoUltimateAttack();
}


