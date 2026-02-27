#include "MoonOcr.h"
#include <windows.h>
#include <opencv2/opencv.hpp>
#include "paddleocr.h"
#include "utility.h"
#include <args.h>

// 1. 动态初始化引擎，返回引擎内存句柄
extern "C" __declspec(dllexport) void* OCR_Init_Engine(const char* detDir, const char* recDir, const char* dictPath, bool enable_mkldnn=false) {
    // 每次实例化前，重写全局配置宏
    FLAGS_det_model_dir = detDir;
    FLAGS_rec_model_dir = recDir;
    FLAGS_rec_char_dict_path = dictPath;
    FLAGS_cls_model_dir = ""; // 默认关闭方向分类加速推理
    //小目标不开启mkldnn
    FLAGS_enable_mkldnn = enable_mkldnn;
    // 返回全新的独立引擎指针
    return new PaddleOCR::PPOCR();
}
extern "C" __declspec(dllexport) MoonPageResult* OCR_Detect_Engine(void* engineHandle, unsigned char* dataPtr, int img_h, int img_w) {
    if (!engineHandle || !dataPtr) return nullptr;
    // 计算步长，RGB彩图默认一行像素为宽度的3倍，通道为3
    int stride = img_w * 3;
    return MoonRunOcr(engineHandle, dataPtr, img_w, img_h, stride, 3);
}
// 3. 销毁指定的引擎
extern "C" __declspec(dllexport) void Destroy_OCR_Engine(void* engineHandle) {
    if (engineHandle) {
        delete static_cast<PaddleOCR::PPOCR*>(engineHandle);
    }
}
// 4. 释放推理结果内存
extern "C" __declspec(dllexport) void Free_OCR_Result(MoonPageResult* result) {
    MoonFreeResult(result);
}
MOON_API void* MoonInitEngine(const char* detModelDir, const char* clsModelDir, const char* recModelDir, const char* dictPath,bool enabel_mkldnn=false) {
    // 1. 动态接收 C# 传来的绝对路径
    if (detModelDir) FLAGS_det_model_dir = detModelDir;
    if (recModelDir) FLAGS_rec_model_dir = recModelDir;
    if (dictPath)    FLAGS_rec_char_dict_path = dictPath;

    // 2. 智能处理方向分类模型
    if (clsModelDir && strlen(clsModelDir) > 0) {
        FLAGS_cls_model_dir = clsModelDir;
        FLAGS_use_angle_cls = true; // 开启方向分类
    }
    else {
        FLAGS_cls_model_dir = "";
        FLAGS_use_angle_cls = false; // 关闭方向分类，加快推理速度
    }
    //小目标不开启mkldnn
    FLAGS_enable_mkldnn = enabel_mkldnn;
    // 返回引擎指针
    return new PaddleOCR::PPOCR();
}

MOON_API MoonPageResult* MoonRunOcr(void* engineHandle, unsigned char* imgData, int width, int height, int stride, int channels) {
    if (!engineHandle || !imgData) return nullptr;
    PaddleOCR::PPOCR* engine = static_cast<PaddleOCR::PPOCR*>(engineHandle);

    // ==========================================
    // 1. 内存零拷贝接管 (Zero-Copy)
    // 直接用 cv::Mat 包装 C# 传来的指针，不发生任何内存申请和拷贝
    // ==========================================
    cv::Mat srcMat(height, width, (channels == 3) ? CV_8UC3 : CV_8UC1, imgData, stride);

    // ==========================================
    // 2. UI 截图专属优化：插值放大 + Padding
    // ==========================================
    cv::Mat processMat;

    // UI 字体太小，放大 2.5 倍能让 9pt 的宋体/微软雅黑瞬间变成清晰的大字，极大幅度提升检出率
    float scaleFactor = 2.5f;
    // 对于电脑屏幕渲染的 ClearType 字体，使用 INTER_CUBIC (双三次插值) 能完美保留平滑边缘
    cv::resize(srcMat, processMat, cv::Size(), scaleFactor, scaleFactor, cv::INTER_CUBIC);

    // 给控件边缘加 32 像素的 Padding，防止按钮上的字紧贴边缘被切掉
    int padSize = 32;
    cv::Mat paddedMat;
    cv::copyMakeBorder(processMat, paddedMat, padSize, padSize, padSize, padSize, cv::BORDER_CONSTANT,0);

    // 丢给引擎推理 (这里 push_back 会进行一次必要的浅拷贝或深拷贝，取决于后续引擎处理)
    std::vector<cv::Mat> img_list = { paddedMat };
    auto ocr_results = engine->ocr(img_list, true, true, false);

    MoonPageResult* pageResult = new MoonPageResult{ nullptr, 0 };
    if (!ocr_results.empty() && !ocr_results[0].empty()) {
        auto& res = ocr_results[0];
        int validCount = static_cast<int>(res.size());

        if (validCount > 0) {
            pageResult->count = validCount;
            pageResult->blocks = new MoonTextBlock[validCount];

            for (int i = 0; i < validCount; ++i) {
                auto& r = res[i];
                float conf = r.score * 100.0f;

                // ==========================================
                // 3. 坐标双重逆向还原 (去 Padding -> 缩放还原)
                // ==========================================
                int minX = r.box[0][0] - padSize;
                int minY = r.box[0][1] - padSize;
                int maxX = r.box[0][0] - padSize;
                int maxY = r.box[0][1] - padSize;

                for (int j = 1; j < 4; ++j) {
                    int currentX = r.box[j][0] - padSize;
                    int currentY = r.box[j][1] - padSize;

                    if (currentX < minX) minX = currentX;
                    if (currentX > maxX) maxX = currentX;
                    if (currentY < minY) minY = currentY;
                    if (currentY > maxY) maxY = currentY;
                }

                // 除以放大倍数，还原回 C# 传过来的原始小图坐标体系
                minX = static_cast<int>(minX / scaleFactor);
                minY = static_cast<int>(minY / scaleFactor);
                maxX = static_cast<int>(maxX / scaleFactor);
                maxY = static_cast<int>(maxY / scaleFactor);

                // 边界安全夹逼，防止浮点运算导致的越界
                minX = std::max(0, minX);
                minY = std::max(0, minY);
                maxX = std::min(width, maxX);
                maxY = std::min(height, maxY);

                pageResult->blocks[i].x = minX;
                pageResult->blocks[i].y = minY;
                pageResult->blocks[i].width = maxX - minX;
                pageResult->blocks[i].height = maxY - minY;
                pageResult->blocks[i].confidence = conf;

                size_t strLen = r.text.length() + 1;
                pageResult->blocks[i].text = new char[strLen];
                strcpy_s(pageResult->blocks[i].text, strLen, r.text.c_str());
            }
        }
    }
    return pageResult;
}

MOON_API void MoonFreeResult(MoonPageResult* result) {
    if (result) {
        if (result->blocks) {
            for (int i = 0; i < result->count; ++i) {
                if (result->blocks[i].text) delete[] result->blocks[i].text;
            }
            delete[] result->blocks;
        }
        delete result;
    }
}

MOON_API void MoonReleaseEngine(void* engineHandle) {
    if (engineHandle) delete static_cast<PaddleOCR::PPOCR*>(engineHandle);
}