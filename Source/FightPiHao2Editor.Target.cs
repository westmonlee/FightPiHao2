using UnrealBuildTool;
using System.Collections.Generic;

public class FightPiHao2EditorTarget : TargetRules
{
	public FightPiHao2EditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.AddRange(new string[] { "FightPiHao2" });
	}
}
