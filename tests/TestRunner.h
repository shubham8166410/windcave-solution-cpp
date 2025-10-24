#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <functional>

namespace mini {
struct Result { int passed = 0; int failed = 0; };
inline Result& result() { static Result r; return r; }
inline void report() { std::cout << "\n==== Test Summary ====\nPassed: " << result().passed << "\nFailed: " << result().failed << "\n"; if (result().failed) std::exit(1); }
inline void expect(bool cond, const char* expr, const char* file, int line){ if (cond) ++result().passed; else { ++result().failed; std::cerr << "[FAIL] " << file << ":" << line << " Expect(" << expr << ")\n"; }}
template <class A, class B> inline void expect_eq(const A& a, const B& b, const char* ea, const char* eb, const char* file, int line){ if (a==b) ++result().passed; else { ++result().failed; std::cerr << "[FAIL] " << file << ":" << line << " ExpectEq(" << ea << ", " << eb << ") got: " << a << " vs " << b << "\n"; }}
#define EXPECT_TRUE(x) ::mini::expect((x), #x, __FILE__, __LINE__)
#define EXPECT_FALSE(x) ::mini::expect(!(x), "!(" #x ")", __FILE__, __LINE__)
#define EXPECT_EQ(a,b) ::mini::expect_eq((a),(b), #a, #b, __FILE__, __LINE__)
struct Suite { std::string name; std::function<void()> fn; };
inline std::vector<Suite>& registry(){ static std::vector<Suite> r; return r; }
struct Register { Register(const char* n, std::function<void()> f){ registry().push_back(Suite{n,std::move(f)}); } };
#define TEST_SUITE(name) static void name(); static ::mini::Register reg_##name(#name, &name); static void name()
inline int runAll(){ for(auto& s: registry()){ std::cout << "== " << s.name << " ==\n"; try{ s.fn(); } catch(const std::exception& e){ std::cerr << "[EXCEPTION] " << s.name << ": " << e.what() << "\n"; ++result().failed; }} report(); return 0; }
} // namespace mini
