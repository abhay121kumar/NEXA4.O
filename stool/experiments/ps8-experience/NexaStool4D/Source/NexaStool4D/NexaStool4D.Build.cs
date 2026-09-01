using UnrealBuildTool;

public class NexaStool4D : ModuleRules
{
	public NexaStool4D(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// layer folders (Custody/, Domain/, ...) resolve from the module root
		PrivateIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"Json",
			"JsonUtilities",
			"ProceduralMeshComponent",
			// diagnostics run log: RHI + RenderCore give the real GPU and
			// thread timing samples; HTTP drives the network probes
			"RHI",
			"RenderCore",
			"HTTP"
		});
	}
}
