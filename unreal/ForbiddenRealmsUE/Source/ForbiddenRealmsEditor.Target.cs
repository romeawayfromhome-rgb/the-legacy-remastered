using UnrealBuildTool; using System.Collections.Generic;
public class ForbiddenRealmsEditorTarget : TargetRules { public ForbiddenRealmsEditorTarget(TargetInfo T):base(T){Type=TargetType.Editor;DefaultBuildSettings=BuildSettingsVersion.Latest;IncludeOrderVersion=EngineIncludeOrderVersion.Latest;ExtraModuleNames.Add("ForbiddenRealms");} }
