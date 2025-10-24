# Windcave C++ Test – Solutions (Makefile-first)

This project uses a simple **Makefile** so you don’t have to remember long compiler commands.
Works out-of-the-box on macOS and most Linux environments with `clang++` or `g++` installed.

## Quick start
```bash
# list targets
make help

# build and run unit tests
make tests
./run_tests

# build demos
make demos
./q2_demo
./q3_demo

# build everything (tests + demos)
make all

# clean outputs
make clean
```

### Notes
- macOS: Xcode command-line tools provide `clang++` (`xcode-select --install`).
- Linux: install `build-essential` or your distro’s C++ toolchain.
- Windows: run Make via MSYS2/MinGW or WSL. (Or use the raw commands if preferred.)

## Q1 review
See **Q1_OldIndexerReview.md** for the short review required by the question.

---

**Note:** Added reasoning comments in the C++ sources as mentioned in the doc.
