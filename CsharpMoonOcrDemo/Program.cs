using System;
using System.Drawing;
using System.IO;

namespace CsharpMoonOcrDemo
{
    class Program
    {
        static void Main(string[] args)
        {
            // 确保你的执行目录下有 Models 文件夹
            string baseModelDir = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Models");
            string testImagePath = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "1221.png");

            // 检测模型路径（中英文通用）
            string detPath = Path.Combine(baseModelDir, "PP-OCRv4_mobile_det_infer");

            // 中文模型路径
            string chineseRecPath = Path.Combine(baseModelDir, "PP-OCRv5_mobile_rec_infer");
            string chineseDictPath = Path.Combine(baseModelDir, "ppocr_keys_v1.txt");

            // 英文模型路径
            string englishRecPath = Path.Combine(baseModelDir, "en_PP-OCRv5_mobile_rec_infer");
            string englishDictPath = Path.Combine(baseModelDir, "en_dict.txt");

            string clsPath = ""; // 传空字符串，告诉 C++ 不要用分类器，省点内存

            Console.WriteLine("======================================");
            Console.WriteLine("    MoonOcr 双引擎工业视觉推理测试");
            Console.WriteLine("======================================\n");

            try
            {
                Console.WriteLine("[1/3] 正在加载 Paddle Inference 引擎与模型...");
                Console.WriteLine($"检测模型路径: {detPath}");
                Console.WriteLine($"中文识别模型: {chineseRecPath}");
                Console.WriteLine($"英文识别模型: {englishRecPath}");

                // 初始化中文引擎
                Console.WriteLine("\n正在初始化中文 OCR 引擎...");
                using (var chineseEngine = new MoonEngine(detPath, chineseRecPath, chineseDictPath, clsPath, false))
                {
                    Console.WriteLine("中文引擎初始化成功！");

                    // 初始化英文引擎
                    Console.WriteLine("\n正在初始化英文 OCR 引擎...");
                    using (var englishEngine = new MoonEngine(detPath, englishRecPath, englishDictPath, clsPath, false))
                    {
                        Console.WriteLine("英文引擎初始化成功！");

                        // 进入循环检测模式
                        RunInteractiveMode(chineseEngine, englishEngine, testImagePath);
                    }
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine($"\n发生致命错误：{ex.Message}");
                Console.WriteLine(ex.StackTrace);
            }

            Console.WriteLine("\n按任意键退出测试...");
            Console.ReadKey();
        }

        /// <summary>
        /// 交互式检测模式
        /// </summary>
        static void RunInteractiveMode(MoonEngine chineseEngine, MoonEngine englishEngine, string defaultImagePath)
        {
            Console.WriteLine("\n======================================");
            Console.WriteLine("        交互式检测模式已启动");
            Console.WriteLine("======================================");

            while (true)
            {
                Console.WriteLine("\n请选择操作：");
                Console.WriteLine("1. 使用中文引擎检测");
                Console.WriteLine("2. 使用英文引擎检测");
                Console.WriteLine("3. 切换测试图片");
                Console.WriteLine("4. 退出程序");
                Console.Write("\n请输入选项 (1-4): ");

                string choice = Console.ReadLine();

                switch (choice)
                {
                    case "1":
                        PerformOcr(chineseEngine, "中文", defaultImagePath);
                        break;

                    case "2":
                        PerformOcr(englishEngine, "英文", defaultImagePath);
                        break;

                    case "3":
                        Console.Write("请输入新的图片路径: ");
                        string newPath = Console.ReadLine();
                        if (File.Exists(newPath))
                        {
                            defaultImagePath = newPath;
                            Console.WriteLine($"已切换到图片: {defaultImagePath}");
                        }
                        else
                        {
                            Console.WriteLine($"图片不存在: {newPath}");
                        }
                        break;

                    case "4":
                        Console.WriteLine("正在退出程序...");
                        return;

                    default:
                        Console.WriteLine("无效选项，请重新选择。");
                        break;
                }
            }
        }

        /// <summary>
        /// 执行 OCR 检测
        /// </summary>
        static void PerformOcr(MoonEngine engine, string language, string imagePath)
        {
            Console.WriteLine($"\n[开始 {language} OCR 检测]");

            if (!File.Exists(imagePath))
            {
                Console.WriteLine($"[警告] 找不到测试图片：{imagePath}");
                Console.WriteLine("请先设置有效的图片路径。");
                return;
            }

            try
            {
                using (var bmp = new Bitmap(imagePath))
                {
                    Console.WriteLine($"图像加载成功：{bmp.Width} x {bmp.Height}");
                    Console.WriteLine("开始深度推理...\n");

                    // 记录开始时间
                    var startTime = DateTime.Now;

                    // 核心调用！
                    var results = engine.Run(bmp);

                    // 计算耗时
                    var elapsedTime = DateTime.Now - startTime;

                    Console.WriteLine($"[推理完成] 耗时: {elapsedTime.TotalMilliseconds:F0}ms");
                    Console.WriteLine($"共检测到 {results.Count} 个文本块：\n");
                    Console.WriteLine("--------------------------------------------------");

                    if (results.Count == 0)
                    {
                        Console.WriteLine("未检测到任何文本。");
                    }
                    else
                    {
                        foreach (var res in results)
                        {
                            Console.WriteLine($"区域: [{res.X,4}, {res.Y,4}, {res.Width,4}x{res.Height,-4}] | " +
                                              $"置信度: {res.Confidence,5:F1}% | " +
                                              $"文本: {res.Text}");
                        }
                    }
                    Console.WriteLine("--------------------------------------------------");
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine($"[{language} OCR 检测失败] {ex.Message}");
            }
        }
    }
}
