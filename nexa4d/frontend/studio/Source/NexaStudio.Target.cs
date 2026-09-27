using UnrealBuildTool;
using System.Collections.Generic;

public class NexaStudioTarget : TargetRules
{
	public NexaStudioTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NexaStudio");
	}
}
