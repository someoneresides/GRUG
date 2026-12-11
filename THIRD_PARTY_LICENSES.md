# Third-party licenses

On Windows, memory storage links to Windows SDK SQLite (`winsqlite3`/`winsqlite3.dll`); Linux uses a system SQLite development package. No SQLite code is copied here. Local inference uses the llama.cpp project, MIT licensed, pinned to commit `1579b02545274244eb159d204218d8dfab37baf0`. The selected Qwen3.5-0.8B model weights are a separate third-party artifact under Apache-2.0; see [MODEL_SELECTION.md](MODEL_SELECTION.md). We do not claim ownership of its weights.

The Windows desktop build in `dist\GRUG Chat` dynamically links Qt 6.12 libraries and includes Qt Quick and Qt Quick Controls runtime modules produced by `windeployqt`. Qt is available under LGPLv3, GPLv3, or commercial terms; the applicable notices and license texts are included in the distribution folder. See the [Qt licensing page](https://doc.qt.io/qt-6/licensing.html). The GUI source is QML/C++ under `app\desktop`. CUDA is installed separately and is not copied into the app folder.
