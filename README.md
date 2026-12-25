# 汽车交互展示 · 工程说明

[电脑运行包](https://github.com/LixinZhangWorkSpace/CarShowcase-UE5/releases/download/v2.3/CarShowcase_Win64.zip) · [安卓安装包](https://github.com/LixinZhangWorkSpace/CarShowcase-UE5/releases/download/v2.3/CarShowcase-arm64.apk) · [工程说明](Docs/README.md)

## 下载与编译

仓库中的模型、地图和运行包使用大文件存储。克隆时需要安装相应扩展并下载文件内容。

```powershell
git lfs install
git clone https://github.com/LixinZhangWorkSpace/CarShowcase-UE5.git
git -C CarShowcase-UE5 lfs pull
```

本机已复现中文工程路径在编译参数文件中被读成乱码的问题。编译前，将 `Project` 文件夹放到不含中文的短路径，例如 `D:\UEProjects\CarShowcase`，再运行 `BuildEditor.bat`。移动工程后重新生成解决方案，避免沿用旧目录中的编译缓存。中文注释和中文界面保留。

**张力心**　｜　技术美术 B 卷　｜　2026 年 12 月 25 日

| 项目 | 说明 |
| --- | --- |
| 引擎版本 | 虚幻引擎 5.6.1|
| 实际用时 | 找素材 1 天，开发 2 天 |
| 展示车型 | 2022 款梅赛德斯－迈巴赫 S 级 |
| 开发方式 | C++ 实现交互，蓝图配置车辆、灯光和配色。 |
| 运行平台 | Windows 64 位、安卓横屏，安卓包使用 64 位 ARM 架构和 ASTC 纹理 |

## 运行包位置

**电脑端**　将 `Build/Windows/CarShowcase_Win64.zip` 完整解压，进入 `Windows`，双击 `CarShowcase.exe`。可执行文件依赖同级资源目录，单独复制会无法加载展厅。按 Alt + F4 退出。

**安卓端**　安装 `Build/Android/CarShowcase-arm64.apk`。资源已内嵌，最低系统接口级别为 26。使用开发签名，未做应用商店发行。

**编辑器**　在装有虚幻引擎 5.6.1、Visual Studio 的 C++ 游戏开发组件和 Windows SDK 的电脑上，先运行 `Project/BuildEditor.bat`，再打开 `Project/CarShowcase.uproject`。进入 `L_Studio` 后点击运行。

| 操作 | 键鼠 | 触屏 |
| --- | --- | --- |
| 环绕与缩放 | 按住左键拖动，滚轮缩放 | 单指拖动，双指缩放 |
| 独立开合 | 单击可见门板或尾厢盖 | 轻点门板或尾厢盖 |
| 四门、尾厢、车灯 | D、H、L | 底栏对应按钮 |
| 车漆 | 数字键 1 至 5 | 轻点色块 |
| 复位镜头、保存、读取 | R、S、O | 顶部对应按钮 |
| 画质 | Q 切换渲染比例 | 自动使用触控布局 |

![四门和尾厢开启](Docs/开门.jpg)

## 文件结构

```text
张力心_技美B卷_20261225/
├── Project/
│   ├── CarShowcase.uproject
│   ├── BuildEditor.bat
│   ├── BuildAndroid.bat
│   ├── Config/
│   ├── Content/CarShowcase/
│   │   ├── Maps/
│   │   ├── Blueprints/
│   │   ├── Meshes/
│   │   ├── Materials/
│   │   └── Textures/
│   └── Source/CarShowcase/
├── Build/
│   ├── Windows/CarShowcase_Win64.zip
│   └── Android/CarShowcase-arm64.apk
└── Docs/README.md
```

| 模块 | 职责 |
| --- | --- |
| [镜头和输入](Project/Source/CarShowcase/Showroom.cpp) | 把鼠标、键盘和触点转换为交互命令，计算最终视角 |
| [车辆装配](Project/Source/CarShowcase/ShowVehicle.cpp) | 绑定网格、分发开关命令、保存和读取配置 |
| [车辆组件](Project/Source/CarShowcase/VehicleSystems.cpp) | 处理门板开合、换色和灯光 |
| [界面绘制](Project/Source/CarShowcase/Display.cpp) | 绘制按钮、维护点击区域、反馈当前状态 |
| [自动检查](Project/Source/CarShowcase/ShowroomCheck.cpp) | 检查轨道相机、手势、开合、材质和存档 |



## 各项交互的实现思路

### 一、镜头环绕、缩放与防穿模

鼠标按住左键后记录相邻两次指针位置的差值，换算成目标水平角和仰角。水平角允许绕车一圈，跨越正负 180 度时按最短角差过渡；仰角限制在 4 至 68 度。滚轮按目标距离乘除 1.065，允许距离为 350 至 1050 厘米，近距离观察时降低转速。

相机分别保存“当前值”和“目标值”。每帧用指数阻尼追赶目标值，旋转、缩放和复位使用各自的跟随速度。最终位置由车身观察中心、方向和距离计算，相机持续朝向车身。防穿模采用当前车型全开范围外的最小观察半径。

关键代码在 [镜头与输入](Project/Source/CarShowcase/Showroom.cpp) 的 `UpdateInput`、`Pointer`、`Orbit`、`Scroll`、`Follow` 和 `CalcCamera`。验收时全开四门和尾厢，在最近距离连续绕车并调整仰角，确认镜头不会进入车体。

### 二、车门与后备箱开合

车门、尾厢各使用一个独立网格和铰链控制组件。网格原点设在转轴处，车辆蓝图保存安装位置、打开角度和行程时间。收到开关命令后，只改变目标状态，保留当前进度；每帧按经过的时间增减进度，再经平滑曲线和四元数插值计算相对旋转，实现缓入缓出。中途反向沿当前进度返回，避免突然跳到关闭位置。

按 D 或点击四门按钮时，全部关闭则全开，任意门打开则全关；H 单独控制后备箱。直接点击门板时，先把屏幕坐标反投影成射线，再用最近命中的网格寻找对应铰链。按下和松开须命中同一部件，超过拖动阈值或加入第二根手指会取消点击，避免绕车时误开门。

关键代码在 [车辆装配](Project/Source/CarShowcase/ShowVehicle.cpp) 的 `BeginPlay`、`PickDoor`、`DoorMask`、`Doors`，以及 [车辆组件](Project/Source/CarShowcase/VehicleSystems.cpp) 的 `AttachPanel`、`SetOpen`、`Advance`。

### 三、大灯与尾灯开关

车辆开始运行时，按 `Head`、`Tail` 材质槽名为灯罩创建动态材质实例，并将四盏聚光灯注册到灯光组件。按 L 或点击车灯按钮后，同一条命令同时修改灯罩的 `Glow` 参数和真实光源可见性。前灯和尾灯使用不同颜色、发光倍率及照射范围，让灯罩变亮的同时，在地面形成白色和红色光斑。

关键代码在 [车辆组件](Project/Source/CarShowcase/VehicleSystems.cpp) 的 `RegisterLens`、`RegisterLight`、`SwitchLights`。实体光源的位置、锥角和强度在 [车辆装配](Project/Source/CarShowcase/ShowVehicle.cpp) 中配置。

### 四、车漆颜色切换与过渡

配色数组保存标签和颜色，界面根据数组绘制色块，数字键 1 至 5 与色块调用同一个选色入口。初始化时按 `Paint` 槽名为车身和五个活动部件创建动态材质实例并缓存。选色时记录当前显示色、目标索引和计时起点，在 0.58 秒内平滑插值，并同步写入各实例的 `Tint` 参数。

双色车漆由遮罩区分上下区域，上部金色使用材质中的独立参数，选色主要改变下半车身。连续点选时，以正在显示的颜色作为下一次过渡起点。过渡结束后停止车漆组件的逐帧更新，避免静止状态反复写参数。

关键代码在 [车辆组件](Project/Source/CarShowcase/VehicleSystems.cpp) 的 `RegisterPaint`、`Choose`、`TickComponent`、`Apply`，色块入口在 [界面绘制](Project/Source/CarShowcase/Display.cpp)。

### 五、输入适配与界面

键鼠、按钮和触摸最终共用车辆命令与组件接口。界面绘制和点击区域采用同一套缩放换算，按压时只缩小按钮画面，热区保持原尺寸。单指拖动驱动环绕，双指通过指距比值驱动缩放；捏合后等待两个触点都离开才恢复新手势。触摸后短时间屏蔽兼容鼠标输入，避免一次触碰被处理两次。

关键代码在 [镜头与输入](Project/Source/CarShowcase/Showroom.cpp) 的 `UpdateInput`、`TouchFrame`、`Command`，以及 [界面绘制](Project/Source/CarShowcase/Display.cpp) 的 `DrawHUD`、`FindButton`。

### 六、配置保存与恢复

保存内容包括颜色下标、灯光状态、四门独立开合目标和尾厢目标。四门用四个位记录，例如左前与右后同时打开时对应数值为 9。读取时检查文件和颜色索引，再通过原有的车漆、灯光和铰链接口恢复，镜头由复位按钮单独控制。

关键代码在 [车辆装配](Project/Source/CarShowcase/ShowVehicle.cpp) 的 `Store`、`Restore`。

## 素材来源表

| 名称 | 来源地址 | 是否修改 | 修改内容 |
| --- | --- | --- | --- |
| 迈巴赫车模 `2022_Mercedes-Benz_S-Class_Maybach_low.blend` | [Fab](https://www.fab.com/) | 是 | 整理原始对象，简化轮组及内饰，拆分门板、车身、轮组和尾厢，重设轴心及材质槽 |
| 车漆分区 `ColorBodyMASK.jpg` | [Fab](https://www.fab.com/)，同一车模资源包 | 是 | 缩小并转换为双色漆分区遮罩 |
| 风挡遮罩 `WindsMaskOPC.jpg` | [Fab](https://www.fab.com/)，同一车模资源包 | 是 | 缩小后用于风挡玻璃透明度 |
| 车牌 `PlateDFS.jpg` | [Fab](https://www.fab.com/)，同一车模资源包 | 是 | 调整尺寸并接入车牌材质 |
| 仪表与内饰 `InteriorDFS.jpg` | [Fab](https://www.fab.com/)，同一车模资源包 | 是 | 缩小后用于座舱屏幕与仪表 |
| 环形展台、地面、墙面与灯带 | [展台网格](Project/Content/CarShowcase/Meshes/SM_Studio.uasset) | 新建 | 制作展厅与灯带，按镜头范围布光 |
| 车辆、玻璃、灯罩、地面材质 | [工程材质目录](Project/Content/CarShowcase/Materials) | 新建 | 搭建清漆、玻璃、金属、橡胶、灯罩等材质，开放交互参数 |




## 实际用时

找素材 **1 天**，开发 **2 天**。

## 验证与已知问题


- 安卓安装包已核对签名、资源内嵌及文件对齐。暂未在实体手机上验证触控精度、发热和持续帧率。触控采用逐帧采样，低帧率下极短轻触可能漏检。
- 迈巴赫整车约 79.7 万个三角形。移动端仍可针对轮组、内饰和透明表面继续减负。屏幕空间反射受当前视野限制。


