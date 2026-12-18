// Fill out your copyright notice in the Description page of Project Settings.


#include "Public/Components/CustomMovementComponent.h"

#include "DebugHelper.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "LocoDemoCharacter.h"
#include "MotionWarpingComponent.h"

void UCustomMovementComponent::BeginPlay()
{
	Super::BeginPlay();
	
	OwningPlayerAnimInstance = CharacterOwner->GetMesh()->GetAnimInstance();

	if (IsValid(OwningPlayerAnimInstance))
	{
		OwningPlayerAnimInstance->OnMontageEnded.AddDynamic(this, &UCustomMovementComponent::OnClimbMontageEnded);
		OwningPlayerAnimInstance->OnMontageBlendingOut.AddDynamic(this, &UCustomMovementComponent::OnClimbMontageEnded);
	}
	
	OwningPlayerCharacter = Cast<ALocoDemoCharacter>(CharacterOwner);
}

void UCustomMovementComponent::ToggleClimbing(bool bEnableClimb)
{
	if (bEnableClimb) 
	{
		if (CanStartClimbing())
		{
			PlayCustomMovementMontage(IdleToClimbMontage);
		}
		else if (CanClimbDownLedge())
		{
			PlayCustomMovementMontage(ClimbDownLedgeMontage);;
		}
		else
		{
			TryStartVaulting();
		}
	}
	else
	{
		StopClimbing();
	}
}

bool UCustomMovementComponent::IsClimbing() const
{
	return (MovementMode == MOVE_Custom && CustomMovementMode == CustomMovementMode::ECustomMovementMode::MOVE_Climb);
}

void UCustomMovementComponent::RequestClimbHopping()
{
	const FVector UnrotatedLastInputVector = UKismetMathLibrary::Quat_UnrotateVector(UpdatedComponent->GetComponentQuat(),GetLastInputVector());
	
	const float DotResult = FVector::DotProduct(UnrotatedLastInputVector.GetSafeNormal(), FVector::UpVector);

	Debug::Print(TEXT("Dot result: ") + FString::SanitizeFloat(DotResult));
	
	if (DotResult >= 0.9f)
	{
		HandleClimbHop(CustomMovementMode::EClimbHopDirection::Up);
	}
	else if (DotResult <= -0.9f)
	{
		HandleClimbHop(CustomMovementMode::EClimbHopDirection::Down);
	}
	else
	{
		// left or right
		const float rightDotResult = FVector::DotProduct(UnrotatedLastInputVector.GetSafeNormal(), FVector::RightVector);
		
		Debug::Print(TEXT("New Dot result: ") + FString::SanitizeFloat(rightDotResult));
		
		if (rightDotResult < 0.f)
		{
			Debug::Print(TEXT("Left"));
			HandleClimbHop(CustomMovementMode::EClimbHopDirection::Left);
		}
		else if (rightDotResult >= 0.f)
		{
			Debug::Print(TEXT("Right"));
			HandleClimbHop(CustomMovementMode::EClimbHopDirection::Right);
		}
	}
}

float UCustomMovementComponent::GetMaxSpeed() const
{
	if (IsClimbing())
	{
		return MaxClimbSpeed;
	}
	else
	{
		return Super::GetMaxSpeed();
	}
}

float UCustomMovementComponent::GetMaxAcceleration() const
{
	if (IsClimbing())
	{
		return MaxClimbAcceleration;
	}
	else
	{
		return Super::GetMaxAcceleration();
	}
}

FVector UCustomMovementComponent::GetUnrotatedClimbVelocity() const
{
	return UKismetMathLibrary::Quat_UnrotateVector(UpdatedComponent->GetComponentQuat(), Velocity);
}

FVector UCustomMovementComponent::ConstrainAnimRootMotionVelocity(const FVector& RootMotionVelocity, const FVector& CurrentVelocity) const
{
	const bool bIsPlayingRMMontage = IsFalling() && OwningPlayerAnimInstance && OwningPlayerAnimInstance->IsAnyMontagePlaying();

	if (bIsPlayingRMMontage)
	{
		return RootMotionVelocity;
	}
	else
	{
		return Super::ConstrainAnimRootMotionVelocity(RootMotionVelocity, CurrentVelocity);
	}
}

void UCustomMovementComponent::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	if (IsClimbing())
	{
		bOrientRotationToMovement = false;
		CharacterOwner->GetCapsuleComponent()->SetCapsuleHalfHeight(48.f);
		
		OnEnterClimbStateDelegate.ExecuteIfBound();
	}

	if (PreviousMovementMode == MOVE_Custom && PreviousCustomMode == CustomMovementMode::ECustomMovementMode::MOVE_Climb)
	{
		bOrientRotationToMovement = true;
		CharacterOwner->GetCapsuleComponent()->SetCapsuleHalfHeight(96.f);

		const FRotator DirtyRotation = UpdatedComponent->GetComponentRotation();
		const FRotator CleanStandRotation = FRotator(0.f, DirtyRotation.Yaw, 0.f);
		UpdatedComponent->SetRelativeRotation(CleanStandRotation);
		
		StopMovementImmediately();
		
		OnExitClimbStateDelegate.ExecuteIfBound();
	}

	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);
}

void UCustomMovementComponent::PhysCustom(float deltaTime, int32 Iterations)
{
	if (IsClimbing())
	{
		PhysClimb(deltaTime, Iterations);
	}
	
	Super::PhysCustom(deltaTime, Iterations);
}

bool UCustomMovementComponent::CanStartClimbing()
{
	if (IsFalling())
	{
		return false;
	}
	
	if (!TraceClimbableSurfaces())
	{
		return false;
	}
	
	if (!TraceFromEyeHeight(EyeHeightTraceDistance).bBlockingHit)
	{
		return false;
	}
	
	return true;
}

bool UCustomMovementComponent::CanClimbDownLedge()
{
	if (IsFalling())
	{
		return false;
	}

	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();
	const FVector ComponentForward = UpdatedComponent->GetForwardVector();
	const FVector DownVector = -UpdatedComponent->GetUpVector();

	const FVector WalkableSurfaceTraceStart = ComponentLocation + ComponentForward * ClimbDownWalkableSurfaceTraceOffset;
	const FVector WalkableSurfaceTraceEnd = WalkableSurfaceTraceStart + DownVector * 100.f;

	const FHitResult WalkableSurfaceHit = DoLineTraceSingleByObject(WalkableSurfaceTraceStart, WalkableSurfaceTraceEnd);

	const FVector LedgeTraceStart = WalkableSurfaceHit.TraceStart + ComponentForward * ClimbDownLedgeTraceOffset;
	const FVector LedgeTraceEnd = LedgeTraceStart + DownVector * 200.f;

	FHitResult LedgeTraceHit = DoLineTraceSingleByObject(LedgeTraceStart, LedgeTraceEnd);

	if (WalkableSurfaceHit.bBlockingHit && !LedgeTraceHit.bBlockingHit)
	{
		return true;
	}

	return false;
}

bool UCustomMovementComponent::TraceClimbableSurfaces()
{
	const FVector StartOffset = UpdatedComponent->GetForwardVector() * 30.f;
	const FVector Start = UpdatedComponent->GetComponentLocation() + StartOffset;
	const FVector End = Start + UpdatedComponent->GetForwardVector();
	
	ClimbableSurfacesTracedResults = DoCapsuleTraceMultiByObject(Start, End);
	
	return !ClimbableSurfacesTracedResults.IsEmpty();
}

FHitResult UCustomMovementComponent::TraceFromEyeHeight(float TraceDistance, float TraceStartOffset, bool bIsVerticalOffset, bool bShowDebugShape, bool bDrawPersistantShapes)
{
	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();
	
	const FVector DirectionOffset = bIsVerticalOffset ? UpdatedComponent->GetUpVector() : UpdatedComponent->GetRightVector();
	const FVector EyeHeightOffset = DirectionOffset * (CharacterOwner->BaseEyeHeight + TraceStartOffset);
	
	const FVector Start = ComponentLocation + EyeHeightOffset;
	const FVector End = Start + UpdatedComponent->GetForwardVector() * TraceDistance;

	return DoLineTraceSingleByObject(Start, End, bShowDebugShape, bDrawPersistantShapes);
}

TArray<FHitResult> UCustomMovementComponent::DoCapsuleTraceMultiByObject(const FVector& Start, const FVector& End, bool bShowDebugShape, bool bDrawPersistantShapes)
{
	EDrawDebugTrace::Type DebugTraceType = EDrawDebugTrace::None;
	if (bShowDebugShape)
	{
		DebugTraceType = EDrawDebugTrace::ForOneFrame;
		
		if (bDrawPersistantShapes)
		{
			DebugTraceType = EDrawDebugTrace::Persistent;
		}
	}
	
	TArray<FHitResult> OutCapsuleTraceHitResults;

	UKismetSystemLibrary::CapsuleTraceMultiForObjects
	(
		this,
		Start,
		End,
		ClimbCapsuleTraceRadius,
		ClimbCapsuleTraceHalfHeight,
		ClimbableSurfaceTraceTypes,
		false,
		TArray<AActor*>(),
		DebugTraceType,
		OutCapsuleTraceHitResults,
		false
	);

	return OutCapsuleTraceHitResults;
}

FHitResult UCustomMovementComponent::DoLineTraceSingleByObject(const FVector& Start, const FVector& End, bool bShowDebugShape, bool bDrawPersistantShapes)
{
	EDrawDebugTrace::Type DebugTraceType = EDrawDebugTrace::None;
	if (bShowDebugShape)
	{
		DebugTraceType = EDrawDebugTrace::ForOneFrame;
		
		if (bDrawPersistantShapes)
		{
			DebugTraceType = EDrawDebugTrace::Persistent;
		}
	}

	FHitResult OutHitResult;
	
	UKismetSystemLibrary::LineTraceSingleForObjects(
		this,
		Start,
		End,
		ClimbableSurfaceTraceTypes,
		false,
		TArray<AActor*>(),
		DebugTraceType,
		OutHitResult,
		false
	);

	return OutHitResult;
}

void UCustomMovementComponent::StartClimbing()
{
	SetMovementMode(MOVE_Custom, CustomMovementMode::ECustomMovementMode::MOVE_Climb);
}

void UCustomMovementComponent::StopClimbing()
{
	SetMovementMode(MOVE_Falling);
}

void UCustomMovementComponent::PhysClimb(float deltaTime, int32 Iterations)
{
	if (deltaTime < MIN_TICK_TIME)
	{
		return;
	}

	// Process all the climbable surfaces info
	TraceClimbableSurfaces();
	ProcessClimableSurfaceInfo();
	
	//Check if we should stop climbing
	if (CheckShouldStopClimbing() || CheckHasReachedFloor())
	{
		StopClimbing();
	}
	
	RestorePreAdditiveRootMotionVelocity();

	if (!HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity())
	{	
		//Define the max climb speed and acceleration
		CalcVelocity(deltaTime, 0.f, true, MaxBreakClimbDeceleration);
	}

	ApplyRootMotionToVelocity(deltaTime);

	FVector OldLocation = UpdatedComponent->GetComponentLocation();
	const FVector Adjusted = Velocity * deltaTime;
	FHitResult Hit(1.f);

	// Handle climb rotation
	SafeMoveUpdatedComponent(Adjusted, GetClimbRotation(deltaTime), true, Hit);

	if (Hit.Time < 1.f)
	{
		// adjust and try again
		HandleImpact(Hit, deltaTime, Adjusted);
		SlideAlongSurface(Adjusted, (1.f-Hit.Time), Hit.Normal, Hit, true);
	}

	if (!HasAnimRootMotion() && !CurrentRootMotion.HasOverrideVelocity() )
	{
		Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / deltaTime;
	}

	// Snap movement to climbable surfaces
	SnapMovementToClimableSurfaces(deltaTime);
	
	if (CheckHasReachedLedge())
	{
		PlayCustomMovementMontage(ClimbToTopMontage);
	}
}

bool UCustomMovementComponent::CheckShouldStopClimbing() const
{
	if (ClimbableSurfacesTracedResults.IsEmpty())
	{
		return true;
	}

	const float DotResult = FVector::DotProduct(CurrentClimbableSurfaceNormal,FVector::UpVector);
	const float DegreeDiff = FMath::RadiansToDegrees(FMath::Acos(DotResult));

	if (DegreeDiff <= DegreeDiffThreshold)
	{
		return true;
	}
	
	return false;
}

bool UCustomMovementComponent::CheckHasReachedFloor()
{
	const FVector DownVector = -UpdatedComponent->GetUpVector();
	const FVector StartOffset = DownVector * 50.f;

	const FVector Start = UpdatedComponent->GetComponentLocation() + StartOffset;
	const FVector End = Start + DownVector;

	TArray<FHitResult> PossibleFloorHits = DoCapsuleTraceMultiByObject(Start, End);

	if (!PossibleFloorHits.IsEmpty())
	{
		for (const FHitResult& PossibleFloorHit : PossibleFloorHits)
		{	
			const bool bFloorReached =
			FVector::Parallel(-PossibleFloorHit.ImpactNormal,FVector::UpVector) &&
			GetUnrotatedClimbVelocity().Z < -10.f;

			if (bFloorReached)
			{
				return true;
			}
		}
	}
	
	return false;
}

bool UCustomMovementComponent::CheckHasReachedLedge()
{
	FHitResult LedgeHitResult = TraceFromEyeHeight(100.f, 30.f);
	
	if (!LedgeHitResult.bBlockingHit)
	{
		const FVector WalkableSurfaceTraceStart = LedgeHitResult.TraceEnd;
		const FVector DownVector = -UpdatedComponent->GetUpVector();
		const FVector WalkableSurfaceTraceEnd = WalkableSurfaceTraceStart + DownVector * 100.f;

		FHitResult WalkableSurfaceHitResult =
		DoLineTraceSingleByObject(WalkableSurfaceTraceStart, WalkableSurfaceTraceEnd);

		if (WalkableSurfaceHitResult.bBlockingHit && GetUnrotatedClimbVelocity().Z > 10.f)
		{
			return true;
		}
	}
	
	return false;
}

FQuat UCustomMovementComponent::GetClimbRotation(float DeltaTime)
{
	const FQuat CurrentQuat = UpdatedComponent->GetComponentQuat();

	if (HasAnimRootMotion() || CurrentRootMotion.HasOverrideVelocity())
	{
		return CurrentQuat;
	}

	const FQuat TargetQuat = FRotationMatrix::MakeFromX(-CurrentClimbableSurfaceNormal).ToQuat();

	return FMath::QInterpTo(CurrentQuat, TargetQuat, DeltaTime,5.f);
}

void UCustomMovementComponent::SnapMovementToClimableSurfaces(float DeltaTime)
{
	const FVector ComponentForward = UpdatedComponent->GetForwardVector();
	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();

	const FVector ProjectedCharacterToSurface = (CurrentClimbableSurfaceLocation - ComponentLocation).ProjectOnTo(ComponentForward);

	const FVector SnapVector = -CurrentClimbableSurfaceNormal * ProjectedCharacterToSurface.Length();

	UpdatedComponent->MoveComponent(
		SnapVector * DeltaTime * MaxClimbSpeed,
	UpdatedComponent->GetComponentQuat(),
	true
	);
}

bool UCustomMovementComponent::CanStartVaulting(FVector& OutVaultStartPosition, FVector& OutVaultLandPosition)
{
	if (IsFalling())
	{
		return false;
	}
	
	OutVaultStartPosition = FVector::ZeroVector;
	OutVaultLandPosition = FVector::ZeroVector;

	const FVector ComponentLocation = UpdatedComponent->GetComponentLocation();
	const FVector ComponentForward = UpdatedComponent->GetForwardVector();
	const FVector UpVector = UpdatedComponent->GetUpVector();
	const FVector DownVector = -UpVector;

	for (int32 i = 0; i < NumVaultLineTraces; i++)
	{
		const FVector Start = ComponentLocation + UpVector * 80.f + ComponentForward * 100.f * (i + 1);
		const FVector End = Start + DownVector * 100.f * (i + 1);

		const FHitResult VaultTraceHit = DoLineTraceSingleByObject(Start, End);

		if (i == 0 && VaultTraceHit.bBlockingHit)
		{
			OutVaultStartPosition = VaultTraceHit.ImpactPoint;
		}

		if (i == NumVaultLineTraces - 1 && VaultTraceHit.bBlockingHit)
		{
			OutVaultLandPosition = VaultTraceHit.ImpactPoint;
		}
	}

	if (OutVaultStartPosition != FVector::ZeroVector && OutVaultLandPosition != FVector::ZeroVector)
	{
		return true;
	}
	else
	{
		return false;
	}
}

void UCustomMovementComponent::TryStartVaulting()
{
	FVector VaultStartPosition;
	FVector VaultLandPosition;

	if (CanStartVaulting(VaultStartPosition,VaultLandPosition))
	{
		SetMotionWarpTarget(FName("VaultStartPoint"), VaultStartPosition);
		SetMotionWarpTarget(FName("VaultLandPoint"), VaultLandPosition);
		
		// sets the movement mode to climb and ignores gravity
		StartClimbing();
		PlayCustomMovementMontage(VaultingMontage);
	}
}

bool UCustomMovementComponent::CheckCanClimbHop(FVector& OutHopTargetPosition, float StartTraceStartOffset, float LedgeTraceStartOffset, bool bIsVerticalOffset)
{
	const FHitResult StartHitResult = TraceFromEyeHeight(100.f, StartTraceStartOffset, bIsVerticalOffset,true, true);
	const FHitResult LedgeHitResult = TraceFromEyeHeight(100.f, LedgeTraceStartOffset, bIsVerticalOffset,true,true);
	
	if (StartHitResult.bBlockingHit && LedgeHitResult.bBlockingHit)
	{
		OutHopTargetPosition = LedgeHitResult.ImpactPoint;
		return true;
	}
	
	return false;
}

void UCustomMovementComponent::HandleClimbHop(CustomMovementMode::EClimbHopDirection HopDirection)
{
	float StartTraceStartOffset = 0.0f;
	float LedgeTraceStartOffset = 0.0f;
	bool bIsVerticalOffset = true;
	FName InWarpTargetName;
	UAnimMontage* MontageToPlay = nullptr;
	
	switch (HopDirection)
	{
	case CustomMovementMode::EClimbHopDirection::Up:
		StartTraceStartOffset = 0.f;
		LedgeTraceStartOffset = 50.f;
		bIsVerticalOffset = true;
		InWarpTargetName = "HopUpTargetPoint";
		MontageToPlay = HopUpMontage;
		break;
	case CustomMovementMode::EClimbHopDirection::Down:
		StartTraceStartOffset = -300.f;
		LedgeTraceStartOffset = -350.f;
		bIsVerticalOffset = true;
		InWarpTargetName = "HopDownTargetPoint";
		MontageToPlay = HopDownMontage;
		break;
	case CustomMovementMode::EClimbHopDirection::Left:
		StartTraceStartOffset = -200.f;
		LedgeTraceStartOffset = -250.f;
		bIsVerticalOffset = false;
		InWarpTargetName = "HopLeftTargetPoint";
		MontageToPlay = HopLeftMontage;
		break;
	case CustomMovementMode::EClimbHopDirection::Right:
		StartTraceStartOffset = 50.f;
		LedgeTraceStartOffset = 100.f;
		bIsVerticalOffset = false;
		InWarpTargetName = "HopRightTargetPoint";
		MontageToPlay = HopRightMontage;
		break;
	}
	
	FVector HopTargetPoint;
	if (CheckCanClimbHop(HopTargetPoint, StartTraceStartOffset, LedgeTraceStartOffset, bIsVerticalOffset))
	{
		SetMotionWarpTarget(InWarpTargetName, HopTargetPoint);
		
		PlayCustomMovementMontage(MontageToPlay);
	}
}

void UCustomMovementComponent::PlayCustomMovementMontage(UAnimMontage* MontageToPlay) const
{
	if (!MontageToPlay)
	{
		return;
	}
		
	if (!OwningPlayerAnimInstance)
	{
	   return;
	} 
	
	if (OwningPlayerAnimInstance->IsAnyMontagePlaying())
	{
		return;
	}

	OwningPlayerAnimInstance->Montage_Play(MontageToPlay);
}

void UCustomMovementComponent::OnClimbMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (Montage == IdleToClimbMontage || Montage == ClimbDownLedgeMontage)
	{
		StartClimbing();
		StopMovementImmediately();
	}
	
	if (Montage == ClimbToTopMontage || Montage == VaultingMontage)
	{
		SetMovementMode(MOVE_Walking);
	}
}

void UCustomMovementComponent::SetMotionWarpTarget(const FName& InWarpTargetName, const FVector& InTargetPosition)
{
	if (!OwningPlayerCharacter)
	{
		return;
	}
	
	OwningPlayerCharacter->GetMotionWarpingComponent()->AddOrUpdateWarpTargetFromLocation(InWarpTargetName, InTargetPosition);
}

void UCustomMovementComponent::ProcessClimableSurfaceInfo()
{
	CurrentClimbableSurfaceLocation = FVector::ZeroVector;
	CurrentClimbableSurfaceNormal = FVector::ZeroVector;

	if (ClimbableSurfacesTracedResults.IsEmpty())
	{
		return;
	}

	for(const FHitResult& TracedHitResult : ClimbableSurfacesTracedResults)
	{
		CurrentClimbableSurfaceLocation += TracedHitResult.ImpactPoint;
		CurrentClimbableSurfaceNormal += TracedHitResult.ImpactNormal;
	}

	// Get an average location from all these possible locations
	CurrentClimbableSurfaceLocation /= ClimbableSurfacesTracedResults.Num();
	CurrentClimbableSurfaceNormal = CurrentClimbableSurfaceNormal.GetSafeNormal();
}
