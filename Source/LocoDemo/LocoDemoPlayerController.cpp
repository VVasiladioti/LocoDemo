// Copyright Epic Games, Inc. All Rights Reserved.


#include "LocoDemoPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"
#include "LocoDemo.h"
#include "Widgets/Input/SVirtualJoystick.h"

void ALocoDemoPlayerController::AddInputMappingContext(const FName ContextNameToAdd, int32 InPriority)
{
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (UInputMappingContext* ContextToAdd = GetUInputMappingContextByName(ContextNameToAdd))
		{
		   Subsystem->AddMappingContext(ContextToAdd, InPriority);
		}
	}
}

void ALocoDemoPlayerController::RemoveInputMappingContext(const FName ContextNameToRemove)
{
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (UInputMappingContext* ContextToRemove = GetUInputMappingContextByName(ContextNameToRemove))
		{
		   Subsystem->RemoveMappingContext(ContextToRemove);
		}
	}
}

void ALocoDemoPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogLocoDemo, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void ALocoDemoPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			/*for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}*/

			// Only register the default input mapping which is the first one in the array
			if (!DefaultMappingContexts.IsEmpty())
			{
				Subsystem->AddMappingContext(DefaultMappingContexts[0], 0);
			}
			
			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
}

bool ALocoDemoPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

UInputMappingContext* ALocoDemoPlayerController::GetUInputMappingContextByName(const FName InName)
{
	for (UInputMappingContext* Context : DefaultMappingContexts)
	{
		if (Context->ContextDescription.ToString() == InName)
		{
			return Context;		
		}
	}
	
	return nullptr;
}
