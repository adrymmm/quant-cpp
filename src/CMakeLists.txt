add_library(quant_pricing
    pricing/payoff.cpp
    pricing/black_scholes.cpp
    pricing/monte_carlo.cpp
    pricing/greeks.cpp
)
add_library(quant::pricing ALIAS quant_pricing)

target_include_directories(quant_pricing
    PUBLIC  ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(quant_pricing PUBLIC cxx_std_20)

target_link_libraries(quant_pricing PRIVATE project_warnings)

add_library(quant_book INTERFACE)
add_library(quant::book ALIAS quant_book)

target_include_directories(quant_book INTERFACE ${PROJECT_SOURCE_DIR}/include)
target_compile_features(quant_book INTERFACE cxx_std_20)
