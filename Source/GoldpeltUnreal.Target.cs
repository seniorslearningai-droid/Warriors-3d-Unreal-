using UnrealBuildTool;

public class GoldpeltUnrealTarget : TargetRules
{
	public GoldpeltUnrealTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GoldpeltUnreal");
	}
}
