using UnrealBuildTool; using System.Collections.Generic;
public class ForbiddenRealmsTarget : TargetRules { public ForbiddenRealmsTarget(TargetInfo T):base(T){Type=TargetType.Game;DefaultBuildSettings=BuildSettingsVersion.Latest;IncludeOrderVersion=EngineIncludeOrderVersion.Latest;ExtraModuleNames.Add("ForbiddenRealms");} }
