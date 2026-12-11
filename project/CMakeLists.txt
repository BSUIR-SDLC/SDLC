cmake_minimum_required(VERSION 3.20)
project(ParkUchet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Статическая линковка рантайма MSVC (/MT в Release) для поставки одним EXE без сторонних DLL (ADR-0004, REQ-PORT-001)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# 1. Изолированное бизнес-ядро (чистый C++17, БЕЗ <windows.h>, ADR-0005)
add_library(parkuchet_core STATIC
    src/core/types.h
    src/core/interfaces.h
    src/core/crc32.h
    src/core/crc32.cpp
    src/core/tariff_calculator.h
    src/core/tariff_calculator.cpp
    src/core/serializer.h
    src/core/serializer.cpp
    src/core/parking_service.h
    src/core/parking_service.cpp
    src/core/report_exporter.h
    src/core/report_exporter.cpp
)
target_include_directories(parkuchet_core PUBLIC src)

# 2. Инфраструктурный слой Windows (IStorage, IClock, SingleInstanceGuard, ADR-0002)
add_library(parkuchet_platform STATIC
    src/platform/system_clock.h
    src/platform/system_clock.cpp
    src/platform/file_storage.h
    src/platform/file_storage.cpp
    src/platform/single_instance.h
    src/platform/single_instance.cpp
)
target_link_libraries(parkuchet_platform PUBLIC parkuchet_core)
target_compile_definitions(parkuchet_platform PRIVATE UNICODE _UNICODE NOMINMAX)

# 3. Слой пользовательского интерфейса WinAPI + Common Controls v6 (зависит только от core, ADR-0004/0005)
add_library(parkuchet_ui STATIC
    src/ui/ui_utils.h
    src/ui/main_window.h
    src/ui/main_window.cpp
    src/ui/exit_dialog.h
    src/ui/exit_dialog.cpp
    src/ui/history_window.h
    src/ui/history_window.cpp
    src/ui/settings_dialog.h
    src/ui/settings_dialog.cpp
)
target_link_libraries(parkuchet_ui PUBLIC parkuchet_core PRIVATE user32 gdi32 comctl32 comdlg32)
target_compile_definitions(parkuchet_ui PRIVATE UNICODE _UNICODE NOMINMAX)

# 4. Исполняемый файл приложения (композиция зависимостей)
add_executable(ParkUchet WIN32
    src/app/main.cpp
)
target_link_libraries(ParkUchet PRIVATE parkuchet_core parkuchet_platform parkuchet_ui user32 shell32)
target_compile_definitions(ParkUchet PRIVATE UNICODE _UNICODE NOMINMAX)

# 5. Автоматические модульные и интеграционные тесты (БЕЗ зависимости от ui, ADR-0005)
add_executable(ParkUchet.Tests
    tests/test_main.cpp
)
target_link_libraries(ParkUchet.Tests PRIVATE parkuchet_core parkuchet_platform)
target_compile_definitions(ParkUchet.Tests PRIVATE UNICODE _UNICODE NOMINMAX)

if(MSVC)
    foreach(target parkuchet_core parkuchet_platform parkuchet_ui ParkUchet ParkUchet.Tests)
        target_compile_options(${target} PRIVATE /utf-8 /W4)
    endforeach()
endif()
