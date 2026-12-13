// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/LocoDemoAnimInstance.h"

#include "LocoDemo/LocoDemoCharacter.h"
#include "Components/CustomMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

void ULocoDemoAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	LocoDemoCharacter = Cast<ALocoDemoCharacter>(TryGetPawnOwner());

	if (IsValid(LocoDemoCharacter))
	{
		CustomMovementComponent = LocoDemoCharacter->GetCustomMovementComponent();
	}
}

void ULocoDemoAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!IsValid(LocoDemoCharacter) || !IsValid(CustomMovementComponent))
	{
		return;
	}
	
	GetClimbVelocity();
	GetGroundSpeed();
	GetAirSpeed();
	GetShouldMove();
	GetIsFalling();
	GetIsClimbing();
}

void ULocoDemoAnimInstance::GetClimbVelocity()
{
	ClimbVelocity = CustomMovementComponent->GetUnrotatedClimbVelocity();
}

void ULocoDemoAnimInstance::GetGroundSpeed()
{	
	GroundSpeed = UKismetMathLibrary::VSizeXY(LocoDemoCharacter->GetVelocity());
}

void ULocoDemoAnimInstance::GetAirSpeed()
{
	AirSpeed = LocoDemoCharacter->GetVelocity().Z;
}

void ULocoDemoAnimInstance::GetShouldMove()
{	
	bShouldMove =
	CustomMovementComponent->GetCurrentAcceleration().Size() > 0 &&
	GroundSpeed > 5.f &&
	!bIsFalling;
}

void ULocoDemoAnimInstance::GetIsFalling()
{
	bIsFalling = CustomMovementComponent->IsFalling();
}

void ULocoDemoAnimInstance::GetIsClimbing()
{
	bIsClimbing = CustomMovementComponent->IsClimbing();
}
