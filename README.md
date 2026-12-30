# RLUPKTool

A plugin for [RLMM Toolkit](https://github.com/RocketLeagueMapmaking/RLMM-Toolkit) that decrypts and
decompresses Rocket League's `.upk` files. It is a C++ version of [Martinn's RLUPKT](https://github.com/Martinii89/RLUPKT).

## Use

1. Choose Rocket League's `TAGame\CookedPCConsole` folder, and check the packages that you need.
   The buttons show only the packages of a category, such as maps or wheels. Several can be on.
2. Enter an AES-256 key, or load RLUPKT's `keys.txt`. The plugin does not come with a key. It
   remembers yours on this PC, unencrypted.
3. Choose an output folder, and press Decrypt. The packages get about three times as large, so look
   at the estimated output size first.

`Example.upk` becomes `Example_decrypted.upk`, which replaces an older one. The toolkit's log
(**File > View Log**) has the packages that failed, and why.

## Code

- `core` has everything about packages. It does not use Qt, so other tools can use it as well:

  ```cmake
  add_subdirectory(core)
  target_link_libraries(MyTool PRIVATE RLUPKCore)
  ```

  ```cpp
  #include "UpkPackage.hpp"

  rlupk::decryptFile("Example.upk", "Example_decrypted.upk", { key });
  ```

- `src/Decryptor.cpp` decrypts several packages in the background, with signals for the progress. It uses
  Qt, but no widgets.
- `src/RLUPKToolWidget.cpp` is the tab.
- `src/PackageCategories.cpp` has the names that belong to each category, and its icon.
- `include/PluginManifest.hpp` has the plugin's name, author and so on. The build takes the version from the
  release's tag.
- `src/RLUPKTool.cpp` is what the toolkit loads.

Do not change `RLMMInterface.hpp`. It has to match the one in RLMM Toolkit.

## Build

With Docker in Windows containers mode, in PowerShell:

```powershell
# Once, or when the Dockerfile changes (downloads several GB)
docker build -t rlmm-plugin-build -m 4g docker

# Every build
docker run --rm -m 4g -v "${PWD}:C:\src" rlmm-plugin-build
```

Copy the DLL from `dist` to a `plugins` folder next to `RLMMToolkit.exe`, and start the toolkit.

Without Docker, you need CMake 4.2, Visual Studio 2026's C++ tools and Qt. Set `CMAKE_PREFIX_PATH`
to your Qt folder, such as `C:\Qt\6.10.2\msvc2022_64`, and run:

```powershell
cmake -B build
cmake --build build --config Release
cmake --install build --config Release --prefix dist
```

Qt refuses to load a plugin that was built with a newer minor version than the toolkit, which uses
6.10. It also refuses a debug plugin in a release toolkit.

## Release

Push a tag such as `1.0.0`. GitHub Actions builds the plugin and attaches a zip to a new release.
