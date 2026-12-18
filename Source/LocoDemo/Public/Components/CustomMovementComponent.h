// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CustomMovementComponent.generated.h"

DECLARE_DELEGATE(FOnEnterClimbState)
DECLARE_DELEGATE(FOnExitClimbState)

class UAnimMontage;
class UAnimInstance;
class ALocoDemoCharacter;

namespace CustomMovementMode
{
	UENUM(BlueprintType)
	enum ECustomMovementMode : uint8
	{
		MOVE_Climb UMETA(DisplayName = "Climb Mode")
	};
	
	UENUM(BlueprintType)
	enum EClimbHopDirection : uint8
	{
		Up UMETA(DisplayName = "Up"),
		Down UMETA(DisplayName = "Down"),
		Left UMETA(DisplayName = "Left"),
		Right UMETA(DisplayName = "Right")
	};
}

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class LOCODEMO_API UCustomMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()
	
public:
	virtual void BeginPlay() override;
	
	void ToggleClimbing(bool bEnableClimb);
	bool IsClimbing() const;
	void RequestClimbHopping();
	virtual float GetMaxSpeed() const override;
	virtual float GetMaxAcceleration() const override;
	FORCEINLINE FVector GetClimbableSurfaceNormal() const { return CurrentClimbableSurfaceNormal; }
	FVector GetUnrotatedClimbVelocity() const;
	virtual FVector ConstrainAnimRootMotionVelocity(const FVector& RootMotionVelocity, const FVector& CurrentVelocity) const override;
	
	FOnEnterClimbState OnEnterClimbStateDelegate;
	FOnExitClimbState OnExitClimbStateDelegate;
	
protected:
	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;
	virtual void PhysCustom(float deltaTime, int32 Iterations) override;

private:
	bool CanStartClimbing();
	bool CanClimbDownLedge();
	bool TraceClimbableSurfaces();
	FHitResult TraceFromEyeHeight(float TraceDistance, float TraceStartOffset = 0.f, bool bIsVerticalOffset = true, bool bShowDebugShape = false, bool bDrawPersistantShapes = false);
	
	TArray<FHitResult> DoCapsuleTraceMultiByObject(const FVector& Start, const FVector& End, bool bShowDebugShape = false, bool bDrawPersistantShapes = false);
	FHitResult DoLineTraceSingleByObject(const FVector& Start, const FVector& End, bool bShowDebugShape = false, bool bDrawPersistantShapes = false);
	
	void StartClimbing();
	void StopClimbing(); 
	
	// During Climbing
	void PhysClimb(float deltaTime, int32 Iterations);
	void ProcessClimableSurfaceInfo();
	bool CheckShouldStopClimbing() const;
	bool CheckHasReachedFloor();
	bool CheckHasReachedLedge();
	FQuat GetClimbRotation(float DeltaTime);
	void SnapMovementToClimableSurfaces(float DeltaTime);
	
	bool CanStartVaulting(FVector& OutVaultStartPosition,FVector& OutVaultLandPosition);
	void TryStartVaulting();
	
	bool CheckCanClimbHop(FVector& OutHopTargetPosition, float StartTraceStartOffset, float LedgeTraceStartOffset, bool bIsVerticalOffset);
	void HandleClimbHop(CustomMovementMode::EClimbHopDirection HopDirection);
	
	void PlayCustomMovementMontage(UAnimMontage* MontageToPlay) const;

	UFUNCTION()
	void OnClimbMontageEnded(UAnimMontage* Montage, bool bInterrupted);
	
	void SetMotionWarpTarget(const FName& InWarpTargetName,const FVector& InTargetPosition);
	
	TArray<FHitResult> ClimbableSurfacesTracedResults;
	
	FVector CurrentClimbableSurfaceLocation;
	FVector CurrentClimbableSurfaceNormal;
	
	UPROPERTY()
	TObjectPtr<UAnimInstance> OwningPlayerAnimInstance;
	
	UPROPERTY()
	TObjectPtr<ALocoDemoCharacter> OwningPlayerCharacter;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	TArray<TEnumAsByte<EObjectTypeQuery> > ClimbableSurfaceTraceTypes;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float ClimbCapsuleTraceRadius = 50.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float ClimbCapsuleTraceHalfHeight = 72.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float EyeHeightTraceDistance = 100.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float MaxBreakClimbDeceleration = 400.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float MaxClimbSpeed = 100.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float MaxClimbAcceleration = 300.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float DegreeDiffThreshold = 60.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float ClimbDownWalkableSurfaceTraceOffset = 50.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing", meta = (AllowPrivateAccess = "true"))
	float ClimbDownLedgeTraceOffset = 50.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Vaulting", meta = (AllowPrivateAccess = "true"))
	int NumVaultLineTraces = 5;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> IdleToClimbMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> ClimbToTopMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> ClimbDownLedgeMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> HopUpMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> HopDownMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> HopLeftMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Climbing|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> HopRightMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,Category = "Loco|Vaulting|Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAnimMontage> VaultingMontage;
	
};

