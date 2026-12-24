Huffman Mini - C backend and C# Windows Forms
Visual Studio 2022 or later: install Desktop development with C++ and .NET desktop development, plus .NET 8 SDK.
1. Open Huffman.vcxproj, select x64 Debug, Build (Ctrl+Shift+B).
2. Open GUI/GUI.csproj in Visual Studio and press F5. Both executables are placed in build/.
3. Choose input file or folder and an existing output folder, then Compress or Decompress.
Use a different empty folder for decompression if the original still exists.
The backend preserves the original algorithm and 64 MiB limit. No Python required.
