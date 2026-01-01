# minizJNI

A tiny Java JNI wrapper around [miniz] that can:
- compress **a file → zip**
- decompress **zip → file**
- compress **a directory → zip (recursive)**
- decompress **zip → directory**

For information about miniz see github.com/richgel999/miniz

Windows-first (VS2019 + IntelliJ). x64 only for now.

---

## Requirements
- **Windows 10/11 x64**
- **JDK 17+** (x64)
- **Visual Studio 2019** (v142 toolset, Desktop C++ workload)
- No external deps; `miniz.c/.h` are vendored


## Build: native DLL (Visual Studio 2019)
1. Open `native/miniz_jni/miniz_jni.sln`.
2. **Configuration**: `Release`, **Platform**: `x64`.
3. Project Properties → C/C++ → Language → **/std:c++17**.
4. C/C++ → General → Additional Include Dirs:
   - `$(JAVA_HOME)\include`
   - `$(JAVA_HOME)\include\win32`
5. C/C++ → Code Generation → **/MD** (Multi-threaded DLL).
6. Build → **Build Solution** → produces `x64\Release\miniz_jni.dll`.

## Build/Run: Java (IntelliJ)
- `java\minizWrapper` is the IntelliJ module.
- **Run/Debug configuration** (Application or JUnit):  
  **VM options**:
-Djava.library.path=$MODULE_DIR$....\native\miniz_jni\x64\Release


- Optional JAR: **Build → Build Artifacts → JAR → Build**.

## Usage
```java
import com.miniz.Miniz;

public class Main {
  public static void main(String[] args) {
    // File → ZIP → File
    boolean c1 = Miniz.compressFile("C:\\temp\\in.bin",  "C:\\temp\\one.zip", 6);
    boolean d1 = Miniz.decompressFile("C:\\temp\\one.zip","C:\\temp\\out.bin");

    // Directory → ZIP → Directory (recursive)
    boolean c2 = Miniz.compressDirectory("C:\\temp\\inputDir", "C:\\temp\\dir.zip", 6);
    boolean d2 = Miniz.decompressDirectory("C:\\temp\\dir.zip", "C:\\temp\\unzipped");

    System.out.printf("file: %b/%b  dir: %b/%b%n", c1, d1, c2, d2);
  }
}


Implementation notes / limits
Format: ZIP. Directory zips store relative paths (forward slashes).

Decompression guards against path traversal; entries extract under the target dir.

Overwrite policy: outputs are overwritten if they exist.

Windows path encoding: ASCII/UTF-8 paths recommended (wide-path support can be added later).

Troubleshooting
UnsatisfiedLinkError / DLL not found
Ensure the run config has -Djava.library.path=... pointing to the folder with miniz_jni.dll.

“Can’t find dependent libraries”
Build DLL with /MD (Release), ensure JDK x64 ↔ DLL x64.

Tests can’t see DLL
Add the same VM option to Run → Edit Configurations → Templates → JUnit.

License
Project: choose one (e.g., MIT).

Bundled third-party: miniz is public domain / MIT-style. Include its license at native/miniz_jni/third_party/miniz/LICENSE and credit here.

Roadmap
Error codes → Java exceptions

Full Unicode / wide paths on Windows

Preserve empty directories explicitly

Configurable overwrite / include patterns