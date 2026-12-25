using UnrealBuildTool;
public class CarShowcaseTarget : TargetRules
{
    public CarShowcaseTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        // 两个构建目标保持同一套头文件顺序，避免只在编辑器里编译通过。
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_6;
        ExtraModuleNames.Add("CarShowcase");
    }
}
