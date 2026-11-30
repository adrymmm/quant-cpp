add_library(bench_stream STATIC stream.cpp)
target_include_directories(bench_stream PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(bench_stream PUBLIC quant::book PRIVATE project_warnings)
