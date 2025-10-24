# Q1 – Legacy Indexer Review (concise)

## Main problems
- **Platform-only & dated APIs**: `_findfirst/_findnext`, `_splitpath`, backslashes. Not portable and awkward with non‑ASCII paths.
- **Globals & ownership**: global arrays and indices; no bounds checks; leaks for `FileDef*` and the pointer array.
- **Unsafe strings**: `strcpy/strcat` into fixed buffers; risk of overflow; extension checks are case‑sensitive.
- **Path model**: DOS-style drive/path/name/ext split; loses info and breaks on modern paths.
- **Iteration API**: odd int* “handle”, unclear lifetime; not thread‑safe.
- **Logic gaps**: only top directory (no recursion), includes directories, fixed 1024 slots, ignores `.TXT`, `.Xml`, etc.
- **Error handling**: little/no checks for permissions, IO, or invalid dirs.
- **Test code issues**: string literals like `"C:\test directory"` with escapes.

## What the rewrite fixes
- Uses C++20 `<filesystem>` (portable), `std::string`, and 64‑bit sizes.
- No globals; RAII + mutex for safe parallel scan.
- Case‑insensitive extension map; easy to add types.
- Optional recursion; skips non‑regular files; sorted, deterministic results.
- Clear data model: `FileRecord` with `path`, `size`, and optional `lastWriteTime`.
