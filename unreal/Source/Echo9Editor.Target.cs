using UnrealBuildTool;
public class Echo9EditorTarget : TargetRules {
 public Echo9EditorTarget(TargetInfo Target): base(Target) { Type=TargetType.Editor; DefaultBuildSettings=BuildSettingsVersion.V5; IncludeOrderVersion=EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("Echo9"); }
}
