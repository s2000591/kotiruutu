cmake_minimum_required(VERSION 3.21)
project(Kotiruutu VERSION 0.8.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

# Asetukset, käynnistys ja buildien jäsennys ilman käyttöliittymää (testattava erikseen).
add_library(kotiruutu_ydin STATIC
    src/asetukset.cpp src/asetukset.h
    src/buildit.cpp src/buildit.h
    src/kaynnistys.cpp src/kaynnistys.h
    src/teemat.cpp src/teemat.h
    src/paivitykset.cpp src/paivitykset.h
    src/muistio.cpp src/muistio.h
    src/lataukset.cpp src/lataukset.h
    src/pikahaku.h
)
target_include_directories(kotiruutu_ydin PUBLIC src)
target_link_libraries(kotiruutu_ydin PUBLIC Qt6::Core Qt6::Gui)
if(WIN32)
    target_link_libraries(kotiruutu_ydin PUBLIC shell32)
endif()

add_library(kotiruutu_ikkuna STATIC
    src/muokkaus.cpp src/muokkaus.h
    src/muistionakyma.cpp src/muistionakyma.h
    src/paaikkuna.cpp src/paaikkuna.h src/versio.h
)
target_link_libraries(kotiruutu_ikkuna PUBLIC kotiruutu_ydin Qt6::Widgets)

add_executable(Kotiruutu WIN32 src/main.cpp)
target_link_libraries(Kotiruutu PRIVATE kotiruutu_ikkuna)

enable_testing()
add_executable(testit tests/testit.cpp)
target_link_libraries(testit PRIVATE kotiruutu_ydin Qt6::Test)
add_test(NAME testit COMMAND testit)
add_executable(ikkunatestit tests/ikkunatestit.cpp)
target_link_libraries(ikkunatestit PRIVATE kotiruutu_ikkuna Qt6::Test)
add_test(NAME ikkunatestit COMMAND ikkunatestit)

if(MSVC)
    foreach(t kotiruutu_ydin kotiruutu_ikkuna Kotiruutu testit ikkunatestit)
        target_compile_options(${t} PRIVATE /utf-8)
    endforeach()
endif()
