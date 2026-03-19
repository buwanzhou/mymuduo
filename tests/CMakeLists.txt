# 添加测试可执行文件
add_executable(test_buffer unit/test_buffer.cpp)
target_link_libraries(test_buffer mymuduo pthread)
add_test(NAME BufferTest COMMAND test_buffer)

add_executable(test_channel unit/test_channel.cpp)
target_link_libraries(test_channel mymuduo pthread)
add_test(NAME ChannelTest COMMAND test_channel)

# 添加集成测试
add_executable(test_tcp_communication integration/test_tcp_communication.cpp)
target_link_libraries(test_tcp_communication mymuduo pthread)
add_test(NAME TcpIntegrationTest COMMAND test_tcp_communication)

# 添加所有测试
add_custom_target(tests DEPENDS test_buffer test_channel test_tcp_communication)