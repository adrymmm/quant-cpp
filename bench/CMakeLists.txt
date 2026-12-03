add_library(bench_stream STATIC stream.cpp)
target_include_directories(bench_stream PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(bench_stream PUBLIC quant::book PRIVATE project_warnings)

add_executable(book_bench bench_book.cpp)
target_link_libraries(book_bench PRIVATE bench_stream project_warnings)

