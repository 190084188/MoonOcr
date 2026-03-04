#include "MoonOcr.h"
#include <windows.h>
#include <opencv2/opencv.hpp>
#include <algorithm>

// 引入 v3.4 (基于 PaddleX) 相关的头文件，替代旧版的 "paddleocr.h" 和 "utility.h"
#include "src/api/pipelines/ocr.h"
#include "src/pipelines/ocr/result.h"

// 添加错误日志输出函数
// #include <fstream>
// #include <iostream>
// #include <sstream>
// void LogError(const char* format, ...) {
//    char buffer[1024];
//    va_list args;
//    va_start(args, format);
//    vsprintf_s(buffer, sizeof(buffer), format, args);
//    va_end(args);
//
//    // 输出到控制台
//    std::cout << "[MoonOcr Error] " << buffer << std::endl;
//
//    // 也可以输出到文件
//    std::ofstream logFile("MoonOcr.log", std::ios::app);
//    if (logFile.is_open()) {
//        logFile << "[MoonOcr Error] " << buffer << std::endl;
//        logFile.close();
//    }
//}
//
//void LogInfo(const char* format, ...) {
//    char buffer[1024];
//    va_list args;
//    va_start(args, format);
//    vsprintf_s(buffer, sizeof(buffer), format, args);
//    va_end(args);
//
//    // 输出到控制台
//    std::cout << "[MoonOcr Info] " << buffer << std::endl;
//
//    // 也可以输出到文件
//    std::ofstream logFile("MoonOcr.log", std::ios::app);
//    if (logFile.is_open()) {
//        logFile << "[MoonOcr Info] " << buffer << std::endl;
//        logFile.close();
//    }
//}

std::string g_dllDirectory;

BOOL APIENTRY DllMain(HMODULE hModule,
    DWORD  ul_reason_for_call,
    LPVOID lpReserved) {
    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH: {
        // DLL加载时获取自身目录
        char dllPath[MAX_PATH];
        if (GetModuleFileNameA(hModule, dllPath, MAX_PATH) > 0) {
            std::string fullPath(dllPath);
            size_t pos = fullPath.find_last_of("\\/");
            if (pos != std::string::npos) {
                g_dllDirectory = fullPath.substr(0, pos);
            }
        }
        break;
    }
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

// 获取配置文件的函数
std::string GetDllPath() {
    if (g_dllDirectory.empty()) {
        return "";
    }
    return g_dllDirectory;
}


extern "C" {

    // 提取模型名字，PPOCR 3.4中为参数设置了默认值，会导致出现模型OCR
    std::string ExtractModelNameFallback(const char* path) {
        if (!path) return "";
        std::string p(path);
        while (!p.empty() && (p.back() == '/' || p.back() == '\\')) p.pop_back();
        size_t pos = p.find_last_of("/\\");
        if (pos != std::string::npos) p = p.substr(pos + 1);
        std::string suffix = "_infer";
        if (p.length() >= suffix.length() && p.compare(p.length() - suffix.length(), suffix.length(), suffix) == 0) {
            p = p.substr(0, p.length() - suffix.length());
        }
        return p;
    }

    std::string GetRealModelName(const char* modelDir) {
        if (!modelDir) return "";
        std::string dirStr(modelDir);

        // 拼接 inference.yml 路径 (兼容 Windows 和 Linux 路径分隔符)
        std::string yamlPath = dirStr + "/inference.yml";
        if (dirStr.back() == '\\' || dirStr.back() == '/') {
            yamlPath = dirStr + "inference.yml";
        }

        // 检查文件是否存在
        std::ifstream f(yamlPath.c_str());
        if (f.good()) {
            try {
                // 解析 YAML
                YAML::Node config = YAML::LoadFile(yamlPath);
                if (config["Global"] && config["Global"]["model_name"]) {
                    // 成功获取 yaml 中的 model_name
                    return config["Global"]["model_name"].as<std::string>();
                }
            }
            catch (const YAML::Exception& e) {
                // 如果 yaml 格式损坏，静默跳过，走保底方案
            }
        }

        // 如果文件不存在或解析失败，使用路径名保底
        return ExtractModelNameFallback(modelDir);
    }


    // 1. 动态初始化引擎，返回引擎内存句柄
    __declspec(dllexport) void* OCR_Init_Engine(const char* detDir, const char* recDir, const char* dictPath, bool enable_mkldnn = false) {
        return MoonInitEngine(detDir, "", recDir, dictPath, enable_mkldnn);
    }

    __declspec(dllexport) MoonPageResult* OCR_Detect_Engine(void* engineHandle, unsigned char* dataPtr, int img_h, int img_w) {
        if (!engineHandle || !dataPtr) return nullptr;
        int stride = img_w * 3;
        return MoonRunOcr(engineHandle, dataPtr, img_w, img_h, stride, 3);
    }

    // 3. 销毁指定的引擎
    __declspec(dllexport) void Destroy_OCR_Engine(void* engineHandle) {
        MoonReleaseEngine(engineHandle);
    }

    // 4. 释放推理结果内存
    __declspec(dllexport) void Free_OCR_Result(MoonPageResult* result) {
        MoonFreeResult(result);
    }

    // 初始化 (使用 v3.4 的 PaddleOCRParams,
    // 必须要有
    // text_detection_model_dir/
    // text_detection_model_name/
    // text_recognition_model_dir/
    // text_recognition_model_name/
    // textline_orientation_model_dir/
    // textline_orientation_model_name/
    // paddlex_config)
    MOON_API void* MoonInitEngine(const char* detModelDir, const char* clsModelDir, const char* recModelDir, const char* dictPath, bool enable_mkldnn) {
        PaddleOCRParams params;

        // 设置检测和识别模型路径
        if (detModelDir && strlen(detModelDir) > 0) {
            params.text_detection_model_dir = detModelDir;
            params.text_detection_model_name = GetRealModelName(detModelDir);
        }

        if (recModelDir && strlen(recModelDir) > 0) {
            params.text_recognition_model_dir = recModelDir;
            params.text_recognition_model_name = GetRealModelName(recModelDir);
        }

        // 显式关闭 3.4 版本默认开启的新产线模块
        params.use_doc_orientation_classify = false; // 关闭文档整页方向分类
        params.use_doc_unwarping = false;            // 关闭文档图像矫正（防弯曲透视）

        // 注意：v3.4 中字典通常是通过 inference.yml 自动加载的，不需要再手动指定 dictPath
        // 如果底层的 PaddleOCRParams 后续扩展了 dict 属性，你可以加在这里。

        // 设置方向分类器
        if (clsModelDir && strlen(clsModelDir) > 0) {
            params.textline_orientation_model_dir = clsModelDir;
            params.textline_orientation_model_name = GetRealModelName(clsModelDir);
            params.use_textline_orientation = true;
        }
        else {
            params.use_textline_orientation = false;
        }
        params.enable_mkldnn = enable_mkldnn;

        // 设置paddlex_config,PPOCR引擎的初始化必须加载padllex_config，即OCR.yaml文件，否则会报错

        params.paddlex_config = GetDllPath()+"\\configs\\OCR.yaml";
        // 返回全新的独立引擎指针
        return new PaddleOCR(params);
    }

    // 核心推理逻辑
    // 接收图像数据而不是图像指针，兼容跨语言的图像数据结构传递
    MOON_API MoonPageResult* MoonRunOcr(void* engineHandle, unsigned char* imgData, int width, int height, int stride, int channels) {
        if (!engineHandle || !imgData) return nullptr;
        PaddleOCR* engine = static_cast<PaddleOCR*>(engineHandle);

        // ==========================================
        // 1. 内存零拷贝接管 (Zero-Copy)
        // ==========================================
        cv::Mat srcMat(height, width, (channels == 3) ? CV_8UC3 : CV_8UC1, imgData, stride);

        // ==========================================
        // 2. UI 截图专属优化：插值放大 + Padding
        // ==========================================
        cv::Mat processMat;
        float scaleFactor = 2.5f;
        cv::resize(srcMat, processMat, cv::Size(), scaleFactor, scaleFactor, cv::INTER_CUBIC);

        int padSize = 32;
        cv::Mat paddedMat;
        cv::copyMakeBorder(processMat, paddedMat, padSize, padSize, padSize, padSize, cv::BORDER_CONSTANT, cv::Scalar(0));

        // ==========================================
        // 3. 执行推理
        // ==========================================
        /*
            【注意】: v3.4 默认的 Predict 只接受 std::string 图像路径参数。这里使用了一个重载的Predict(const cv::Mat& input) 的方法。
        */

        std::vector<cv::Mat> imgs = { paddedMat };
        auto results = engine->Predict(imgs);

        MoonPageResult* pageResult = new MoonPageResult{ nullptr, 0 };

        if (!results.empty() && results[0] != nullptr) {
            // v3.4 返回的是多态基类 BaseCVResult 的 unique_ptr
            // 将其转型为实际的 OCRResult 类
            OCRResult* ocr_res = dynamic_cast<OCRResult*>(results[0].get());

            if (ocr_res) {
                // 解析流水线结果
                // 【关键点】：若编译报错 pipeline_result_ is private，请修改 result.h 将其置为 public
                auto& res = ocr_res->pipeline_result_;
                int validCount = static_cast<int>(res.rec_texts.size());

                if (validCount > 0) {
                    pageResult->count = validCount;
                    pageResult->blocks = new MoonTextBlock[validCount];

                    for (int i = 0; i < validCount; ++i) {
                        float conf = res.rec_scores[i] * 100.0f;

                        // 取出识别包围盒 cv::Point2f 格式的多边形点位
                        auto& poly = res.rec_polys[i];

                        // ==========================================
                        // 坐标双重逆向还原 (去 Padding -> 缩放还原)
                        // ==========================================
                        float minX_f = poly[0].x - padSize;
                        float minY_f = poly[0].y - padSize;
                        float maxX_f = poly[0].x - padSize;
                        float maxY_f = poly[0].y - padSize;

                        for (int j = 1; j < 4; ++j) {
                            float currentX = poly[j].x - padSize;
                            float currentY = poly[j].y - padSize;
                            if (currentX < minX_f) minX_f = currentX;
                            if (currentX > maxX_f) maxX_f = currentX;
                            if (currentY < minY_f) minY_f = currentY;
                            if (currentY > maxY_f) maxY_f = currentY;
                        }

                        int minX = static_cast<int>(minX_f / scaleFactor);
                        int minY = static_cast<int>(minY_f / scaleFactor);
                        int maxX = static_cast<int>(maxX_f / scaleFactor);
                        int maxY = static_cast<int>(maxY_f / scaleFactor);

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

                        std::string text = res.rec_texts[i];
                        size_t strLen = text.length() + 1;
                        pageResult->blocks[i].text = new char[strLen];
                        strcpy_s(pageResult->blocks[i].text, strLen, text.c_str());
                    }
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
        if (engineHandle) {
            delete static_cast<PaddleOCR*>(engineHandle);
        }
    }

}