if(BUILD_BENCHMARKS)
    add_executable(cache_benchmarks
        benchmark.cpp
    )
    
    target_include_directories(cache_benchmarks PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../src
    )
endif()