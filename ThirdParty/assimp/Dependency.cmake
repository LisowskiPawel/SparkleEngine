sparkle_prepare_dependency(git assimp https://github.com/assimp/assimp.git
        a79ff6bbce54d3e01186a918dc6374ed55317426 CACHE_BY_REVISION
        REQUIRED_PATHS CMakeLists.txt LICENSE include/assimp/Importer.hpp
        contrib/earcut-hpp/earcut.hpp contrib/earcut-hpp/LICENSE contrib/pugixml/LICENSE.md
        contrib/utf8cpp/doc/LICENSE contrib/unzip/MiniZip64_info.txt)

# Preserve the admitted DLL contract without publishing a generic cache option.
set(BUILD_SHARED_LIBS ON)
set(ZLIB_FOUND TRUE)
set(ZLIB_LIBRARIES ZLIB::ZLIBSTATIC)
set(ASSIMP_NO_EXPORT ON)
set(ASSIMP_BUILD_FBX_IMPORTER ON)
sparkle_add_dependency_subdirectory("${assimp_SOURCE_DIR}" "${assimp_BINARY_DIR}" OFF
        ASSIMP_BUILD_TESTS ASSIMP_BUILD_ASSIMP_TOOLS ASSIMP_INSTALL ASSIMP_WARNINGS_AS_ERRORS
        ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT ASSIMP_BUILD_BLEND_IMPORTER ASSIMP_BUILD_GLTF_IMPORTER
        ASSIMP_BUILD_IFC_IMPORTER ASSIMP_BUILD_OPENGEX_IMPORTER ASSIMP_BUILD_PLY_IMPORTER
        ASSIMP_BUILD_DRACO ASSIMP_BUILD_DRACO_STATIC)

# Upstream lists these helpers even with their format readers disabled.
get_target_property(sources assimp SOURCES)
list(FILTER sources EXCLUDE REGEX "(^|/)contrib/(clipper|Open3DGC|openddlparser|poly2tri)/")
set_property(TARGET assimp PROPERTY SOURCES "${sources}")
