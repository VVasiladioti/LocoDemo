// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class LocoDemo : ModuleRules
{
	public LocoDemo(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"MotionWarping"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"LocoDemo",
			"LocoDemo/Variant_Platforming",
			"LocoDemo/Variant_Platforming/Animation",
			"LocoDemo/Variant_Combat",
			"LocoDemo/Variant_Combat/AI",
			"LocoDemo/Variant_Combat/Animation",
			"LocoDemo/Variant_Combat/Gameplay",
			"LocoDemo/Variant_Combat/Interfaces",
			"LocoDemo/Variant_Combat/UI",
			"LocoDemo/Variant_SideScrolling",
			"LocoDemo/Variant_SideScrolling/AI",
			"LocoDemo/Variant_SideScrolling/Gameplay",
			"LocoDemo/Variant_SideScrolling/Interfaces",
			"LocoDemo/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
