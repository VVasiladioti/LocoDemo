// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "LocoDemoAnimInstance.generated.h"

class ALocoDemoCharacter;
class UCustomMovementComponent;
UCLASS()
class LOCODEMO_API ULocoDemoAnimInstance : public UAnimInstance
{
	GENERATED_BODY()
	
public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

private:
	void GetClimbVelocity();
	void GetGroundSpeed();
	void GetAirSpeed();
	void GetShouldMove();
	void GetIsFalling();
	void GetIsClimbing();
	
	UPROPERTY()
	TObjectPtr<ALocoDemoCharacter> LocoDemoCharacter;

	UPROPERTY()
	TObjectPtr<UCustomMovementComponent> CustomMovementComponent;

	UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	FVector ClimbVelocity;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float GroundSpeed;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float AirSpeed;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	bool bShouldMove;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	bool bIsFalling;
	
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	bool bIsClimbing;
	

};
