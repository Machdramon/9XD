# CLion desktop builds

Open the repository root in CLion and reload CMake presets. Use separate build trees on each computer. The generated CMake cache stores absolute paths.

## Windows

Use the Visual Studio x64 toolchain with Ninja. For a fresh clone copy CMakeUserPresets.example.json to CMakeUserPresets.json and adjust Qt, Python and Vulkan paths. Select windows-local or windows-release. Outputs are under %LOCALAPPDATA%/9XD/build. The optional Autodesk FBX SDK requires Windows x64 MSVC and WORKBENCH_FBX_SDK_ROOT.

## macOS

Install Xcode command line tools, Ninja, Qt 6.11.2 with qtimageformats, Python 3.10+ with embedding libraries, and a Vulkan SDK with glslc and MoltenVK. Select mac-native. The preset uses the host architecture and ~/Qt/6.11.2/macos. Override CMAKE_PREFIX_PATH and Python3_ROOT_DIR for other installations. VULKAN_SDK takes precedence over automatic discovery in ~/VulkanSDK. Build output goes to ~/Library/Caches/9XD/mac-native. Older local presets can still inherit base-macos.

Run cmake --preset mac-native and cmake --build --preset mac-native to build from Terminal. Run ctest --preset mac-native after building test targets.

## CI

Desktop builds compiles binary_workbench on Windows and macOS without the optional Autodesk SDK. Verify Vulkan rendering and script execution separately on a machine with a graphical session.
