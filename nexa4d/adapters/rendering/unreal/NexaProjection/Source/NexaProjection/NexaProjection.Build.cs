using UnrealBuildTool;
using System.IO;

// Unreal projection adapter (roadmap: adapters/rendering/unreal). Dependency direction: the adapter includes the
// header-only core libraries; the core never includes Unreal. The core uses exceptions (nlohmann/json), so exceptions
// are enabled here and in the application module only.
public class NexaProjection : ModuleRules
{
	public NexaProjection(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppStandard = CppStandardVersion.Cpp20;
		bEnableExceptions = true;
		bUseUnity = false;
		ShadowVariableWarningLevel = WarningLevel.Warning;
		UndefinedIdentifierWarningLevel = WarningLevel.Warning;

		// ModuleDirectory = nexa4d/adapters/rendering/unreal/NexaProjection/Source/NexaProjection -> six levels up = nexa4d
		string Nexa4dRoot = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "..", "..", "..", ".."));
		foreach (string lib in new string[] { "foundation", "world", "transactions", "constraints", "behaviour", "runtime", "intent", "planning", "creation", "interaction" })
		{
			PublicIncludePaths.Add(Path.Combine(Nexa4dRoot, "libs", lib, "include"));
		}
		PublicIncludePaths.Add(Path.Combine(Nexa4dRoot, "third_party"));
		PublicDefinitions.Add("NEXA4D_ROOT=\"" + Nexa4dRoot.Replace("\\", "/") + "\"");

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine",
			"ProceduralMeshComponent"
		});
	}
}
