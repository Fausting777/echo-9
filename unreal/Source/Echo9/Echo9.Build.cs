using UnrealBuildTool;
public class Echo9 : ModuleRules {
 public Echo9(ReadOnlyTargetRules Target) : base(Target) { PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs; PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore"}); }
}
