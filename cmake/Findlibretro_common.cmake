# libretro-common
include(FetchContent)
FetchContent_Declare(
    libretro_common
    URL "https://github.com/libretro/libretro-common/archive/ae22debd425c33fe355ac2e51d9a140d7e8b3fa6.zip"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(libretro_common)
