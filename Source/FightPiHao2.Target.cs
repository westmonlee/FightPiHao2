using UnrealBuildTool;
using System.Collections.Generic;

public class FightPiHao2Target : TargetRules
{
	public FightPiHao2Target(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.AddRange(new string[] { "FightPiHao2" });
	}
}
