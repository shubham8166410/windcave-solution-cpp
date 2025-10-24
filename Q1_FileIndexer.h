#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <filesystem>
#include <mutex>
#include <optional>
#include <chrono>

namespace indexing {

// Reasoning: we classify by extension because it is cheap and stable for the file types in scope.
// Unknown types are marked Skip so callers can ignore them cleanly.
enum class FileType { Skip = 0, Txt, Xml, Exe, Doc, Xls, Ppt };

struct FileRecord {
    // Reasoning: keep absolute path to avoid ambiguity when multiple roots contain same names.
    std::filesystem::path path;
    // 64‑bit size prevents overflow on large files.
    std::uintmax_t size = 0;
    FileType type = FileType::Skip;
    // Optional because not all filesystems expose timestamps.
    std::optional<std::chrono::system_clock::time_point> lastWriteTime;
};

// Reasoning: a map gives O(1) lookups and makes it easy to extend without changing code paths.
class ExtensionMap {
public:
    ExtensionMap();
    void set(std::string_view ext, FileType type);     // accepts ".ext" or "ext"
    FileType typeFor(const std::filesystem::path& p) const;
private:
    // Store lowercase keys with the leading dot to normalize inputs.
    std::unordered_map<std::string, FileType> map_;
};

class FileIndexer {
public:
    FileIndexer();
    void addRoot(std::filesystem::path root);          // multiple roots supported
    // Reasoning: buildIndex clears previous results to keep API side‑effects explicit.
    void buildIndex(bool parallel = false);
    void setRecursive(bool recursive) { recursive_ = recursive; }

    ExtensionMap& extensions() { return extMap_; }
    const std::vector<FileRecord>& allFiles() const { return files_; }
    // Reasoning: return a filtered copy so callers can iterate safely without holding locks.
    std::vector<FileRecord> filesOfType(FileType t) const;

private:
    void scanOneRoot(const std::filesystem::path& root);
    FileRecord makeRecord(const std::filesystem::directory_entry& de) const;

    std::vector<std::filesystem::path> roots_;
    bool recursive_ = true;
    ExtensionMap extMap_;
    std::vector<FileRecord> files_;
    // Mutex protects 'files_' when scanning in parallel.
    mutable std::mutex mtx_;
};

} // namespace indexing
