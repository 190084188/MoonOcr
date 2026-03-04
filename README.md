# MoonOcr 工业视觉 OCR 推理引擎

MoonOcr 是一个基于 PaddleOCR 的轻量级高性能 OCR（光学字符识别）推理引擎，专为工业视觉场景设计，支持 C# / .NET 平台调用。

## 设计思路

### 1. 整体架构

MoonOcr 采用了分层设计：

```
┌─────────────────────────────────────────┐
│          C# 调用层 (MoonEngine)          │
├─────────────────────────────────────────┤
│       C++/CLI 导出层 (MoonOcr.cpp)       │
├─────────────────────────────────────────┤
│     PPOCR 3.4 引擎 (基于 PaddleX)         │
├─────────────────────────────────────────┤
│        Paddle Inference 推理库           │
└─────────────────────────────────────────┘
```

### 2. 核心技术特性

- **内存零拷贝**: 直接使用 `cv::Mat` 包装 C# 传来的指针，避免额外的内存分配和拷贝
- **UI 截图优化**: 针对电脑屏幕渲染的 ClearType 字体进行专项优化
  - 图像放大 2.5 倍，使用 `INTER_CUBIC` 双三次插值保留平滑边缘
  - 添加 32 像素 Padding 防止边缘文字被切掉
  - 坐标双重逆向还原，确保坐标准确
- **智能模型加载**: PPOCR 3.4 自动从 YAML 文件提取内嵌字典，无需手动指定字典文件
- **灵活的方向分类**: 可通过传入空字符串关闭方向分类，节省内存
- **PPOCR 3.4 兼容**: 基于最新的 PaddleX 架构，支持更多模型和功能

### 3. 重要更新：PPOCR 3.4 升级说明

项目已从 PPOCR 3.0 升级到 PPOCR 3.4（基于 PaddleX），主要变化包括：

#### 3.1 必须配置 `paddlex_config` 参数
**重要提示**：PPOCR 3.4 引擎初始化时必须配置 `paddlex_config` 参数，指向 `OCR.yaml` 配置文件，否则会报错。

在 `MoonOcr.cpp` 中已自动处理：
```cpp
// 设置paddlex_config,PPOCR引擎的初始化必须加载padllex_config，即OCR.yaml文件，否则会报错
params.paddlex_config = GetDllPath() + "\\configs\\OCR.yaml";
```

#### 3.2 自动字典加载
PPOCR 3.4 会自动从模型的 `inference.yml` 文件中提取 `character_dict` 列表，不再需要手动指定字典文件路径。

#### 3.3 默认功能关闭
PPOCR 3.4 默认开启了一些新功能，在 MoonOcr 中已显式关闭以保持兼容性：
```cpp
params.use_doc_orientation_classify = false; // 关闭文档整页方向分类
params.use_doc_unwarping = false;            // 关闭文档图像矫正（防弯曲透视）
```

### 4. C# 交互接口

MoonOcr 通过 P/Invoke 与 C# 交互，使用 1 字节对齐确保内存布局一致：

```csharp
[StructLayout(LayoutKind.Sequential, Pack = 1)]
struct MoonTextBlock {
    int x, y, width, height;
    float confidence;
    IntPtr text;
}
```

---

## 环境配置与依赖下载

### 1. 基础开发环境

- **Visual Studio 2022** (需安装 C++ 桌面开发 workload)
- **.NET Framework 4.8** 或更高版本
- **Windows 10/11 x64**

### 2. 下载 Paddle Inference

#### 方式一：从官网下载预编译版本（推荐）

1. 访问 [Paddle Inference 发布页面](https://github.com/PaddlePaddle/Paddle/releases)
2. 下载 `paddle_inference_install_dir.zip`（选择带 CUDA 的版本或 CPU 版本）
3. 解压到指定目录，例如 `D:\paddle_inference`

#### 方式二：从源码编译

```bash
# 克隆 Paddle Inference 仓库
git clone https://github.com/PaddlePaddle/Paddle.git
cd Paddle

# 创建构建目录
mkdir build && cd build

# 配置编译选项（根据需要启用 CUDA、TensorRT 等）
cmake .. -DPY_VERSION=OFF \
         -DWITH_GPU=OFF \
         -DWITH_MKL=ON \
         -DWITH_TESTING=OFF \
         -DCMAKE_BUILD_TYPE=Release

# 编译
msbuild paddle_inference.sln /p:Configuration=Release /p:Platform=x64
```

### 3. 下载 PPOCR 3.4 模型

从 PaddleOCR 官方模型库下载：

```bash
# 文本检测模型（推荐使用 PP-OCRv4 或更高版本）
wget https://paddleocr.bj.bcebos.com/PP-OCRv4/PP-OCRv4_mobile_det_infer.tar

# 英文识别模型（推荐用于英文场景）
wget https://paddleocr.bj.bcebos.com/PP-OCRv5/multilingual/en_PP-OCRv5_mobile_rec_infer.tar

# 中文识别模型
wget https://paddleocr.bj.bcebos.com/PP-OCRv5/multilingual/ch_PP-OCRv5_mobile_rec_infer.tar
```

**注意**：PPOCR 3.4 会自动从模型的 `inference.yml` 文件中提取字典，通常不需要单独下载字典文件。

模型目录结构：
```
Models/
├── PP-OCRv4_mobile_det_infer/
│   ├── inference.pdmodel
│   ├── inference.pdiparams
│   └── inference.yml          # 包含模型配置和字典信息
├── en_PP-OCRv5_mobile_rec_infer/
│   ├── inference.pdmodel
│   ├── inference.pdiparams
│   └── inference.yml          # 包含英文字典信息
└── ch_PP-OCRv5_mobile_rec_infer/
    ├── inference.pdmodel
    ├── inference.pdiparams
    └── inference.yml          # 包含中文字典信息
```

### 4. 配置 OpenCV

项目使用 OpenCV 进行图像处理：

1. 下载 [OpenCV 4.x Windows 版本](https://opencv.org/releases/)
2. 解压到 `D:\opencv\build\`
3. 确保目录结构包含：
   - `D:\opencv\build\include\opencv2\`
   - `D:\opencv\build\x64\vc16\lib\`

---

## 项目配置

### 1. 设置附加包含目录

在 `MoonOcr.vcxproj` 中配置（Release|x64 配置）：

```
附加包含目录:
$(ProjectDir)include
D:\opencv\build\include
D:\paddle_inference\paddle_include
```

### 2. 设置附加库目录

```
附加库目录:
$(ProjectDir)lib
D:\opencv\build\x64\vc16\lib
D:\paddle_inference\lib
```

### 3. 设置附加依赖项

```
附加依赖项:
paddle_inference.lib
opencv_world4110.lib
Shlwapi.lib
yaml-cpp.lib
gflags_static.lib
```

### 4. 环境变量（可选）

将以下路径添加到系统 PATH：
```
D:\paddle_inference\lib
D:\opencv\build\x64\vc16\bin
```

---

## 编译

### 编译 MoonOcr DLL

1. 用 Visual Studio 2022 打开 `MoonOcr.sln`
2. 选择 **Release | x64** 配置
3. 生成解决方案（Ctrl+Shift+B）

编译产物位于：
```
MoonOcr\x64\Release\MoonOcr.dll
```

**重要**：确保 `MoonOcr\src\configs\OCR.yaml` 配置文件随 DLL 一起发布。

### 编译 C# 测试项目

1. 用 Visual Studio 打开 `CsharpMoonOcrDemo`
2. 确保引用了编译好的 `MoonOcr.dll`
3. 将模型文件复制到输出目录的 `Models` 文件夹
4. 确保 `configs` 目录及其中的 `OCR.yaml` 文件随 DLL 一起发布

---

## 使用方法

### 1. 准备模型文件和配置文件

在测试程序输出目录创建以下结构：
```
CsharpMoonOcrDemo\bin\x64\Release\
├── MoonOcr.dll
├── configs\                    # 必须的配置文件目录
│   └── OCR.yaml               # PPOCR 3.4 配置文件
├── Models\                    # 模型目录
│   ├── PP-OCRv4_mobile_det_infer\
│   ├── en_PP-OCRv5_mobile_rec_infer\
│   └── ch_PP-OCRv5_mobile_rec_infer\
└── test.png                   # 测试图片
```

### 2. C# 调用示例

```csharp
using (var engine = new MoonEngine(
    detPath: @"Models\PP-OCRv4_mobile_det_infer",
    recPath: @"Models\en_PP-OCRv5_mobile_rec_infer",
    dictPath: "",              // PPOCR 3.4 自动从 YAML 加载字典，可传空字符串
    clsPath: "",               // 传空字符串关闭方向分类
    enableMkldnn: false))
{
    using (var bmp = new Bitmap("test.png"))
    {
        var results = engine.Run(bmp);
        foreach (var res in results)
        {
            Console.WriteLine($"文本: {res.Text}, 置信度: {res.Confidence}%");
        }
    }
}
```

### 3. 参数说明

| 参数 | 说明 | 注意事项 |
|------|------|----------|
| detModelDir | 文本检测模型目录 | 必须提供 |
| recModelDir | 文本识别模型目录 | 必须提供 |
| dictPath | 字典文件路径 | PPOCR 3.4 自动从 YAML 加载，可传空字符串 |
| clsModelDir | 方向分类模型目录 | 传空字符串可跳过方向分类 |
| enableMkldnn | 是否启用 MKL-DNN 加速 | 默认 false |

**重要**：PPOCR 3.4 会自动从模型的 `inference.yml` 文件中提取字典，`dictPath` 参数通常可以传空字符串。

---

## 性能优化建议

1. **关闭不需要的功能**: 如果不需要方向分类，传空字符串给 `clsModelDir`
2. **选择合适的模型**: `mobile` 版本比 `server` 版本更快，但精度略低
3. **调整图像尺寸**: 对于大图像，可以先缩放再传入，减少预处理时间
4. **使用 MKL-DNN**: 在 CPU 环境下可启用 MKL-DNN 加速

---

## 重要提示：输入图片格式要求

### 风险说明

`OCR_Detect_Engine` 和 `MoonRunOcr` 函数**默认输入是 3 通道 RGB 彩图**。如果在调用前不对输入图片进行通道分析，可能导致以下问题：

| 输入格式 | 直接传入的后果 |
|---------|---------------|
| 灰度图 (8位) | 颜色通道错位，识别结果乱码 |
| 32位 RGBA 图 | Alpha 通道被误读为颜色，识别错误 |
| 1位二值图 | 完全无法识别 |

### 解决方案

#### 方案一：使用 MoonEngine 类（C# 推荐）

`MoonEngine.cs` 已封装自动转换逻辑，内部使用 `Format24bppRgb` 锁定图片格式：

```csharp
BitmapData bmpData = bmp.LockBits(rect, ImageLockMode.ReadOnly, PixelFormat.Format24bppRgb);
```

#### 方案二：直接调用 MoonRunOcr 函数

如果需要直接调用底层函数，必须在应用端进行通道分析：

```csharp
// 在调用前检查并转换图片格式
private static Bitmap Ensure24bppRgb(Bitmap source)
{
    if (source.PixelFormat == PixelFormat.Format24bppRgb)
        return source;

    // 创建 24bppRgb 格式的新图片
    Bitmap target = new Bitmap(source.Width, source.Height, PixelFormat.Format24bppRgb);
    using (Graphics g = Graphics.FromImage(target))
    {
        g.DrawImage(source, 0, 0, source.Width, source.Height);
    }
    return target;
}

// 使用前先转换
using (Bitmap bmp24 = Ensure24bppRgb(originalBmp))
{
    var results = engine.Run(bmp24);
}
```

#### 方案三：扩展 C++ 端支持

可以在 C++ 端添加自动通道转换逻辑，但这会增加额外的性能开销。

### 总结

| 使用方式 | 是否需要手动处理 |
|---------|-----------------|
| `MoonEngine.Run()` | 自动处理 |
| `MoonRunOcr()` 直接调用 | 必须确保输入为 24bppRgb |
| `OCR_Detect_Engine()` |  必须确保输入为 24bppRgb |

---

## 常见问题

### Q: 编译报错找不到 paddle_inference.lib
A: 确保已正确下载 Paddle Inference 并配置附加库目录

### Q: 模型加载失败
A: 检查模型路径是否正确，确保 `inference.pdmodel` 或 `inference.pdiparams` 文件存在

### Q: 识别结果为空或乱码
A: 检查输入图片格式是否为 24 位彩图；检查模型是否包含正确的 `inference.yml` 文件

### Q: PPOCR 3.4 初始化失败，提示缺少配置
A: **重要**：确保 `configs\OCR.yaml` 配置文件随 DLL 一起发布。PPOCR 3.4 必须在初始化参数中配置 `paddlex_config` 参数。

### Q: 字典文件还需要单独下载吗？
A: PPOCR 3.4 会自动从模型的 `inference.yml` 文件中提取字典，通常不需要单独下载字典文件。如果模型不包含字典信息，可以手动指定字典路径。

---

## 许可证

本项目代码基于 Apache License 2.0，使用的 PaddlePaddle 组件遵循其各自的许可证。
```

## 主要更新内容总结

1. **架构升级**：明确说明从 PPOCR 3.0 升级到基于 PaddleX 的 PPOCR 3.4
2. **配置要求**：强调必须配置 `paddlex_config` 参数（OCR.yaml 文件）
3. **字典加载**：说明 PPOCR 3.4 自动从 YAML 文件加载字典，`dictPath` 参数可传空字符串
4. **文件结构**：更新了项目结构，包含 `configs` 目录和 `OCR.yaml` 文件
5. **使用说明**：更新了 C# 调用示例，反映参数变化
6. **常见问题**：添加了 PPOCR 3.4 特有的问题解答

这些更新确保了文档与当前代码实现保持一致，特别是强调了 PPOCR 3.4 必须配置 `paddlex_config` 参数的重要要求。