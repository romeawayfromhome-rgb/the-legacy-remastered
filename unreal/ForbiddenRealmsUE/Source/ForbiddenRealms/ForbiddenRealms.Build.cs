using UnrealBuildTool;
public class ForbiddenRealms : ModuleRules { public ForbiddenRealms(ReadOnlyTargetRules T):base(T){PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;PublicDependencyModuleNames.AddRange(new string[]{"Core", "ApplicationCore","CoreUObject","Engine","InputCore","Slate","SlateCore"});} }
