# Основная исполняемая программа
add_executable(cache_performance_analysis
    main.cpp
)

# Целевые настройки
target_include_directories(cache_performance_analysis PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Свойства целевого файла
set_target_properties(cache_performance_analysis PROPERTIES
    OUTPUT_NAME "cache_analysis"
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)