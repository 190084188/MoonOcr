using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.Text;

namespace CsharpMoonOcrDemo
{
    public class TextBlock
    {
        public int X { get; set; }
        public int Y { get; set; }
        public int Width { get; set; }
        public int Height { get; set; }
        public float Confidence { get; set; }
        public string Text { get; set; }
    }

    public class MoonEngine : IDisposable
    {
        private const string DllName = "MoonOcr.dll";
        private IntPtr _engineHandle = IntPtr.Zero;

        // 与 C++ 严格对应的 1 字节对齐结构体
        [StructLayout(LayoutKind.Sequential, Pack = 1)]
        private struct NativeTextBlock
        {
            public int x, y, width, height;
            public float confidence;
            public IntPtr text; // C++ 传过来的 char* 字符串指针
        }

        [StructLayout(LayoutKind.Sequential, Pack = 1)]
        private struct NativePageResult
        {
            public IntPtr blocks; // C++ 传过来的结构体数组首地址
            public int count;
        }

        // --- 导入 C++ 导出函数 ---
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        private static extern IntPtr MoonInitEngine(string detModelDir, string clsModelDir, string recModelDir, string dictPath, bool enabel_mkldnn);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr MoonRunOcr(IntPtr engineHandle, IntPtr imgData, int width, int height, int stride, int channels);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern void MoonFreeResult(IntPtr result);

        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        private static extern void MoonReleaseEngine(IntPtr engineHandle);


        public MoonEngine(string detModelDir, string recModelDir, string dictPath, string clsModelDir ,bool enabel_mkldnn)
        {
            // 将路径原封不动地交给 C++
            _engineHandle = MoonInitEngine(detModelDir, clsModelDir, recModelDir, dictPath,enabel_mkldnn);
            if (_engineHandle == IntPtr.Zero)
                throw new Exception("OCR底层引擎初始化失败！请检查模型路径是否存在。");
        }

        /// <summary>
        /// 执行图像文字识别
        /// </summary>
        public List<TextBlock> Run(Bitmap bmp)
        {
            if (_engineHandle == IntPtr.Zero) throw new ObjectDisposedException("MoonEngine");

            List<TextBlock> resultList = new List<TextBlock>();

            // 锁定 C# Bitmap 的内存，获取首地址指针 (Scan0)
            Rectangle rect = new Rectangle(0, 0, bmp.Width, bmp.Height);
            BitmapData bmpData = bmp.LockBits(rect, ImageLockMode.ReadOnly, PixelFormat.Format24bppRgb);

            IntPtr nativeResultPtr = IntPtr.Zero;
            try
            {
                // 将图像指针丢给 C++ 引擎进行推理 (Format24bppRgb 为 3 通道)
                nativeResultPtr = MoonRunOcr(_engineHandle, bmpData.Scan0, bmp.Width, bmp.Height, bmpData.Stride, 3);

                if (nativeResultPtr != IntPtr.Zero)
                {
                    // 将返回的指针转换为 C# 结构体
                    var page = (NativePageResult)Marshal.PtrToStructure(nativeResultPtr, typeof(NativePageResult));
                    int structSize = Marshal.SizeOf(typeof(NativeTextBlock));

                    // 遍历 C++ 传回的数组
                    for (int i = 0; i < page.count; i++)
                    {
                        // 计算每个元素的内存偏移量
                        IntPtr blockPtr = new IntPtr(page.blocks.ToInt64() + i * structSize);
                        var block = (NativeTextBlock)Marshal.PtrToStructure(blockPtr, typeof(NativeTextBlock));

                        // 安全提取并转换 UTF-8 字符串
                        string textStr = "";
                        if (block.text != IntPtr.Zero)
                        {
                            int len = 0;
                            while (Marshal.ReadByte(block.text, len) != 0) len++; // 寻找 \0 结束符
                            byte[] buffer = new byte[len];
                            Marshal.Copy(block.text, buffer, 0, len);
                            textStr = Encoding.UTF8.GetString(buffer);
                        }

                        resultList.Add(new TextBlock
                        {
                            X = block.x,
                            Y = block.y,
                            Width = block.width,
                            Height = block.height,
                            Confidence = block.confidence,
                            Text = textStr
                        });
                    }
                }
            }
            finally
            {
                bmp.UnlockBits(bmpData);
                // 通知 C++ `new` 出来的内存，防止内存泄漏
                if (nativeResultPtr != IntPtr.Zero) MoonFreeResult(nativeResultPtr);
            }

            return resultList;
        }

        public void Dispose()
        {
            if (_engineHandle != IntPtr.Zero)
            {
                MoonReleaseEngine(_engineHandle);
                _engineHandle = IntPtr.Zero;
            }
        }
    }
}