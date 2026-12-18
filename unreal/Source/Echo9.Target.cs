using UnrealBuildTool;
public class Echo9Target : TargetRules {
 public Echo9Target(TargetInfo Target): base(Target) { Type=TargetType.Game; DefaultBuildSettings=BuildSettingsVersion.V6; IncludeOrderVersion=EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("Echo9"); }
}
