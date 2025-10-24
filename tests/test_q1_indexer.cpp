#include "../Q1_FileIndexer.h"
#include "TestRunner.h"
#include <filesystem>
#include <fstream>
using namespace indexing; namespace fs = std::filesystem;
static void writeFile(const fs::path& p, std::string_view data) { std::ofstream o(p, std::ios::binary); o << data; }

TEST_SUITE(Q1_Indexer_Basic) {
    fs::path tmp = fs::temp_directory_path() / "idx_basic_case";
    fs::remove_all(tmp); fs::create_directories(tmp / "sub");
    writeFile(tmp / "a.TXT", "hello"); writeFile(tmp / "b.xml", "<r/>"); writeFile(tmp / "c.exe", "MZ");
    writeFile(tmp / "d.unknown", "??"); writeFile(tmp / "sub" / "e.TxT", "hi");
    FileIndexer idx; idx.setRecursive(true); idx.addRoot(tmp); idx.buildIndex();
    auto all = idx.allFiles(); EXPECT_EQ((int)all.size(), 4);
    auto txt = idx.filesOfType(FileType::Txt); auto xml = idx.filesOfType(FileType::Xml); auto exe = idx.filesOfType(FileType::Exe);
    EXPECT_EQ((int)txt.size(), 2); EXPECT_EQ((int)xml.size(), 1); EXPECT_EQ((int)exe.size(), 1);
    fs::remove_all(tmp);
}

TEST_SUITE(Q1_Indexer_NonRecursive) {
    fs::path tmp = fs::temp_directory_path() / "idx_nonrec_case";
    fs::remove_all(tmp); fs::create_directories(tmp / "sub");
    writeFile(tmp / "a.txt", "x"); writeFile(tmp / "sub" / "b.txt", "y");
    FileIndexer idx; idx.setRecursive(false); idx.addRoot(tmp); idx.buildIndex();
    auto txt = idx.filesOfType(FileType::Txt); EXPECT_EQ((int)txt.size(), 1);
    fs::remove_all(tmp);
}

TEST_SUITE(Q1_Indexer_ExtendTypes) {
    fs::path tmp = fs::temp_directory_path() / "idx_ext_case";
    fs::remove_all(tmp); fs::create_directories(tmp);
    writeFile(tmp / "readme.md", "# md");
    FileIndexer idx; idx.extensions().set(".md", FileType::Txt); idx.addRoot(tmp); idx.buildIndex();
    auto txt = idx.filesOfType(FileType::Txt); EXPECT_EQ((int)txt.size(), 1);
    fs::remove_all(tmp);
}
