using UnrealBuildTool;
using System.IO;

// Unreal projection adapter (roadmap: frontend/rendering/unreal). Dependency direction: the adapter includes the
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

		// ModuleDirectory = nexa4d/frontend/rendering/unreal/NexaProjection/Source/NexaProjection -> six levels up = nexa4d
		string Nexa4dRoot = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "..", "..", "..", ".."));
		foreach (string lib in new string[] { "foundation", "world", "transactions", "constraints", "behaviour", "runtime", "intent", "planning", "creation", "interaction", "knowledge", "learning", "application", "revision", "dialogue" })
		{
			PublicIncludePaths.Add(Path.Combine(Nexa4dRoot, "backend", "libs", lib, "include"));
		}
		PublicIncludePaths.Add(Path.Combine(Nexa4dRoot, "third_party"));
		// the local model adapter, and the Windows HTTP client it talks to the runtime with
		PublicIncludePaths.Add(Path.Combine(Nexa4dRoot, "machine-learning", "models", "include"));
		PublicSystemLibraries.Add("winhttp.lib");
		PublicDefinitions.Add("NEXA4D_ROOT=\"" + Nexa4dRoot.Replace("\\", "/") + "\"");

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine",
			"ProceduralMeshComponent"
		});
	}
}
