# libretro-deps
include(FetchContent)
FetchContent_Declare(
    libretro_deps
    URL "https://github.com/libretro/libretro-deps/archive/e639e0c26fdbbacd7a9ab70a831c4def406a4e3e.zip"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(libretro_deps)
