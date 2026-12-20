set(_sparkle_assimp_revision c35200e38ea8f058812b83de2ef32c6093b0ece2)
set(_assimp_patch "${CMAKE_CURRENT_LIST_DIR}/Patches/AssimpMaterialKeyBounds.patch")
sparkle_declare_git_dependency(assimp
    https://github.com/assimp/assimp.git
    ${_sparkle_assimp_revision}
    REQUIRED_PATHS CMakeLists.txt LICENSE include/assimp/Importer.hpp contrib/utf8cpp/doc/LICENSE contrib/unzip/MiniZip64_info.txt)

if(SPARKLE_SOURCE_DEPENDENCY_WORKER)
    return()
endif()

# Preserve the admitted DLL contract without publishing a generic cache option.
set(BUILD_SHARED_LIBS ON)
set(ZLIB_FOUND TRUE)
set(ZLIB_LIBRARIES ZLIB::ZLIB)
set(ASSIMP_NO_EXPORT ON)
set(ASSIMP_BUILD_FBX_IMPORTER ON)
foreach (importer IN ITEMS BLEND GLTF IFC OPENGEX)
    set(ASSIMP_BUILD_${importer}_IMPORTER OFF)
endforeach ()
# Pinned Assimp uses the legacy POST_BUILD default; make that supported policy explicit.
set(CMAKE_POLICY_DEFAULT_CMP0175 OLD)
sparkle_add_dependency_subdirectory(${assimp_SOURCE_DIR} ${assimp_BINARY_DIR} OFF
        ASSIMP_BUILD_TESTS ASSIMP_BUILD_ASSIMP_TOOLS ASSIMP_INSTALL ASSIMP_WARNINGS_AS_ERRORS
        ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT ASSIMP_BUILD_PLY_IMPORTER ASSIMP_BUILD_DRACO ASSIMP_BUILD_DRACO_STATIC)

sparkle_prepare_patched_dependency_files("${assimp_SOURCE_DIR}" "${assimp_BINARY_DIR}" "${_assimp_patch}"
        patched_source code/Material/MaterialSystem.cpp)
get_target_property(sources assimp SOURCES)
set(material_sources ${sources})
list(FILTER material_sources INCLUDE REGEX "(^|/)Material/MaterialSystem[.]cpp$")
list(LENGTH material_sources count)
if (NOT count EQUAL 1)
    message(FATAL_ERROR "Assimp's material source membership changed; review the bounds patch before building.")
endif ()
list(REMOVE_ITEM sources ${material_sources})
list(APPEND sources "${patched_source}/code/Material/MaterialSystem.cpp")
# Upstream lists these helpers even with their format readers disabled.
list(FILTER sources EXCLUDE REGEX "(^|/)contrib/(clipper|Open3DGC|openddlparser|poly2tri)/")
set_property(TARGET assimp PROPERTY SOURCES "${sources}")
set_property(SOURCE "${patched_source}/code/Material/MaterialSystem.cpp" TARGET_DIRECTORY assimp
        APPEND PROPERTY INCLUDE_DIRECTORIES "${assimp_SOURCE_DIR}/code/Material")
