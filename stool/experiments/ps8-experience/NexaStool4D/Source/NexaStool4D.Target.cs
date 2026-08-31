using UnrealBuildTool;
using System.Collections.Generic;

public class NexaStool4DTarget : TargetRules
{
	public NexaStool4DTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NexaStool4D");
	}
}
