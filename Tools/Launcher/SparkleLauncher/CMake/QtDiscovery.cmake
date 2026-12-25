# Decides which Qt kit the Launcher builds against.

# find_package reads Qt6_DIR itself. Prefer explicit kits, then installed MSVC x64 kits.
set(SPARKLE_QT_ROOT "" CACHE PATH "Qt kit root used by Sparkle.")
file(GLOB _qt_installed LIST_DIRECTORIES TRUE "C:/Qt/*/msvc*_64")
list(SORT _qt_installed COMPARE NATURAL ORDER DESCENDING)
list(APPEND CMAKE_PREFIX_PATH ${SPARKLE_QT_ROOT} $ENV{SPARKLE_QT_ROOT} $ENV{QTDIR} ${_qt_installed})
