using UnrealBuildTool;
using System.IO;

// NEXA Studio: the user-facing desktop application (roadmap: frontend/studio). It composes the core libraries and the
// projection adapter plugin. Apps compose modules; modules never depend on apps.
public class NexaStudio : ModuleRules
{
	public NexaStudio(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		CppStandard = CppStandardVersion.Cpp20;
		bEnableExceptions = true;
		bUseUnity = false;
		ShadowVariableWarningLevel = WarningLevel.Warning;
		UndefinedIdentifierWarningLevel = WarningLevel.Warning;

		// ModuleDirectory = nexa4d/frontend/studio/Source/NexaStudio -> four levels up = nexa4d
		string Nexa4dRoot = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "..", ".."));
		foreach (string lib in new string[] { "foundation", "world", "transactions", "constraints", "behaviour", "runtime", "intent", "planning", "creation", "interaction", "knowledge", "application" })
		{
			PublicIncludePaths.Add(Path.Combine(Nexa4dRoot, "backend", "libs", lib, "include"));
		}
		PublicIncludePaths.Add(Path.Combine(Nexa4dRoot, "third_party"));
		// the local model adapter, and the Windows HTTP client it talks to the runtime with
		PublicIncludePaths.Add(Path.Combine(Nexa4dRoot, "machine-learning", "models", "include"));
		PublicSystemLibraries.Add("winhttp.lib");
		PublicDefinitions.Add("NEXA4D_ROOT=\"" + Nexa4dRoot.Replace("\\", "/") + "\"");

		PrivateIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore",
			"Slate", "SlateCore", "RenderCore", "RHI", "ImageCore", "ImageWrapper",
			"ApplicationCore",   // the clipboard: "Copy" puts the whole conversation on it (2026-10-02)
			"NexaProjection"
		});
	}
}
