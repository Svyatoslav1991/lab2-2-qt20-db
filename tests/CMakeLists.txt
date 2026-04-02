find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql Test)

add_executable(test_mydelegate
    test_mydelegate.cpp
    ${CMAKE_SOURCE_DIR}/app/src/mydelegate.cpp
    ${CMAKE_SOURCE_DIR}/app/include/mydelegate.h
)

target_include_directories(test_mydelegate
    PRIVATE
        ${CMAKE_SOURCE_DIR}/app/include
)

target_link_libraries(test_mydelegate
    PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Sql
        Qt${QT_VERSION_MAJOR}::Test
)

target_compile_features(test_mydelegate PRIVATE cxx_std_17)

add_test(NAME test_mydelegate COMMAND test_mydelegate)

if(NOT WIN32)
    set_tests_properties(test_mydelegate PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endif()

add_executable(test_dbmanager
    test_dbmanager.cpp
    ${CMAKE_SOURCE_DIR}/app/src/dbmanager.cpp
    ${CMAKE_SOURCE_DIR}/app/include/dbmanager.h
)

target_include_directories(test_dbmanager
    PRIVATE
        ${CMAKE_SOURCE_DIR}/app/include
)

target_link_libraries(test_dbmanager
    PRIVATE
        Qt${QT_VERSION_MAJOR}::Sql
        Qt${QT_VERSION_MAJOR}::Test
)

target_compile_features(test_dbmanager PRIVATE cxx_std_17)

add_test(NAME test_dbmanager COMMAND test_dbmanager)
