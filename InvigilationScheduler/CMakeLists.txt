cmake_minimum_required(VERSION 3.16)

project(InvigilationScheduler VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(PROJECT_SOURCES
    main.cpp
    BarChartWidget.h
    BarChartWidget.cpp
    MainWindow.h
    MainWindow.cpp
    ExamRecord.h
    ExamRecord.cpp
    Teacher.h
    Teacher.cpp
    ExamTime.h
    ExamTime.cpp
    CsvUtils.h
    CsvUtils.cpp
    DataLoader.h
    DataLoader.cpp
    Scheduler.h
    Scheduler.cpp
    Validator.h
    Validator.cpp
    Statistics.h
    Statistics.cpp
    Exporter.h
    Exporter.cpp
)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})
target_link_libraries(${PROJECT_NAME} PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(WIN32)
    set_property(TARGET ${PROJECT_NAME} PROPERTY WIN32_EXECUTABLE TRUE)
endif()
