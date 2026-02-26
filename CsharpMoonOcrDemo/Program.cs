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
            string testImagePath = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "2.png");
            string detPath = Path.Combine(baseModelDir, "PP-OCRv4_mobile_det_infer");
            //string recPath = Path.Combine(baseModelDir, "PP-OCRv5_mobile_rec_infer"); // 混搭 v5 英文识别！
            string recPath = Path.Combine(baseModelDir, "en_PP-OCRv5_mobile_rec_infer"); // 英文识别！
            string dictPath = Path.Combine(baseModelDir, "en_dict.txt");
            string clsPath = ""; // 传空字符串，告诉 C++ 不要用分类器，省点内存
            Console.WriteLine("======================================");
            Console.WriteLine("    MoonOcr 工业视觉推理引擎测试");
            Console.WriteLine("======================================\n");

            try
            {
                Console.WriteLine($"[1/3] 正在加载 Paddle Inference 引擎与模型...");
                Console.WriteLine($"模型路径: \n \t {detPath} \n \t {recPath}");

                // 使用 using 确保引擎退出时安全释放 C++ 内存
                using (var engine = new MoonEngine(detPath, recPath, dictPath, clsPath, true))
                {
                    Console.WriteLine("\n[2/3] 引擎初始化成功！准备加载图像...");

                    if (!File.Exists(testImagePath))
                    {
                        Console.WriteLine($"\n[警告] 找不到测试图片：{testImagePath}");
                        Console.WriteLine("请在目录中放一张 test.png 供测试！");
                        goto End;
                    }

                    using (var bmp = new Bitmap(testImagePath))
                    {
                        Console.WriteLine($"图像加载成功：{bmp.Width} x {bmp.Height}。开始深度推理...\n");

                        // 核心调用！
                        var results = engine.Run(bmp);

                        Console.WriteLine($"[3/3] 推理完成！共检测到 {results.Count} 个文本块：\n");
                        Console.WriteLine("--------------------------------------------------");

                        foreach (var res in results)
                        {
                            Console.WriteLine($"区域: [{res.X,4}, {res.Y,4}, {res.Width,4}x{res.Height,-4}] | " +
                                              $"置信度: {res.Confidence,5:F1}% | " +
                                              $"文本: {res.Text}");
                        }
                        Console.WriteLine("--------------------------------------------------");
                    }
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine($"\n发生致命错误：{ex.Message}");
                Console.WriteLine(ex.StackTrace);
            }

        End:
            Console.WriteLine("\n按任意键退出测试...");
            Console.ReadKey();
        }
    }
}