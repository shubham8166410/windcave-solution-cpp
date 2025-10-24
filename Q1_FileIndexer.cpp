#include "Q1_FileIndexer.h"
#include <algorithm>
#include <cctype>
#include <future>

namespace indexing {

// Reasoning: normalize once to keep the rest of the code case‑agnostic.
static std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

ExtensionMap::ExtensionMap() {
    // Defaults cover the types called out in the task. Callers can extend at runtime.
    set(".txt", FileType::Txt);
    set(".xml", FileType::Xml);
    set(".exe", FileType::Exe);
    set(".doc", FileType::Doc);
    set(".xls", FileType::Xls);
    set(".ppt", FileType::Ppt);
}

void ExtensionMap::set(std::string_view ext, FileType type) {
    std::string k(ext);
    if (!k.empty() && k.front() != '.') k.insert(k.begin(), '.'); // Accept "txt" or ".txt"
    map_[toLower(k)] = type;
}

FileType ExtensionMap::typeFor(const std::filesystem::path& p) const {
    std::string ext = p.has_extension() ? p.extension().string() : std::string();
    if (ext.empty()) return FileType::Skip;                 // Reasoning: no ext → treat as unknown
    auto it = map_.find(toLower(ext));
    return it == map_.end() ? FileType::Skip : it->second;  // Unknown → Skip
}

FileIndexer::FileIndexer() = default;

void FileIndexer::addRoot(std::filesystem::path root) {
    roots_.push_back(std::move(root));
}

void FileIndexer::buildIndex(bool parallel) {
    // Reasoning: clear previous results to keep this call idempotent.
    {
        std::scoped_lock lk(mtx_);
        files_.clear();
    }

    if (!parallel || roots_.size() <= 1) {
        for (const auto& r : roots_) scanOneRoot(r);
    } else {
        // Reasoning: coarse parallelism across roots minimizes lock contention.
        std::vector<std::future<void>> futs;
        futs.reserve(roots_.size());
        for (const auto& r : roots_) {
            futs.push_back(std::async(std::launch::async, [this, &r] { scanOneRoot(r); }));
        }
        for (auto& f : futs) f.get();
    }

    // Sort for deterministic iteration order.
    std::scoped_lock lk(mtx_);
    std::sort(files_.begin(), files_.end(),
              [](const FileRecord& a, const FileRecord& b) { return a.path < b.path; });
}

void FileIndexer::scanOneRoot(const std::filesystem::path& root) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::exists(root, ec)) return; // Reasoning: skip missing roots quietly (non‑fatal).

    auto handleFile = [&](const fs::directory_entry& de) {
        if (!de.is_regular_file()) return; // Reasoning: ignore dirs/symlinks to avoid surprises.
        FileRecord rec = makeRecord(de);
        if (rec.type == FileType::Skip) return; // Reasoning: only keep types we care about.
        std::scoped_lock lk(mtx_);
        files_.push_back(std::move(rec));
    };

    if (recursive_) {
        for (fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
             it != end; it.increment(ec)) {
            if (!ec) handleFile(*it);
        }
    } else {
        for (fs::directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
             it != end; it.increment(ec)) {
            if (!ec) handleFile(*it);
        }
    }
}

FileRecord FileIndexer::makeRecord(const std::filesystem::directory_entry& de) const {
    FileRecord fr;
    fr.path = std::filesystem::absolute(de.path()); // Reasoning: unify paths for stable comparisons.
    std::error_code ec;
    fr.size = de.file_size(ec);                     // Reasoning: use non‑throwing APIs to keep scan robust.
    if (ec) fr.size = 0;

    auto ftime = de.last_write_time(ec);
    if (!ec) {
        using namespace std::chrono;
        auto sctp = time_point_cast<system_clock::duration>(
            ftime - decltype(ftime)::clock::now() + system_clock::now()
        );
        fr.lastWriteTime = sctp;
    }
    fr.type = extMap_.typeFor(fr.path);
    return fr;
}

std::vector<FileRecord> FileIndexer::filesOfType(FileType t) const {
    std::scoped_lock lk(mtx_);
    std::vector<FileRecord> out;
    out.reserve(files_.size());
    for (const auto& f : files_) {
        if (f.type == t) out.push_back(f);
    }
    return out;
}

}
