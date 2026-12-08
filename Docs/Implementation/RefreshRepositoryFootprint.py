#!/usr/bin/env python3
"""Refresh the source inventory embedded in RepositoryFootprint.html."""

import argparse
import hashlib
import json
import re
import subprocess
from collections import defaultdict
from pathlib import Path, PurePosixPath


ROOT = Path(__file__).resolve().parents[2]
REPORT = Path(__file__).with_name("RepositoryFootprint.html")
INVENTORY_BLOCK = re.compile(r'(<script id="inventory" type="application/json">).*?(</script>)', re.S)

MODULES = {
    "Engine/Assets/Shaders": ("Graphics", "Shader assets"),
    "Engine/Assets": ("Showcase and content", "Engine content"),
    "Engine/RHI": ("Graphics", "RHI"),
    "Engine/Renderer": ("Graphics", "Renderer"),
    "Engine/GameFramework": ("World and hosts", "GameFramework"),
    "Engine/Application": ("World and hosts", "Application"),
    "Engine/Editor": ("Editor and Launcher", "Editor"),
    "Engine/Platform": ("Foundations", "Platform"),
    "Engine/Core": ("Foundations", "Core"),
    "Engine": ("Build and delivery", "Engine composition"),
    "Tools/Launcher/SparkleLauncher": ("Editor and Launcher", "Launcher"),
    "Tools/Launcher": ("Build and delivery", "Launcher composition"),
    "Tools/Cooking/AssetCooker": ("Content and shader tools", "AssetCooker"),
    "Tools/Cooking/SceneCooker": ("Content and shader tools", "SceneCooker"),
    "Tools/Cooking/MeshCooker": ("Content and shader tools", "MeshCooker"),
    "Tools/Cooking/MaterialCooker": ("Content and shader tools", "MaterialCooker"),
    "Tools/Cooking/TextureCooker": ("Content and shader tools", "TextureCooker"),
    "Tools/Cooking/CookTaskRange": ("Content and shader tools", "CookTaskRange"),
    "Tools/Import/SourceImporters": ("Content and shader tools", "SourceImporters"),
    "Tools/Shaders/ShaderCompiler": ("Content and shader tools", "ShaderCompiler"),
    "Tools/Support/ToolSupport": ("Foundations", "ToolSupport"),
    "Tools": ("Build and delivery", "Host-tool composition"),
    "Projects/Showcase": ("Showcase and content", "Showcase"),
    "CMake": ("Build and delivery", "CMake infrastructure"),
    "Config": ("Build and delivery", "Runtime defaults"),
    ".github": ("Build and delivery", "GitHub workflows and templates"),
    "ThirdParty": ("Third-party integrations", "Dependencies"),
    "Docs/Implementation": ("Documentation", "Implementation and delivery"),
    "Docs/Studies": ("Documentation", "Portfolio studies"),
    "Docs": ("Documentation", "Goals, roadmaps and engineering"),
}

# Relate contracts and implementation by responsibility while retaining the
# original file path. Folder rules are relative to the owning module.
SYSTEM_NAMES = {
    "CMake": "Build and deployment",
    "Dependencies": "Dependency acquisition",
    "Artifacts": "Build and product artifacts",
    "Packaging": "Release packaging",
    "CodeStyle": "Style and architecture checks",
    "PortfolioReduction": "Portfolio reduction",
    "Api": "Programmatic entry points",
    "Cli": "Command-line interface",
    "Cooked": "Cooked asset format contracts",
    "Patches": "Maintained upstream patches",
    "BRDF": "BRDF and surface scattering",
    "GBuffer": "G-buffer and motion vectors",
    "RayTracing": "Ray tracing",
    "PostProcessing": "Post-processing",
    "Compute": "Compute clears",
    "Visualization": "Debug visualization",
    "ReferencePathTracer": "Reference Path Tracer",
    "Restir": "ReSTIR lighting",
    "Gltf": "glTF",
    "Fbx": "FBX",
    "SpirV": "SPIR-V",
    "Dxil": "DXIL",
    "GpuCrash": "GPU crash diagnostics",
    "ExternalCapture": "External GPU capture",
    "GpuScene": "GPU scene",
    "ImGui": "Dear ImGui",
    "UI": "UI",
    "IO": "I/O",
    "ECS": "ECS",
    "NvidiaDlss": "NVIDIA DLSS Super Resolution",
    "NvidiaDlssRayReconstruction": "NVIDIA DLSS Ray Reconstruction",
    "Streamline": "NVIDIA Streamline",
    "SwapChain": "Swapchain and presentation",
    "D3D12": "D3D12",
    "Vulkan": "Vulkan",
    "Toolchains": "Toolchain and SDK discovery",
}

SYSTEMS = {
    "Renderer": {
        "Frame": "Frame pipeline",
        "Concurrency": "Render thread and frame handoff",
        "Concurrency/Control": "Render-thread commands",
        "Concurrency/Coordinator": "Render coordinator",
        "Concurrency/FrameQueue": "Frame queue and backpressure",
        "FrameGraph": "Frame graph",
        "FrameGraph/Builder": "Pass and resource declaration",
        "FrameGraph/Compiler": "Dependency, barrier and queue planning",
        "FrameGraph/Execution": "Recording and submission",
        "FrameGraph/Resources": "Transient, imported and history resources",
        "Pipeline": "Pass binding and pipeline materialization",
        "Scene": "Render-scene ingestion",
        "Scene/Preparation": "Parallel scene preparation",
        "View": "View preparation, culling and batching",
        "Textures": "Texture loading, cache and residency",
        "Meshes": "GPU mesh upload, cache and residency",
        "Viewport": "Viewport products and capture",
        "Providers": "Image provider composition",
        "Temporal": "Temporal jitter",
    },
    "GameFramework": {
        "World": "World runtime",
        "World/ECS": "Entity-component storage",
        "World/Systems": "World simulation systems",
        "World/Loading": "Level installation",
        "World/Editing": "World edit commands",
        "World/Publication": "World read views",
        "World/Extraction": "Render-frame extraction",
        "World/Extraction/Structural": "Structural scene deltas",
        "World/Extraction/Dynamic": "Dynamic transforms and animation data",
        "World/Extraction/Identity": "Render object identity",
        "World/Extraction/Resources": "Render resource publication",
        "Level": "Level sessions and authored overrides",
        "Level/Parsing": "Level document parsing and writing",
        "Level/Loading": "Level loading and package preparation",
        "Assets": "Cooked asset intake",
        "Assets/Loaders": "Binary loaders and validation",
        "Rendering": "World-to-Renderer handoff contracts",
        "Scene": "Scene data contracts",
        "Animation": "Skeletal animation and preview",
    },
    "Editor": {
        "Scene": "Scene outliner and editing",
        "Scene/Inspection": "Object and property inspectors",
        "Scene/Transactions": "Undo and redo",
        "Viewport": "Viewport interaction and controls",
        "Settings/Rendering": "Rendering settings panels",
        "Console": "Developer console and CVars",
        "Workspace": "Editor workspace and docking",
    },
    "Application": {
        "Editor": "Editor host",
        "Game": "Game host",
        "Editor/Capture": "Viewport image export",
        "Editor/Shaders": "Editor shader recook",
        "Startup": "Runtime launch configuration",
        "Input": "Camera input collection",
    },
    "Launcher": {
        "Gui": "Qt Launcher",
        "Gui/Pages/Scenes": "Scene catalog and selection",
        "Gui/Pages/Workspace": "Workspace setup",
        "Gui/Pages/Build": "Build profile controls",
        "Gui/Pages/Cook": "Content cook controls",
        "Gui/Pages/Clean": "Cleanup controls",
        "Gui/Shell": "Main window and activity panel",
        "Build": "Configure and build orchestration",
        "Cook": "Content cook planning and execution",
        "Levels": "Level selection, asset packs and launch",
        "Maintenance": "Workspace cleanup",
        "Operations": "Process execution and operation progress",
        "Workspace": "Workspace roots and state paths",
        "Scripts": "Asset pack synchronization",
        "Editor": "Editor shader recook",
    },
    "Core": {
        "Files": "File I/O and publication",
        "Paths": "Product, workspace and content paths",
        "Process": "Child processes and readiness",
        "Input": "Input events and state contracts",
        "Diagnostics": "Logging and assertions",
        "Threading": "Thread ownership and task runtime",
    },
    "Platform": {"Input": "Input backends and event routing", "Window": "SDL and native window hosts"},
    "SourceImporters": {"Types": "Imported scene representation"},
    "ShaderCompiler": {
        "Backend": "Shader targets and backend capabilities",
        "Contracts": "Shader registration and validation",
        "Compiler": "Source processing, compilation and reflection",
        "Cooking": "Shader cook orchestration",
        "Cooking/Planning": "Compile planning and invalidation",
        "Cooking/Compilation": "Parallel compilation",
        "Cooking/Publication": "Shader artifacts, reflection and symbols",
        "Verification": "Shader parameter layout verification",
    },
    "Showcase": {
        "AssetConversion": "Scene conversion and preparation",
        "Levels": "Authored Showcase levels",
        "Launcher/Thumbnails": "Scene catalog thumbnails",
    },
    "Shader assets": {
        "Resources": "Shader resource and uniform layouts",
        "RayTracing": "Shared ray queries and path transport",
        "Lighting": "Shared light sampling and evaluation",
    },
    "SceneCooker": {
        "Animations": "Animation clips and preview baking",
        "Instances": "Cooked instances",
        "Skeletons": "Skeleton resources",
    },
    "TextureCooker": {
        "SourceLoading": "EXR and raster source decoders",
        "Processing": "Transcode and mip processing",
        "Requests": "Texture cook request format",
    },
}

PASS_NAMES = {
    "Core": "Compute utilities",
    "Direct": "Direct lighting and ReSTIR DI",
    "Indirect": "Indirect lighting and ReSTIR GI",
    "Reconstruction": "Ray Reconstruction guides",
    "Shadows": "Ray-traced shadows",
    "Sky": "Sky and environment lighting",
    "Raster": "Raster G-buffer",
    "RayTracing": "Ray-traced G-buffer",
    "Exposure": "Auto exposure and luminance metering",
    "Display": "Tone mapping and output encoding",
    "Upscaling": "Upscaling and resolve",
}

# File families in shared subsystem directories, where the path alone stops
# short of the implementation boundary a maintainer would recognize.
COMPONENTS = (
    (r"Renderer:FrameGraph/Compiler", "Barriers and queues", r"Barriers|Queues"),
    (r"Renderer:FrameGraph/Compiler", "Dependencies and pass ordering", r"Dependencies"),
    (r"Renderer:FrameGraph/Compiler", "Recording plans", r"Recording"),
    (r"Renderer:FrameGraph/Compiler", "Transient lifetimes", r"Transients"),
    (r"Renderer:Passes/Lighting/ReferencePathTracer", "Sampling and transport", r"Transport|Shader|Work"),
    (r"Renderer:Passes/Lighting/ReferencePathTracer", "Session, identity and accumulation", r"Session|Identity|Resources"),
    (r"Renderer:Passes/Lighting/ReferencePathTracer", "Display and viewport products", r"Display|Products"),
    (r"Shader assets:Passes/Lighting/ReferencePathTracer", "Sampling and transport", r"Sampling|Sampler|Kernel|Transport"),
    (r"Shader assets:Passes/Lighting/ReferencePathTracer", "Shader entry points", r"Pipeline|Inline|Display"),
    (r"Application:Editor/ReferencePathTracer", "Artifact actions and coordination", r"Actions|Coordinator"),
    (r"Application:Editor/ReferencePathTracer", "Checkpoint encoding and publication", r"Artifact"),
    (r"Editor:Viewport/ReferencePathTracer", "Viewport overlay", r"Overlay"),
    (r"Renderer:View", "Mesh instance batching", r"MeshInstanceBatch"),
    (r"Renderer:View", "Visibility and workload", r"Visibility|Workload"),
    (r"Renderer:Textures", "Texture cache and residency", r"TextureCache"),
    (r"Renderer:Scene/Materials", "Material binding and texture indirection", r"TextureTable|Bindings|Handle"),
    (r"RHI:(?:D3D12|Vulkan)/Commands", "Queue and recording ownership", r"Queue|Recording|Submission"),
    (r"RHI:(?:D3D12|Vulkan)/Commands", "Resource and descriptor commands", r"Resources|Bindings"),
    (r"RHI:(?:D3D12|Vulkan)/Commands", "Draw and dispatch commands", r"Graphics|RayTracing"),
    (r"RHI:(?:D3D12|Vulkan)/Device", "Capabilities and bootstrap", r"Capabilities|Creation|Extensions|Bootstrap|FeatureQuery"),
    (r"RHI:(?:D3D12|Vulkan)/Memory", "Recording-time retirement", r"Recording"),
    (r"RHI:(?:D3D12|Vulkan)/Pipeline", "Root signatures and layouts", r"RootSignature|Layout"),
    (r"RHI:(?:D3D12|Vulkan)/Pipeline", "Ray-tracing pipeline creation", r"RayTracing"),
    (r"RHI:Shaders", "Shader map loading and validation", r"ShaderMap|CookedShaderLibrary"),
    (r"Core:Files", "Transactional file-set publication", r"FileSet"),
    (r"Core:Process/Windows", "Process I/O and job lifetime", r"Pipe|Job|Boost"),
    (r"GameFramework:Assets/Loaders", "Skeletal asset loading", r"Animation|Skeleton|Ozz"),
    (r"GameFramework:Assets/Loaders", "Scene manifest loading", r"SceneManifest"),
    (r"GameFramework:World/Systems/Execution", "Animation and skinning evaluation", r"Animation"),
    (r"GameFramework:World/Systems", "Camera simulation", r"Camera"),
    (r"Editor:Viewport", "Camera and view controls", r"Camera|ViewMode|ShowMenu|Toolbar"),
    (r"Editor:Viewport", "Viewport settings and persistence", r"Settings"),
    (r"Editor:Console", "Command input and history", r"Commands|InputParser|History"),
    (r"Launcher:Levels", "Asset packs and cooked readiness", r"AssetPack|Readiness"),
    (r"Launcher:Levels", "Launch Editor and Game", r"LevelRun"),
    (r"Launcher:Levels", "Selection and level maintenance", r"Selection|Clean"),
    (r"Launcher:Build", "Profiles and build-tree configuration", r"Profile|BuildTree|CMakeWorkflow"),
    (r"Launcher:Cook", "Cook plan and readiness", r"Planner|Readiness"),
    (r"Launcher:Gui/Shell", "Operation controls and activity", r"Activity|Operations"),
    (r"SceneCooker:", "Scene manifest and generation publication", r"GenerationWriter|ManifestWriter|CookedSceneBuild"),
    (r"TextureCooker:Cooking", "Batching and memory budget", r"Batch|Memory"),
    (r"SourceImporters:Gltf", "Cameras and lights", r"Camera|Light"),
    (r"SourceImporters:Gltf/Geometry", "Vertex frames and MikkTSpace", r"Mikk|Tangent|VertexFrame"),
    (r"ShaderCompiler:Cooking/Publication", "Shader debug symbols and source identity", r"Debug"),
)
COMPONENTS = [(re.compile(route), name, re.compile(stem)) for route, name, stem in COMPONENTS]

# Cross-owner families use dedicated paths and file names. Shared callers stay
# with their primary responsibility unless a dedicated rule identifies them.
FEATURES = (
    ("Rendering", "Reference Path Tracer", r"/(?:ReferencePathTracer[^/]*)(?:/|\.)"),
    ("Rendering", "DLSS Ray Reconstruction", r"/(?:RayReconstruction[^/]*|NvidiaDlssRayReconstruction|RestirRayReconstruction[^/]*)(?:/|\.)|/Restir/Reconstruction/"),
    ("Rendering", "Upscaling and DLSS Super Resolution", r"/(?:Upscaling|Upscaler[^/]*|NvidiaDlss[^/]*|StreamlineDlss[^/]*|LinearUpscale[^/]*)(?:/|\.)"),
    ("Rendering", "NVIDIA Streamline runtime", r"/Streamline/|/NvidiaStreamlineProviders\.cmake|/nvidia-streamline/|/Notices/NVIDIA/"),
    ("Rendering", "Automatic mesh instance batching", r"/MeshInstanceBatch[^/]*\."),
    ("Rendering", "ReSTIR direct lighting", r"/Passes/Lighting/Direct/"),
    ("Rendering", "ReSTIR indirect lighting", r"/Restir/Indirect/|/Effects/RestirLighting/"),
    ("Rendering", "ReSTIR lighting orchestration and history", r"/Restir/"),
    ("Rendering", "Ray-traced shadow signals", r"/(?:Shadows|RayTracedShadow[^/]*|DirectShadow[^/]*)(?:/|\.)"),
    ("Rendering", "Real-time lighting composition", r"/Passes/Lighting/[^/]+\.[^/]+$"),
    ("Rendering", "G-buffer, motion vectors and scene depth", r"/Passes/GBuffer/"),
    ("Rendering", "Auto exposure and luminance metering", r"/Exposure/|/(?:Rendering)?Exposure[^/]*\."),
    ("Rendering", "Tone mapping and display encoding", r"/Passes/Presentation/Display/|/Shaders/Display/|/Rendering(?:ToneMapping|Display)Settings[^/]*\."),
    ("Rendering", "Debug view modes and overlays", r"/Passes/Visualization/|/(?:RenderViewMode[^/]*|ViewportViewModeMenu)[.]"),
    ("Rendering", "GPU scene storage and bindings", r"/Scene/GpuScene/|/(?:GpuScene[^/]*|RenderGpuScene[^/]*)\."),
    ("Rendering", "Ray-tracing scene and acceleration structures", r"^Engine/(?:Renderer/.*/RayTracing/|RHI/.*/(?:RayTracing/|[^/]*(?:Tlas|AccelerationStructure)[^/]*\.)|Assets/Shaders/RayTracing/)"),
    ("Rendering", "CPU–GPU shader parameter contracts", r"^Engine/.*/(?:ShaderParameters|ShaderData|Resources/(?:View|FrameUniform|LightGpu|MaterialShader|SceneLighting|MeshInstance)[^/]*)(?:/|\.)"),
    ("Diagnostics and capture", "GPU crash diagnostics", r"/(?:GpuCrash[^/]*|[DV][^/]*GpuCrash[^/]*|D3D12Dred|OpenGpuCrash)(?:/|\.)"),
    ("Diagnostics and capture", "External GPU capture tools", r"/(?:[^/]*ExternalCapture[^/]*|RenderDoc[^/]*|PixCapture[^/]*|NsightCapture[^/]*)(?:/|\.)"),
    ("Diagnostics and capture", "Viewport image capture and texture readback", r"^Engine/(?:Application/.*/Editor/Capture/|RHI/.*/Capture/)|/(?:[^/]*ViewportCapture[^/]*|[^/]*TextureReadback[^/]*)\."),
    ("World and authored content", "Skeletal animation and skinning", r"^Engine/GameFramework/.*/(?:Animation|Animations)/|/(?:AnimationSystemExecution|GltfSkinImporter|CookedAnimationAsset[^/]*|CookedSkeletonAsset[^/]*|SkeletonResource[^/]*|SkeletonTransformContract|AnimationAssetLoader|SkeletonAssetLoader|OzzArchiveInput|WriteOzzArchive|Skinning)\.|/SourceImporters/.*/Gltf/Animation/|/SceneCooker/.*/(?:Animations|Skeletons)/|/ozz_animation/"),
    ("World and authored content", "Scene editing, selection and undo", r"^Engine/Editor/.*/Scene/|^Engine/GameFramework/.*/World/(?:Editing|Publication)/|/WorldEditCommand[^/]*\."),
    ("World and authored content", "Authored levels and runtime installation", r"^Engine/GameFramework/.*/(?:Level/|World/Loading/)|/Showcase/Levels(?:/|\.catalog)"),
    ("World and authored content", "World-to-Renderer extraction", r"^Engine/GameFramework/.*/(?:World/Extraction|Rendering)/"),
    ("Content production", "Texture cook and runtime residency", r"/TextureCooker/|/(?:TextureCookRequest[^/]*|CookedTexture[^/]*|TextureCache[^/]*|TextureSourceMetadata)\.|^Engine/Renderer/.*/Textures/"),
    ("Content production", "Mesh import, cooking and runtime upload", r"/MeshCooker/|^Engine/(?:Renderer/.*/Meshes|GameFramework/.*/Scene/Meshes)/|/(?:CookedMeshAsset|MeshAssetLoader)\.|/Gltf/Geometry/"),
    ("Content production", "Material and texture binding", r"/MaterialCooker/|/Scene/Materials/|/Gltf/Materials/|/Shaders/Material/|/(?:MaterialAssetLoader|CookedMaterialAsset|AssimpMaterialImporter)\."),
    ("Content production", "glTF scene import", r"/SourceImporters/.*/Gltf/|/cgltf/"),
    ("Content production", "FBX and Assimp scene import", r"/SourceImporters/.*/(?:Fbx|Assimp)/|/assimp/"),
    ("Content production", "File-set publication and accepted output", r"/FileSet[^/]*\.|/Assets/Loaders/CookedAssetFileSet\."),
    ("Shader production", "Editor shader recompilation", r"/EditorShaderCompil[^/]*\.|^Engine/Application/.*/Editor/Shaders/"),
    ("Shader production", "Shader reflection and debug symbols", r"/ShaderCompiler/.*/(?:Dxil|Slang|SpirV|Output)/|/ShaderDebug[^/]*\.|/ReflectionSerializer\."),
    ("Shader production", "Shader libraries and runtime loading", r"^Engine/RHI/.*/Shaders/(?:CookedShaderLibrary|GlobalShaderMap[^/]*|ShaderMap[^/]*|ResolvedShader)\."),
    ("Development and release", "Build presets, discovery and workspace configure", r"^CMake/Build/|^CMakePresets\.json$|/SparkleLauncher/.*/Build/"),
    ("Development and release", "Release packaging and runtime staging", r"^CMake/(?:Packaging|Notices)/|/LauncherDeployment\.cmake"),
    ("Development and release", "Asset pack sync and scene launch", r"/(?:AssetPackSync|SyncAssetPack|LevelRunOperation)[^/]*\."),
    ("Development and release", "Workspace cleanup", r"/SparkleLauncher/.*/Maintenance/|/Gui/Pages/Clean/|/LauncherCleanUiModel\."),
)
FEATURES = [(domain, name, re.compile(pattern, re.I)) for domain, name, pattern in FEATURES]

SOURCE_SUFFIXES = {
    ".c", ".cc", ".cpp", ".cxx", ".h", ".hpp", ".hh", ".hxx", ".ipp", ".ixx",
    ".hlsl", ".hlsli", ".slang", ".glsl", ".vert", ".frag", ".comp",
    ".cmake", ".py", ".ps1", ".cmd", ".bat", ".sh", ".js", ".css", ".rc",
    ".ini", ".manifest", ".toml", ".yaml", ".yml", ".json", ".catalog", ".cfg",
}
SOURCE_NAMES = {
    "CMakeLists.txt", "TextureCookRequests.txt", ".clang-format", ".clang-tidy", ".sparkle-engine",
    ".gitattributes", ".gitignore", ".sparkle", ".gitmodules",
}
TARGET_DECLARATION = re.compile(
    r"(?m)^[ \t]*(?:add_library|add_executable|add_custom_target|sparkle_add_engine_module)"
    r"\(\s*([\w:+.-]+)"
)


def git(*args):
    return subprocess.check_output(["git", "-C", str(ROOT), *args]).decode("utf-8")


def worktree_paths():
    tracked = set(git("ls-files", "-z", "--cached").strip("\0").split("\0")) - {""}
    untracked = set(
        git("ls-files", "-z", "--others", "--exclude-standard").strip("\0").split("\0")
    ) - {""}
    return tracked, untracked


def words(text):
    text = re.sub(r"([A-Z]+)([A-Z][a-z])", r"\1 \2", text)
    return re.sub(r"([a-z0-9])([A-Z])", r"\1 \2", text)


def owner(path):
    if path == "Docs/Implementation/RefreshRepositoryFootprint.py":
        return "Docs/Implementation", ("Build and delivery", "Repository footprint tool")
    for prefix, labels in MODULES.items():
        if path.startswith(prefix + "/"):
            return prefix, labels
    if "/" in path:
        folder = path.split("/", 1)[0]
        return folder, ("Repository infrastructure", words(folder))
    return "", ("Build and delivery", "Root configuration and license")


def repository_path(path):
    return list(PurePosixPath(path).parts[:-1])


def ownership_path(path, prefix, labels):
    local = PurePosixPath(path.removeprefix(prefix + "/"))
    module = labels[1]
    folders = [part for part in local.parts[:-1] if part not in {"Public", "Private"}]
    if module == "Launcher" and folders[:1] == ["SparkleLauncher"]:
        public_owners = {
            "BuildProfileCatalog": "Build", "BuildWorkspaceOperations": "Build",
            "CookOperations": "Cook", "EditorShaderCompilation": "Editor", "LauncherProcess": "Operations",
            "LevelOperations": "Levels", "LevelRunOperations": "Levels",
            "MaintenanceOperations": "Maintenance", "OperationModel": "Operations",
            "SourceDependencyState": "Dependencies", "ToolResolver": "Build/Toolchains",
        }
        folders = public_owners.get(local.stem, "Launcher API").split("/")
    if local.name == "CMakeLists.txt":
        folders.append("CMake")
    if not folders:
        folders.append("Module entry points and contracts" if prefix else "Repository root")

    named = []
    for depth, folder in enumerate(folders, 1):
        relative = "/".join(folders[:depth])
        custom = SYSTEMS.get(module, {}).get(relative)
        if folders[0] == "Passes" and depth >= 3:
            custom = PASS_NAMES.get(folder, custom)
        named.append(custom or SYSTEM_NAMES.get(folder, words(folder)))

    route = module + ":" + "/".join(folders)
    if folders == ["Module entry points and contracts"]:
        route = module + ":"
    for scope, name, pattern in COMPONENTS:
        if scope.fullmatch(route) and pattern.search(local.stem):
            named.append(name)
            break
    return [*labels, *named]


def feature_path(path, modules):
    if path.startswith("Projects/Showcase/"):
        local = PurePosixPath(path.removeprefix("Projects/Showcase/"))
        parts = local.parts
        if (parts[0] == "Levels" and local.suffix == ".level"
                or parts[:2] == ("Launcher", "Thumbnails") and local.suffix == ".jpg"):
            return ["Showcase scenes", words(local.stem), "Showcase", modules[-1]]
        if len(parts) >= 4 and parts[0] == "Assets" and parts[2] != "Sky":
            return ["Showcase scenes", words(parts[2]), "Showcase", *modules[3:]]
    for domain, feature, pattern in FEATURES:
        if pattern.search(path):
            _, module, *systems = modules
            if feature in systems:
                # The feature heading already supplies this context. Keep the
                # narrower implementation families under each contributing owner.
                systems = systems[systems.index(feature) + 1:]
            return [domain, feature, module, *systems]
    domain, module, system, *subsystems = modules
    return [domain, system, module, *subsystems]


def source_kind(path):
    suffix = path.suffix.lower()
    if suffix == ".patch":
        return "Patch additions"
    if suffix in SOURCE_SUFFIXES or path.name in SOURCE_NAMES or suffix == ".in":
        if path.as_posix().startswith("ThirdParty/D3DX12/Include/"):
            return "Vendored source"
        if suffix in {".hlsl", ".hlsli", ".slang", ".glsl"}:
            return "Shaders"
        if suffix in {".cpp", ".c", ".cc", ".cxx", ".h", ".hpp", ".hh", ".hxx", ".ipp", ".ixx"}:
            return "Native source"
        return "Build, scripts and configuration"
    if suffix == ".md" or suffix == ".txt" and path.name != "SourceFiles.txt":
        return "Docs and notices"
    if suffix in {".level", ".gltf", ".glb", ".obj", ".bin", ".png", ".jpg", ".jpeg", ".exr", ".rgba", ".xpm"}:
        return "Assets and authored levels"
    if path.name == "SourceFiles.txt":
        return "Asset metadata"
        return "Other material"


def measure(data, kind):
    if kind in {"Docs and notices", "Assets and authored levels", "Asset metadata", "Other material"}:
        return 0
    encoding = "utf-16" if data.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig"
    lines = data.decode(encoding).splitlines()
    if kind == "Patch additions":
        in_hunk = False
        count = 0
        for line in lines:
            if line.startswith(("diff ", "--- ", "Index: ")):
                in_hunk = False
            if line.startswith("@@"):
                in_hunk = True
            if in_hunk and line.startswith("+") and line[1:].strip():
                count += 1
        return count
    return sum(bool(line.strip()) for line in lines)


def attach_component_families(rows):
    families = [defaultdict(int) for _ in range(2)]
    for row in rows:
        stem = PurePosixPath(row["path"]).stem
        for index, key in enumerate(("modules", "features")):
            families[index][(*row[key], stem)] += 1
    for row in rows:
        stem = PurePosixPath(row["path"]).stem
        for index, key in enumerate(("modules", "features")):
            if families[index][(*row[key], stem)] > 1:
                row[key].append(stem)


def build_inventory():
    head = git("rev-parse", "HEAD").strip()
    tracked, untracked = worktree_paths()
    report_path = REPORT.relative_to(ROOT).as_posix()
    rows = []
    missing = []
    stats = {}
    targets = defaultdict(list)
    fingerprint = hashlib.sha256()
    for path in sorted((tracked | untracked) - {report_path}):
        source = ROOT / path
        try:
            stat = source.lstat()
        except FileNotFoundError:
            missing.append(path)
            continue
        if not source.is_file() and not source.is_symlink():
            raise SystemExit(f"Cannot inventory non-file Git entry: {path}")
        if source.is_symlink():
            data = source.readlink().as_posix().encode()
            kind = "Other material"
        else:
            data = source.read_bytes()
            kind = source_kind(PurePosixPath(path))
        fingerprint.update(path.encode() + b"\0" + hashlib.sha256(data).digest())
        stats[path] = (stat.st_size, stat.st_mtime_ns)
        prefix, labels = owner(path)
        modules = ownership_path(path, prefix, labels)
        if path.endswith((".cmake", "/CMakeLists.txt")) or path == "CMakeLists.txt":
            targets[labels[1]].extend(
                [name, path] for name in TARGET_DECLARATION.findall(data.decode("utf-8-sig")) if "::" not in name
            )
        lines = measure(data, kind)
        rows.append({
            "path": path,
            "kind": kind,
            "lines": lines if kind != "Vendored source" else 0,
            "vendored": lines if kind == "Vendored source" else 0,
            "bytes": len(data),
            "untracked": path in untracked,
            "modules": modules,
            "features": feature_path(path, modules),
            "paths": repository_path(path),
        })

    if (tracked, untracked) != worktree_paths() or git("rev-parse", "HEAD").strip() != head:
        raise SystemExit("Git inventory changed during measurement. Run the refresh again.")
    for path, observed in stats.items():
        stat = (ROOT / path).lstat()
        if (stat.st_size, stat.st_mtime_ns) != observed:
            raise SystemExit(f"File changed during measurement: {path}. Run the refresh again.")

    attach_component_families(rows)
    return {
        "revision": head,
        "fingerprint": fingerprint.hexdigest(),
        "missing": missing,
        "targets": targets,
        "files": rows,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Verify the embedded snapshot without writing.")
    args = parser.parse_args()
    inventory = build_inventory()
    html = REPORT.read_text(encoding="utf-8")
    rows = inventory.pop("files")
    compact = {"ensure_ascii": True, "separators": (",", ":")}
    metadata = json.dumps(inventory, **compact)
    files = ",\n".join(json.dumps(row, **compact) for row in rows)
    payload = (metadata[:-1] + ',"files":[\n' + files + "\n]}").replace("<", "\\u003c")
    refreshed, blocks = INVENTORY_BLOCK.subn(lambda match: match[1] + payload + match[2], html)
    if blocks != 1:
        raise SystemExit("Expected one embedded inventory block in the viewer.")
    if args.check:
        if refreshed != html:
            raise SystemExit("Embedded snapshot is stale. Run the refresh without --check.")
    elif refreshed != html:
        REPORT.write_text(refreshed, encoding="utf-8", newline="\n")
    print(f"{len(rows):,} files at {inventory['revision'][:10]}, "
          f"worktree {inventory['fingerprint'][:12]}")


if __name__ == "__main__":
    main()
