# Offline Dependencies

This repo uses a minimal CPM shim (FetchContent) that can use **local sources** when placed under `third_party/`.

If you are offline or network access is blocked, download these dependencies and place them as follows:

- `third_party/eigen` (Eigen 3.4.0)
- `third_party/nlohmann_json` (nlohmann/json 3.11.3)
- `third_party/fmt` (fmt 10.2.1)
- `third_party/CLI11` (CLI11 2.4.2)
- `third_party/Catch2` (Catch2 3.5.2)
- `third_party/spdlog` (spdlog 1.13.0)

Each folder should contain the dependency's top-level `CMakeLists.txt`.

Once populated, rerun:

```
cmake --preset dev-debug
cmake --build --preset dev-debug
ctest --preset dev-debug
```
