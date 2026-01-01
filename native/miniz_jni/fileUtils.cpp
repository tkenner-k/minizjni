#include "fileUtils.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

//#include "miniz.h"  // make sure miniz.c is compiled into your target

namespace fs = std::filesystem;

namespace {
	bool file_exists_regular(const std::string& p) {
		std::error_code ec;
		return fs::exists(p, ec) && fs::is_regular_file(p, ec);
	}

	bool parent_dir_exists(const std::string& p) {
		std::error_code ec;
		fs::path parent = fs::path(p).parent_path();
		if (parent.empty()) return true;            // current directory
		return fs::exists(parent, ec) && fs::is_directory(parent, ec);
	}

	std::string basename_of(const std::string& p) {
		std::error_code ec;
		return fs::path(p).filename().string();
	}

	// Clamp miniz compression level into a sensible range.
	// Miniz accepts 0 (store) .. 10 (uber). 6 is the default.
	int clamp_level(int level) {
		if (level < 0) level = 0;
		if (level > 10) level = 10;
		return level;
	}

	bool dir_exists(const std::string& p) {
		std::error_code ec;
		return fs::exists(p, ec) && fs::is_directory(p, ec);
	}

	// Turn path under base into a ZIP entry name using forward slashes.
	// Example: base="C:\in", path="C:\in\sub\file.txt" → "sub/file.txt"
	std::string rel_zip_name(const fs::path& base, const fs::path& path) {
		std::error_code ec;
		fs::path rel = fs::relative(path, base, ec);
		if (ec) rel = path.filename();         // fallback
		return rel.generic_string();           // forward slashes
	}

	// Safely join dstRoot with an entry name from the ZIP, avoiding traversal.
	// Returns empty path if unsafe.
	fs::path safe_join(const fs::path& dstRoot, const char* zip_name) {
		std::string name(zip_name ? zip_name : "");
		// Strip drive letters and leading slashes/backslashes
		// Replace backslashes to forward slashes (ZIP convention)
		for (auto& ch : name) if (ch == '\\') ch = '/';
		// Remove Windows drive notation "C:" if present
		size_t colon = name.find(':');
		if (colon != std::string::npos) name = name.substr(colon + 1);
		while (!name.empty() && (name.front() == '/' || name.front() == '\\')) name.erase(name.begin());

		fs::path target = dstRoot / fs::path(name);
		std::error_code ec;
		auto normRoot = fs::weakly_canonical(dstRoot, ec);
		auto normTarget = fs::weakly_canonical(target, ec);
		// If canonicalization fails (dirs not created yet), at least normalize lexically:
		if (normRoot.empty())   normRoot = fs::path(dstRoot).lexically_normal();
		if (normTarget.empty()) normTarget = fs::path(target).lexically_normal();

		// Ensure target remains under root
		auto rootStr = normRoot.generic_string();
		auto targetStr = normTarget.generic_string();
		if (targetStr.size() < rootStr.size() ||
			targetStr.compare(0, rootStr.size(), rootStr) != 0 ||
			(targetStr.size() > rootStr.size() && targetStr[rootStr.size()] != '/')) {
			return fs::path(); // unsafe
		}
		return target;
	}
} // namespace

bool compressFile(const std::string& srcPath,
	const std::string& dstPath,
	int level)
{
	// Basic validation
	if (!file_exists_regular(srcPath)) {
		std::cerr << "[ourCompress] Source file does not exist or is not a regular file: "
			<< srcPath << "\n";
		return false;
	}
	if (!parent_dir_exists(dstPath)) {
		std::cerr << "[ourCompress] Destination parent directory does not exist: "
			<< fs::path(dstPath).parent_path().string() << "\n";
		return false;
	}

	level = clamp_level(level);

	mz_zip_archive zip;
	std::memset(&zip, 0, sizeof(zip));
	bool writer_inited = false;

	const std::string entry_name = basename_of(srcPath);

	// Initialize a new .zip file. This will overwrite an existing file.
	if (!mz_zip_writer_init_file(&zip, dstPath.c_str(), 0)) {
		std::cerr << "[ourCompress] mz_zip_writer_init_file failed for: " << dstPath << "\n";
		return false;
	}
	writer_inited = true;

	// Add a single file. The last parameter is "level_and_flags".
	// We pass just the compression level (miniz allows OR-ing flags too, if desired).
	if (!mz_zip_writer_add_file(&zip,
		entry_name.c_str(), // name inside the zip
		srcPath.c_str(),    // source file on disk
		nullptr, 0,         // no comment
		static_cast<mz_uint>(level))) {
		std::cerr << "[ourCompress] mz_zip_writer_add_file failed for: " << srcPath << "\n";
		mz_zip_writer_end(&zip);
		return false;
	}

	if (!mz_zip_writer_finalize_archive(&zip)) {
		std::cerr << "[ourCompress] mz_zip_writer_finalize_archive failed.\n";
		mz_zip_writer_end(&zip);
		return false;
	}

	// Always end the writer to free resources.
	if (writer_inited) {
		if (!mz_zip_writer_end(&zip)) {
			// Not fatal for the resulting file, but log it.
			std::cerr << "[ourCompress] mz_zip_writer_end reported an issue.\n";
		}
	}
	return true;
}

bool decompressFile(const std::string& srcPath,
	const std::string& dstPath)
{
	// Basic validation
	if (!file_exists_regular(srcPath)) {
		std::cerr << "[ourDecompress] Source zip does not exist or is not a regular file: "
			<< srcPath << "\n";
		return false;
	}
	if (!parent_dir_exists(dstPath)) {
		std::cerr << "[ourDecompress] Destination parent directory does not exist: "
			<< fs::path(dstPath).parent_path().string() << "\n";
		return false;
	}

	mz_zip_archive zip;
	std::memset(&zip, 0, sizeof(zip));

	if (!mz_zip_reader_init_file(&zip, srcPath.c_str(), 0)) {
		std::cerr << "[ourDecompress] mz_zip_reader_init_file failed for: " << srcPath << "\n";
		return false;
	}

	// Find the first non-directory entry
	mz_uint num_files = mz_zip_reader_get_num_files(&zip);
	mz_uint target_index = MZ_UINT32_MAX;

	for (mz_uint i = 0; i < num_files; ++i) {
		mz_zip_archive_file_stat st;
		if (!mz_zip_reader_file_stat(&zip, i, &st)) {
			continue;
		}
		if (!st.m_is_directory) {
			target_index = i;
			break;
		}
	}

	if (target_index == MZ_UINT32_MAX) {
		std::cerr << "[ourDecompress] No file entries found in archive: " << srcPath << "\n";
		mz_zip_reader_end(&zip);
		return false;
	}

	// Extract that entry *exactly* to dstPath (we ignore the stored path to avoid traversal issues).
	if (!mz_zip_reader_extract_to_file(&zip, target_index, dstPath.c_str(), 0)) {
		std::cerr << "[ourDecompress] mz_zip_reader_extract_to_file failed to: " << dstPath << "\n";
		mz_zip_reader_end(&zip);
		return false;
	}

	if (!mz_zip_reader_end(&zip)) {
		// Not fatal for the extracted file, but log it.
		std::cerr << "[ourDecompress] mz_zip_reader_end reported an issue.\n";
	}

	return true;
}

bool compressDirectory(const std::string& srcDir, const std::string& dstZip, int level)
{
	if (!dir_exists(srcDir)) {
		std::cerr << "[compressDirectory] Source is not a directory: " << srcDir << "\n";
		return false;
	}
	if (!parent_dir_exists(dstZip)) {
		std::cerr << "[compressDirectory] Destination parent does not exist: "
			<< fs::path(dstZip).parent_path().string() << "\n";
		return false;
	}

	level = clamp_level(level);

	mz_zip_archive zip{};
	if (!mz_zip_writer_init_file(&zip, dstZip.c_str(), 0)) {
		std::cerr << "[compressDirectory] mz_zip_writer_init_file failed: " << dstZip << "\n";
		return false;
	}
	bool ok = true;

	const fs::path base = fs::path(srcDir);

	std::error_code ec;
	for (fs::recursive_directory_iterator it(base, ec), end; it != end && ok; it.increment(ec)) {
		if (ec) { ok = false; break; }
		if (fs::is_directory(it->path(), ec)) {
			// We don't need to add explicit directory entries for MVP.
			continue;
		}
		if (!fs::is_regular_file(it->path(), ec)) {
			// Skip non-regular files (symlinks, devices, etc.)
			continue;
		}

		const std::string arc_name = rel_zip_name(base, it->path()); // "sub/file.txt"
		if (!mz_zip_writer_add_file(&zip,
			arc_name.c_str(),
			it->path().string().c_str(),
			nullptr, 0,
			static_cast<mz_uint>(level))) {
			std::cerr << "[compressDirectory] add_file failed: " << it->path().string() << "\n";
			ok = false;
			break;
		}
	}

	if (ok && !mz_zip_writer_finalize_archive(&zip)) {
		std::cerr << "[compressDirectory] finalize failed.\n";
		ok = false;
	}
	if (!mz_zip_writer_end(&zip)) {
		// not fatal if ok==true, but log
		if (ok) std::cerr << "[compressDirectory] writer_end reported an issue.\n";
	}
	return ok;
}

bool decompressDirectory(const std::string& srcZip,
	const std::string& dstDir)
{
	if (!file_exists_regular(srcZip)) {
		std::cerr << "[decompressDirectory] Source zip is not a regular file: " << srcZip << "\n";
		return false;
	}
	// Create the destination root if missing
	std::error_code ec;
	if (!dir_exists(dstDir)) {
		if (!fs::create_directories(dstDir, ec) && ec) {
			std::cerr << "[decompressDirectory] Cannot create destination dir: " << dstDir << "\n";
			return false;
		}
	}

	mz_zip_archive zip{};
	if (!mz_zip_reader_init_file(&zip, srcZip.c_str(), 0)) {
		std::cerr << "[decompressDirectory] reader_init_file failed: " << srcZip << "\n";
		return false;
	}

	const fs::path root(dstDir);
	mz_uint num = mz_zip_reader_get_num_files(&zip);
	bool ok = true;

	for (mz_uint i = 0; i < num && ok; ++i) {
		mz_zip_archive_file_stat st{};
		if (!mz_zip_reader_file_stat(&zip, i, &st)) {
			ok = false;
			break;
		}

		fs::path outPath = safe_join(root, st.m_filename);
		if (outPath.empty()) {
			std::cerr << "[decompressDirectory] Skipping unsafe path: " << st.m_filename << "\n";
			continue; // or set ok=false to be strict
		}

		if (st.m_is_directory) {
			fs::create_directories(outPath, ec); // ignore error; file entries may create parent dirs
			continue;
		}

		// Ensure parent directory exists
		fs::create_directories(outPath.parent_path(), ec);

		if (!mz_zip_reader_extract_to_file(&zip, i, outPath.string().c_str(), 0)) {
			std::cerr << "[decompressDirectory] extract_to_file failed: " << outPath.string() << "\n";
			ok = false;
			break;
		}
	}

	if (!mz_zip_reader_end(&zip)) {
		if (ok) std::cerr << "[decompressDirectory] reader_end reported an issue.\n";
	}
	return ok;
}

