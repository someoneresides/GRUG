# GRUG Chat desktop app

GRUG Chat is a Windows Qt Quick interface for talking to the local GRUG model. The window and the model backend are separate processes: the interface uses the installed Qt MinGW runtime, and `grug_service.exe` uses the existing MSVC/CUDA build.

## Run it

- Double-click `dist\GRUG Chat\GRUG Chat.exe`, or from PowerShell in the project folder run `.\tools\run-chat.cmd`.
- Keep the `models`, `config`, and `build-vs-cuda` folders with this project. The app uses the existing `models\foundation\Qwen3.5-0.8B-Q8_0.gguf` file and CUDA 13.5 installation; the model is not duplicated into `dist`.
- The first startup loads the model and can take a little while. The left status card changes to “ON YOUR DEVICE” when the backend is ready.
- “New chat” clears the current in-process conversation. Use “Save a memory” to explicitly keep a note in `data\grug-memory.sqlite3` for later conversations. Chats themselves are not saved.

The project currently uses a small 0.8B-parameter model, so open-ended answers will be less capable than a cloud assistant. Arithmetic and supported Boolean expressions use GRUG's deterministic evaluator.

## Build it again

Qt 6.12.x with Qt Quick and Qt Quick Controls, CMake, Ninja, and the Qt MinGW 15.1 toolchain are required for the interface. From the GRUG project folder, in PowerShell:

```powershell
$env:PATH = "C:\Qt\Tools\mingw1510_64\bin;C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\CMake_64\bin;$env:PATH"
cmake -S app\desktop -B build-qt -G Ninja `
  -DCMAKE_MAKE_PROGRAM="C:\Qt\Tools\Ninja\ninja.exe" `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/mingw_64" `
  -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw1510_64/bin/g++.exe"
cmake --build build-qt --parallel 2
```

After rebuilding, copy `build-qt\grug_chat.exe` to `dist\GRUG Chat\GRUG Chat.exe`, run `windeployqt --release --qmldir app\desktop` on it, and copy `build-vs-cuda\Release\grug_service.exe` beside it. The QML design is in `app\desktop\Main.qml`; `GRUG-Desktop.qmlproject` can be opened in Qt Design Studio or Qt Creator.

## Runtime contents

`dist\GRUG Chat` contains the app executable, its Qt runtime and QML modules, and the GRUG service. CUDA runtime libraries are resolved from the installed CUDA toolkit. The app expects the project model and configuration beside the `dist` folder. Qt's applicable license texts are included in the distribution folder.
