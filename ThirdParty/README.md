# Third-party integrations

[Module ownership](../Docs/Engineering.md#module-boundaries) | [Build and run](../Docs/Engineering.md#build-and-run) | [Integration precedents](../Docs/References.md#integration-precedents)

Start with the dependency's `Dependency.cmake` for its pin, options and targets. Every library builds from unmodified
upstream sources. `Bindings/` holds the Sparkle-authored implementation and configuration files. The checked-in D3DX12
header lives under `D3DX12/Include` beside its license and origin record. DirectXMath comes from the Windows SDK.

A recipe lists only the upstream options that differ from their defaults. Admission accepts a source checkout only when
it is clean and at the pinned commit, and an archive only when its contents match the pinned download.

| Location                    | Ownership                                                     |
|-----------------------------|---------------------------------------------------------------|
| `ThirdParty/.source-cache/` | Shared ignored vendor sources and verified downloads          |
| `<build tree>/ThirdParty/`  | Per-tree dependency generation, objects, and linked libraries |
| `<product>/Binaries/`       | Runtime files staged by the executable that consumes them     |

Run [SyncThirdParty.bat](../SyncThirdParty.bat) before the first configure and when source pins change. Run it from a
shell with CMake, Git and Ninja available. Ninja schedules the recipes in parallel under the shared cache lock and
finishes independent recipes if one fails. Configure and build verify the prepared inputs. When updating an old
checkout, stop active builds before moving cached source checkouts and verified downloads from `build/_deps/` to
`ThirdParty/.source-cache/`, then regenerate the build files.

Assimp and zlib use revision-specific cache directories. Sync can acquire a new pin while preserving the previous
checkout for older build trees.

[Clean.bat](../Clean.bat) prompts for a scope, lists the existing targets and asks for confirmation. **All** combines Content, Native compilation artifacts and Third-party compilation artifacts. The default is the Rider variant. Pass `-Variant <name>` for another variant or `-Canonical` for the canonical build and standalone Launcher. Native clean covers published binaries and staged DLLs. Third-party clean clears dependency build products and invalidates their Ninja graphs. All scopes preserve authored content, the shared source cache, captures and user state.

Shared acquisition, admission and cache locking live in [CMake/Dependencies](../CMake/Dependencies).
The [RHI GPU crash tooling](../Engine/RHI/CMake/GpuCrash/) owns qualified diagnostic SDK inputs and product receipts.
Engine/tool `Private` folders own semantic adapters and runtime lifetime. Their `CMake` folders select backends and
installed SDKs and stage the payload they consume. The [ShaderCompiler](../Tools/Shaders/ShaderCompiler/CMakeLists.txt)
uses the staged DXC compiler for its DXIL and SPIR-V outputs.

The [glTF importer](../Tools/Import/SourceImporters/Private/Gltf/GltfImporter.cpp) owns cgltf's implementation and file
observation callback. The [Vulkan allocator](../Engine/RHI/Private/Vulkan/Memory/VulkanGpuMemoryAllocator.cpp) uses
VMA's
allocation-lifetime mappings and owns CPU range validation and cache synchronization.

| Consumer or capability                  | Dependency recipes                                                                                                                         |
|-----------------------------------------|--------------------------------------------------------------------------------------------------------------------------------------------|
| Core logging and JSON                   | [spdlog](spdlog/Dependency.cmake), [nlohmann/json](nlohmann_json/Dependency.cmake)                                                         |
| Host/tool command lines                 | [CLI11](cli11/Dependency.cmake)                                                                                                            |
| Task execution                          | [enkiTS](enkits/Dependency.cmake)                                                                                                          |
| Platform windows/input                  | [SDL3](sdl3/Dependency.cmake)                                                                                                              |
| Editor and runtime UI                   | [ImGui](imgui/Dependency.cmake), selected [graphics backends](imgui/Backends.cmake)                                                        |
| Source import                           | [cgltf](cgltf/Dependency.cmake), [Assimp](assimp/Dependency.cmake), [MikkTSpace](mikktspace/Dependency.cmake)                              |
| Texture processing and compression      | [DirectXTex](directxtex/Dependency.cmake), [stb](stb/Dependency.cmake), [TinyEXR](tinyexr/Dependency.cmake), [zlib](zlib/Dependency.cmake) |
| Animation runtime and offline builders  | [ozz-animation](ozz_animation/Dependency.cmake)                                                                                            |
| Shader tools                            | [SPIRV-Reflect](spirv-reflect/Dependency.cmake)                                                                                            |
| D3D12/Vulkan allocation and API helpers | [D3D12MA](d3d12ma/Dependency.cmake), [VMA](vma/Dependency.cmake), [D3DX12](D3DX12/Dependency.cmake)                                        |
| Renderer image providers                | [Streamline](nvidia-streamline/Dependency.cmake)                                                                                           |
| Native capture/markers                  | [WinPixEventRuntime](winpixeventruntime/Dependency.cmake)                                                                                  |

Update an integration through its recipe and actual consumers. Preserve its source identity, ABI, notices and runtime
closure; remove it with the last consumer. Bindings remain first-party maintenance wherever placed. Enforce a Sparkle
requirement that upstream does not cover in the consumer that depends on it. Pins stay in executable declarations rather
than a second version catalogue.
