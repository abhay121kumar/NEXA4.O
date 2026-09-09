using UnrealBuildTool;
using System.Collections.Generic;

public class NexaStudioEditorTarget : TargetRules
{
	public NexaStudioEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NexaStudio");
	}
}
