set(APP_HEADERS
    include/mainwindow.h
    include/dbmanager.h
    include/mydelegate.h
)

set(APP_SOURCES
    src/mydelegate.cpp
    src/main.cpp
    src/mainwindow.cpp
    src/dbmanager.cpp
    src/mainwindow.ui
)

add_executable(lab2_qt20_db
    ${APP_HEADERS}
    ${APP_SOURCES}
)

target_include_directories(lab2_qt20_db
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(lab2_qt20_db
    PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Sql
)

if (WIN32 AND MINGW AND QT_VERSION_MAJOR EQUAL 5)
    target_link_libraries(lab2_qt20_db
        PRIVATE
            Qt5::WinMain
    )
endif()

target_compile_features(lab2_qt20_db PRIVATE cxx_std_17)
