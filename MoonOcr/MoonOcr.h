#pragma once

#define MOON_API extern "C" __declspec(dllexport)

// 强制 1 字节对齐，确保 C# 和 C++ 内存完全一致
#pragma pack(push, 1) 
struct MoonTextBlock {
    int x;
    int y;
    int width;
    int height;
    float confidence;
    char* text;
};

struct MoonPageResult {
    MoonTextBlock* blocks;
    int count;
};
#pragma pack(pop)

MOON_API void* MoonInitEngine(
    const char* detModelDir,   // 检测模型目录
    const char* clsModelDir,   // 方向分类模型目录 (可传空字符串跳过)
    const char* recModelDir,   // 识别模型目录
    const char* dictPath,      // 字典文件路径
    bool enabel_mkldnn         // 是否开启 MKL-DNN 加速
);

MOON_API MoonPageResult* MoonRunOcr(
    void* engineHandle,
    unsigned char* imgData, int width, int height, int stride, int channels);

MOON_API void MoonFreeResult(MoonPageResult* result);
MOON_API void MoonReleaseEngine(void* engineHandle);