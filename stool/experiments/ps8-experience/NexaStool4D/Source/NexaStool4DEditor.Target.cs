using UnrealBuildTool;
using System.Collections.Generic;

public class NexaStool4DEditorTarget : TargetRules
{
	public NexaStool4DEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NexaStool4D");
	}
}
