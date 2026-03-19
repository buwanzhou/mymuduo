# 添加包含路径
include_directories(${PROJECT_SOURCE_DIR})

# 添加示例程序
add_executable(example_testserver testserver.cc)
target_link_libraries(example_testserver mymuduo pthread)

add_executable(example_chatserver chatserver/chatserver.cc)
target_link_libraries(example_chatserver mymuduo pthread)

add_executable(example_httpserver httpserver/httpserver.cc)
target_link_libraries(example_httpserver mymuduo pthread)

add_executable(example_benchmark benchmark/benchmark.cc)
target_link_libraries(example_benchmark mymuduo pthread)

add_executable(example_tcpclient tcpclient/client.cc)
target_link_libraries(example_tcpclient mymuduo pthread)

# 添加所有示例
add_custom_target(examples DEPENDS example_testserver example_chatserver example_httpserver example_benchmark example_tcpclient)