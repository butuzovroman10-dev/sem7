if(BUILD_TESTS)
    add_executable(cache_tests
        test_cache.cpp
    )
    
    target_include_directories(cache_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../src
    )
    
    # Не линкуемся с исполняемым файлом, компилируем независимо
endif()