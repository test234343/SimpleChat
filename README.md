# Chat Application

A C++ chat application with a Qt client and a Boost.Beast WebSocket server.

## Prerequisites

- **C++ Compiler**: C++17 compatible (MSVC, GCC, Clang)
- **CMake**: Version 3.16 or higher
- **Qt6**: Core, Widgets, Network modules
- **vcpkg**: For managing dependencies (Boost, SQLite3, nlohmann-json)

## Dependencies

The project uses `vcpkg.json` to manage dependencies:
- `boost-system`
- `boost-thread`
- `boost-asio`
- `boost-beast`
- `nlohmann-json`
- `sqlite3`
- `qtbase`

## Build Instructions

### Using VS Code or CLion (Recommended)

1. Open the project folder in your IDE.
2. Ensure `vcpkg` is configured with your CMake toolchain.
   - Typically, add `-DCMAKE_TOOLCHAIN_FILE=[path/to/vcpkg]/scripts/buildsystems/vcpkg.cmake` to your CMake options.
3. Configure and Build the project.

### Command Line

1. Create a build directory:
   ```bash
   mkdir build
   cd build
   ```

2. Configure with CMake (replace path to vcpkg toolchain):
   ```bash
   cmake .. -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
   ```

3. Build:
   ```bash
   cmake --build .
   ```

## Running the Application

### Quick Start (Windows)

1. **Initialize Database** (только при первом запуске):
   ```powershell
   cd cmake-build-debug\bin
   .\init_db.exe
   ```

2. **Start Server** (в отдельном терминале):
   ```powershell
   cd cmake-build-debug\bin
   .\chat_server.exe
   ```
   Сервер будет слушать на `localhost:8080`

3. **Start Client** (в новом терминале):
   ```powershell
   cd cmake-build-debug\bin
   .\chat_client_qt.exe
   ```

4. **Login** с тестовыми данными:
   - Username: `alice`
   - Password: `alice_password123`
   
   (Также доступны: `bob`/`bob_password123`, `charlie`/`charlie_password123`)

### Quick Start (Linux/Mac)

1. **Initialize Database**:
   ```bash
   cd cmake-build-debug/bin
   ./init_db
   ```

2. **Start Server**:
   ```bash
   cd cmake-build-debug/bin
   ./chat_server
   ```

3. **Start Client**:
   ```bash
   cd cmake-build-debug/bin
   ./chat_client_qt
   ```

**📖 Подробная инструкция:** См. файл `ИНСТРУКЦИЯ_ПО_ЗАПУСКУ.md`

## Project Structure

- `src/`: Source code (.cpp)
- `include/`: Header files (.h)
- `ui/`: Qt Designer forms (.ui)
- `scripts/`: Utility scripts (database init)
- `data/`: Database storage (created at runtime)
