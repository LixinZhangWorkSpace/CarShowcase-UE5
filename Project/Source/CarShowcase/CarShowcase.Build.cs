using UnrealBuildTool;
public class CarShowcase : ModuleRules
{
    public CarShowcase(ReadOnlyTargetRules t) : base(t)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // 安卓和桌面共用这个模块，不要把编辑器专用的导入工具加到运行时依赖里。
        PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","Slate","SlateCore"});
    }
}
