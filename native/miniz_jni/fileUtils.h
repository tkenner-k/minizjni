#ifndef FILEUTILS_H
#define FILEUTILS_H

#include <string>
#include "./third_party/miniz.h"  


// Compress srcPath → dstPath at compression level [0..10]
// Returns true on success.
bool compressFile(const std::string& srcPath, const std::string& dstPath, int level = MZ_DEFAULT_LEVEL);

// Decompress srcPath → dstPath
// Returns true on success.
bool decompressFile(const std::string& srcPath, const std::string& dstPath);

bool compressDirectory(const std::string& srcDir, const std::string& dstZip, int level = MZ_DEFAULT_LEVEL);

bool decompressDirectory(const std::string& srcZip, const std::string& dstDir);

#endif // FILEUTILS_H