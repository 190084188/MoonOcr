# MoonOcr 工业视觉 OCR 推理引擎

MoonOcr 是一个基于 PaddleOCR 的轻量级高性能 OCR（光学字符识别）推理引擎，专为工业视觉场景设计，支持 C# / .NET 平台调用。

## 项目结构

```
MoonOcr/
├── MoonOcr/                    # C++ 动态库项目
│   ├── include/                # 头文件
│   │   ├── ocr_det.h           # 文本检测
│   │   ├── ocr_rec.h           # 文本识别
│   │   ├── ocr_cls.h           # 方向分类
│   │   ├── paddleocr.h         # 主引擎
│   │   └── ...                 # Paddle Inference 相关头文件
│   ├── src/                    # 源代码
│   └── MoonOcr.cpp             # C# 导出接口实现
├── CsharpMoonOcrDemo/          # C# 测试项目
│   ├── MoonEngine.cs           # C# 封装类
│   └── Program.cs              # 测试程序
└── x64/                        # 编译输出目录
```

## 设计思路

### 1. 整体架构

MoonOcr 采用了分层设计：

```
┌─────────────────────────────────────────┐
│          C# 调用层 (MoonEngine)          │
├─────────────────────────────────────────┤
│       C++/CLI 导出层 (MoonOcr.cpp)       │
├─────────────────────────────────────────┤
│     PPOCR 引擎 (检测+识别+分类)           │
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
- **智能模型加载**: 支持从 YAML 文件自动提取内嵌字典，无需手动指定
- **灵活的方向分类**: 可通过传入空字符串关闭方向分类，节省内存

### 3. 源码修改说明

为支持更多模型，项目对 PaddleOCR 源码做了以下修改：

#### 3.1 `ocr_det.h` - 文本检测
注释掉了对模型名称的硬性限制（原代码会检查 `inference.yml` 中的 `model_name`）：

```cpp
// 原代码会被注释掉，不再限制模型名称
// std::string yaml_file_path = model_dir + "/inference.yml";
// if (yaml_file.is_open()) { ... }
```

#### 3.2 `ocr_cls.h` - 方向分类
同样注释掉了对分类器模型名称的限制：

```cpp
// 原代码会被注释掉
// if (!model_name.empty() && model_name != "PP-LCNet_x0_25_textline_ori" && ...)
//     std::cerr << "Error: " << model_name << " is currently not supported.";
```

#### 3.3 `ocr_rec.h` - 文本识别
删除了对 label_path 文件名的判断逻辑，并增加了从 YAML 提取字典的功能：

- 不再检查字典文件是否叫 `ppocr_keys.txt`
- 自动从模型的 `inference.yml` 中提取 `character_dict` 列表
- 生成 `yaml_embedded_keys.txt` 供引擎使用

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

### 3. 下载 PPOCR 模型

从 PaddleOCR 官方模型库下载：

```bash
# 文本检测模型
wget https://paddleocr.bj.bcebos.com/PP-OCRv4/PP-OCRv4_mobile_det_infer.tar

# 英文识别模型（推荐用于英文场景）
wget https://paddleocr.bj.bcebos.com/PP-OCRv5/multilingual/en_PP-OCRv5_mobile_rec_infer.tar

# 中文字典
wget https://paddleocr.bj.bcebos.com/PP-OCRv4/keys.txt
```

模型目录结构：
```
Models/
├── PP-OCRv4_mobile_det_infer/
│   ├── inference.pdmodel
│   ├── inference.pdiparams
│   └── inference.yml
├── en_PP-OCRv5_mobile_rec_infer/
│   ├── inference.pdmodel
│   ├── inference.pdiparams
│   └── inference.yml
└── en_dict.txt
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

### 编译 C# 测试项目

1. 用 Visual Studio 打开 `CsharpMoonOcrDemo`
2. 确保引用了编译好的 `MoonOcr.dll`
3. 将模型文件复制到输出目录的 `Models` 文件夹

---

## 使用方法

### 1. 准备模型文件

在测试程序输出目录创建以下结构：
```
CsharpMoonOcrDemo\bin\x64\Release\
├── MoonOcr.dll
├── Models\
│   ├── PP-OCRv4_mobile_det_infer\
│   ├── en_PP-OCRv5_mobile_rec_infer\
│   └── en_dict.txt
└── 2.png  # 测试图片
```

### 2. C# 调用示例

```csharp
using (var engine = new MoonEngine(
    detPath: @"Models\PP-OCRv4_mobile_det_infer",
    recPath: @"Models\en_PP-OCRv5_mobile_rec_infer",
    dictPath: @"Models\en_dict.txt",
    clsPath: "",  // 传空字符串关闭方向分类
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

| 参数 | 说明 |
|------|------|
| detModelDir | 文本检测模型目录 |
| recModelDir | 文本识别模型目录 |
| dictPath | 字典文件路径 |
| clsModelDir | 方向分类模型目录（传空字符串可跳过） |
| enableMkldnn | 是否启用 MKL-DNN 加速 |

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
A: 检查字典文件是否正确，尝试使用模型自带的字典；**同时检查输入图片格式是否为 24 位彩图**

---

## 许可证

本项目代码基于 Apache License 2.0，使用的 PaddlePaddle 组件遵循其各自的许可证。
