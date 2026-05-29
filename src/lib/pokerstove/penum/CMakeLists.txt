add_library(penum
    CardDistribution.cpp
    ShowdownEnumerator.cpp
)
add_library(pokerstove::penum ALIAS penum)

target_include_directories(penum
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../..>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
)

target_link_libraries(penum PUBLIC pokerstove::peval)
