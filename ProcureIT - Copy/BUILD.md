# Building ProcureIT

## Requirements
- CMake >= 3.14
- C++17 compiler: GCC >= 9, Clang >= 10, or MSVC >= 2019
- Internet connection (FetchContent downloads FTXUI on first build)
- Git (needed by FetchContent)

## Build (Linux / macOS / WSL)
```bash
cd ProcureIT
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j4
./ProcureIT
```

## Build (Windows — MinGW/MSYS2)
```bash
mkdir build && cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build . -j4
ProcureIT.exe
```

## Build (Windows — Visual Studio)
```cmd
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release
Release\ProcureIT.exe
```

## Demo Credentials
| Role       | Email                    | Password  |
|------------|--------------------------|-----------|
| Admin      | admin@procureit.gov      | Admin123  |
| Certified  | alice@procureit.gov      | Cert123   |
| Regular    | bob@procureit.gov        | User123   |

Demo data (3 tenders + 4 bids) is auto-created on first run.
Data files are stored in the working directory: `users.dat`, `tenders.dat`, `bids.dat`, `audit.log`
