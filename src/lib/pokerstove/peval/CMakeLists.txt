add_library(peval
    Card.cpp
    CardSet.cpp
    PokerEvaluation.cpp
    PokerHandEvaluator.cpp
    Rank.cpp
    Suit.cpp
)
add_library(pokerstove::peval ALIAS peval)

target_include_directories(peval
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../..>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
)

target_link_libraries(peval PUBLIC pokerstove::util)
