using UnrealBuildTool;

public class GoldpeltUnrealEditorTarget : TargetRules
{
	public GoldpeltUnrealEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("GoldpeltUnreal");
	}
}
