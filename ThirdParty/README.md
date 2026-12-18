# Third-party integrations

[Module ownership](../Docs/Engineering.md#module-boundaries) | [Build and delivery](../Docs/Engineering.md#build-and-delivery) | [Integration precedents](../Docs/References.md#integration-precedents)

Start with the dependency's `Dependency.cmake` for its pin, required inputs, options, and targets. Optional `Bindings/` holds Sparkle-authored adapters, and `Patches/` holds maintained upstream corrections. The checked-in D3DX12 header lives under `D3DX12/Include` beside its license and origin record.

| Location | Ownership |
| --- | --- |
| `ThirdParty/.source-cache/` | Shared ignored vendor sources and verified downloads |
| `<build tree>/ThirdParty/` | Per-tree dependency generation, patched sources, objects, and linked libraries |
| `<product>/Binaries/` | Runtime files staged by the executable that consumes them |

Run [SyncThirdParty.bat](../SyncThirdParty.bat) to acquire or verify all pinned source recipes. Run it from a shell with CMake, Git and Ninja available. Ninja schedules the recipes in parallel under the shared cache lock and finishes independent recipes if one fails. When updating an old checkout, stop active builds before moving cached source checkouts and verified downloads from `build/_deps/` to `ThirdParty/.source-cache/`, then regenerate the build files.

[Clean.bat](../Clean.bat) prompts for a scope, lists the existing targets and asks for confirmation. **All** combines Content, Native compilation artifacts and Third-party compilation artifacts. The default is the Rider variant. Pass `-Variant <name>` for another variant or `-Canonical` for the canonical build and standalone Launcher. Native clean covers published binaries and staged DLLs. Third-party clean clears dependency build products and invalidates their Ninja graphs. All scopes preserve authored content, the shared source cache, captures and user state.

Shared acquisition, admission and cache locking live in [CMake/Dependencies](../CMake/Dependencies); qualified GPU-crash SDK inputs belong to [Diagnostics](../CMake/Diagnostics/GpuCrashInputs.cmake). Engine/tool `Private` folders own semantic adapters and runtime lifetime; their `CMake` folders select backends/installed SDKs and stage the payload they consume. Qt/MSVC delivery and installed capture/compiler SDKs retain those owners. Slang's [patches](slang/Patches) support the installed SDK selected by [ShaderCompiler](../Tools/Shaders/ShaderCompiler/CMake/ShaderCompilerSdks.cmake); they do not introduce a second acquisition path.

| Consumer or capability | Dependency recipes |
| --- | --- |
| Core logging, JSON, processes and math | [spdlog](spdlog/Dependency.cmake), [nlohmann/json](nlohmann_json/Dependency.cmake), [Boost.Process](boost-process/Dependency.cmake), [DirectXMath](directxmath/Dependency.cmake) |
| Host/tool command lines | [CLI11](cli11/Dependency.cmake) |
| Task execution | [enkiTS target composition](enkits/Dependency.cmake), [qualified source materialization/admission](enkits/RuntimeSource.cmake) |
| Platform windows/input | [SDL3](sdl3/Dependency.cmake) |
| Editor and runtime UI | [ImGui](imgui/Dependency.cmake), selected [graphics backends](imgui/Backends.cmake), [Font Awesome](editor-icons/Dependency.cmake) |
| Source import | [cgltf](cgltf/Dependency.cmake), [Assimp](assimp/Dependency.cmake), [MikkTSpace](mikktspace/Dependency.cmake) |
| Texture processing and compression | [DirectXTex](directxtex/Dependency.cmake), [stb](stb/Dependency.cmake), [TinyEXR](tinyexr/Dependency.cmake), [zlib](zlib/Dependency.cmake) |
| Animation runtime and offline builders | [ozz-animation](ozz_animation/Dependency.cmake) |
| Shader tools | [ShaderMake](shadermake/Dependency.cmake), [SPIRV-Reflect](spirv-reflect/Dependency.cmake) |
| D3D12/Vulkan allocation and API helpers | [D3D12MA](d3d12ma/Dependency.cmake), [VMA](vma/Dependency.cmake), [D3DX12](D3DX12/Dependency.cmake) |
| Renderer image providers | [Streamline](nvidia-streamline/Dependency.cmake) |
| Native capture/markers | [WinPixEventRuntime](winpixeventruntime/Dependency.cmake) |

Update an integration through its recipe and actual consumers. Preserve its source/patch identity, ABI, notices and runtime closure; remove it with the last consumer. Bindings and patches remain first-party maintenance wherever placed. Pins stay in executable declarations rather than a second version catalogue.
