cmake_minimum_required(VERSION 3.16)
project(WinderCalculation VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Charts PrintSupport)

set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/calculator.cpp
    src/pdfexporter.cpp
)

set(HEADERS
    src/mainwindow.h
    src/calculator.h
    src/materials.h
    src/pdfexporter.h
)

add_executable(WinderCalculation ${SOURCES} ${HEADERS})

target_link_libraries(WinderCalculation PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Charts
    Qt6::PrintSupport
)

if(WIN32)
    set_target_properties(WinderCalculation PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
