// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "TwinStickCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
struct FInputActionValue;
class APlayerController;
class UInputAction;
class ATwinStickAoEAttack;
class ATwinStickProjectile;

/**
 *  A player-controlled character for a Twin Stick Shooter game
 *  Automatically rotates to face the aim direction.
 *  Fires projectiles and spawns AoE attacks.
 */



UCLASS(abstract)
class ATwinStickCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom spring arm */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* SpringArm;

	/** Player Camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* Camera;

protected:

	/** Movement input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Gamepad aim input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* StickAimAction;

	/** Mouse aim input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseAimAction;

	/** Dash input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* DashAction;

	/** Standard attack input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* StandardAttackAction;

	/** Special attack input action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* SpecialAttackAction;

	/** Ultimate attack input action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* UltimateAttackAction;

	/** Trace channel to use for mouse aim */
	UPROPERTY(EditAnywhere, Category="Input")
	TEnumAsByte<ETraceTypeQuery> MouseAimTraceChannel;

	/** Impulse to apply to the character when dashing */
	UPROPERTY(EditAnywhere, Category="Dash", meta = (ClampMin = 0, ClampMax = 10000, Units = "cm/s"))
	float DashSpeed = 2500.0f;

	UPROPERTY(EditAnywhere, Category = "DashDelay", meta = (ClampMin = 0, ClampMax = 10000, Units = "s"))
	float DashDelay = 1.0f;

	float DashDelayTimer = 0.0f;

	/** Speed to blend between our current rotation and the target aim rotation when stick aiming */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 100, Units = "s"))
	float AimRotationInterpSpeed = 10.0f;

	/** Game time of the last AoE attack */
	float LastAoETime = 0.0f;

	/** Aim Yaw Angle in degrees */
	float AimAngle = 0.0f;

	/** Pointer to the player controller assigned to this character */
	TObjectPtr<APlayerController> PlayerController;

	/** If true, the player is using mouse aim */
	bool bUsingMouse = true;

	/** Last held move input */
	FVector2D LastMoveInput;

	/** If true, the player is auto firing while stick aiming */
	bool bAutoFireActive = false;

	/** Time to wait between autofire attempts */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 5, Units = "s"))
	float AutoFireDelay = 0.2f;

	/** Timer to handle stick autofire */
	FTimerHandle AutoFireTimer;


	/* -------------
	To handle attacks,
	----------------*/

	/* Allow attack cooldown overrides */
	UPROPERTY(EditAnywhere, Category = "Attack")
	bool bOverrideStandardAttackCooldown = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Attack")
	float StandardAttackCooldown = 0.0f;
	float StandardAttackCooldownTimer = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Attack")
	bool bOverrideSpecialAttackCooldown = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Attack")
	float SpecialAttackCooldown = 0.0f;
	float SpecialAttackCooldownTimer = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Attack")
	bool bOverrideUltimateAttackCooldown = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Attack")
	float UltimateAttackCooldown = 0.0f;
	float UltimateAttackCooldownTimer = 0.0f;

	/* If true, player can perform another action */
	bool bCanAttack = true;

	
public:
	
	/** Constructor */
	ATwinStickCharacter();

protected:

	/** Gameplay Initialization */
	virtual void BeginPlay() override;

	/** Gameplay cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Possessed by controller initialization */
	virtual void NotifyControllerChanged() override;

public:	
	
	/** Updates the character's rotation to face the aim direction */
	virtual void Tick(float DeltaTime) override;

	/** Adds input bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Handles movement inputs */
	void Move(const FInputActionValue& Value);

	/** Handles joypad aim */
	void StickAim(const FInputActionValue& Value);

	/** Handles mouse aim */
	void MouseAim(const FInputActionValue& Value);

	/** Performs a dash */
	void Dash(const FInputActionValue& Value);

	/** Standard attack */
	void StandardAttack(const FInputActionValue& Value);

	

	/** Performs the special Attack */
	void SpecialAttack(const FInputActionValue& Value);

	

	/** Performs an Ultimate Attack */
	void UltimateAttack(const FInputActionValue& Value);

	

public:

	/** Handles move inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoMove(float AxisX, float AxisY);

	/** Handles aim inputs from both input actions and touch interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoAim(float AxisX, float AxisY);

	/** Handles dash inputs from both input actions and touch interface */
	UFUNCTION(BlueprintImplementableEvent, Category="Input")
	void DoDash();

	/** Handles shoot inputs from both input actions and touch interface */
	UFUNCTION(BlueprintImplementableEvent, Category="Input")
	void DoStandardAttack();

	UFUNCTION(Server, Reliable)
	void ROS_DoStandardAttack();

	/** Handles special attack inputs from both input actions and touch interface */
	UFUNCTION(BlueprintImplementableEvent,Category="Input")
	void DoSpecialAttack();

	UFUNCTION(Server, Reliable)
	void ROS_DoSpecialAttack();

	/** Handles ultimate attack inputs from both input actions and touch interface */
	UFUNCTION(BlueprintImplementableEvent, Category = "Input")
	void DoUltimateAttack();

	UFUNCTION(Server, Reliable)
	void ROS_DoUltimateAttack();



public:


protected:


	/** End standard attack and start cooldown 
	* @param Offset will add to the cooldown timer when called
 	*/
	UFUNCTION(BlueprintCallable, Category = "Attack")
	void FinishStandardAttack(float offset);

	UFUNCTION(Client, Reliable)
	void ROC_FinishStandardAttack(float offset);

	/* End Special attack and start cooldown */
	UFUNCTION(BlueprintCallable, Category = "Attack")
	void FinishSpecialAttack(float offset);
	UFUNCTION(Client, Reliable)
	void ROC_FinishSpecialAttack(float offset);

	/* End Ultimate attack and start cooldown */
	UFUNCTION(BlueprintCallable, Category = "Attack")
	void FinishUltimateAttack(float offset);
	UFUNCTION(Client, Reliable)
	void ROC_FinishUltimateAttack(float offset);
	

public:

	/* Gets the timer cooldowns of the attacks */
	UFUNCTION(BlueprintCallable, BlueprintPure)
	float GetStandardAttackCooldown();

	UFUNCTION(BlueprintCallable, BlueprintPure)
	float GetSpecialAttackCooldown();

protected:

	/** Resets stick the aim autofire flag after the autofire timer has expired */
	void ResetAutoFire();

	UFUNCTION(Server, Reliable)
	void Server_SendRotation(FRotator rotation);
};
