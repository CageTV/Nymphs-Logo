cmake_minimum_required(VERSION 3.21)

# The "older" NymphsLogo.dll (Skyrim 1.6.1130 and older, and VR), on CharmedBaryon's CommonLibSSE-NG.
# The "new" DLL (Skyrim 1.6.1170 and 1.7.x) is built from ng.cmake by a parent project that defines ng_plugin().
project(NymphsLogo VERSION 1.0.3 LANGUAGES CXX)

find_package(CommonLibSSE CONFIG REQUIRED)

add_commonlibsse_plugin(${PROJECT_NAME} NAME "NymphsLogo" AUTHOR "CageTV" SOURCES src/main.cpp)

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_include_directories(${PROJECT_NAME} PRIVATE src include)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)
target_link_options(${PROJECT_NAME} PRIVATE $<$<CONFIG:Release>:/OPT:REF /OPT:ICF>)
