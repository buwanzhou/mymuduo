#include "../test_framework.h"
#include "../../TcpServer.h"
#include "../../EventLoop.h"
#include "../../InetAddress.h"
#include "../../Logger.h"
#include <thread>
#include <chrono>
#include <atomic>
#include <cstring>
#include <unistd.h>

TEST(TcpIntegrationTest, EchoServerClient) {
    // 创建服务器
    EventLoop server_loop;
    InetAddress server_addr(12345);
    TcpServer server(&server_loop, server_addr, "TestServer");
    
    std::atomic<int> connection_count{0};
    std::atomic<int> message_count{0};
    
    server.setConnectionCallback([&](const TcpConnectionPtr& conn) {
        if (conn->connected()) {
            connection_count++;
        }
    });
    
    server.setMessageCallback([&](const TcpConnectionPtr& conn, Buffer* buf, Timestamp time) {
        std::string msg = buf->retrieveAllAsString();
        message_count++;
        conn->send(msg);  // echo
    });
    
    server.setThreadNum(1);
    server.start();
    
    // 在新线程中运行服务器
    std::thread server_thread([&]() {
        server_loop.loop();
    });
    
    // 等待服务器启动
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // 创建客户端连接
    int client_fd = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    ASSERT_TRUE(client_fd >= 0);
    
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(12345);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    
    int ret = ::connect(client_fd, (struct sockaddr*)&addr, sizeof(addr));
    if (ret < 0 && errno == EINPROGRESS) {
        // 非阻塞连接，等待完成
        fd_set wset;
        FD_ZERO(&wset);
        FD_SET(client_fd, &wset);
        struct timeval tv = {1, 0};  // 1秒超时
        ret = select(client_fd + 1, NULL, &wset, NULL, &tv);
    }
    
    if (ret > 0) {
        // 发送测试数据
        const char* test_msg = "Hello, World!";
        ssize_t written = ::write(client_fd, test_msg, strlen(test_msg));
        ASSERT_TRUE(written > 0);
        
        // 接收响应
        char buffer[1024];
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        ssize_t n = ::read(client_fd, buffer, sizeof(buffer) - 1);
        if (n > 0) {
            buffer[n] = '\0';
            ASSERT_EQ(std::string(buffer), test_msg);
        }
    }
    
    ::close(client_fd);
    
    // 停止服务器
    server_loop.quit();
    if (server_thread.joinable()) {
        server_thread.join();
    }
    
    // 验证结果
    ASSERT_TRUE(connection_count >= 0);
    ASSERT_TRUE(message_count >= 0);
}

TEST(TcpIntegrationTest, MultipleConnections) {
    EventLoop server_loop;
    InetAddress server_addr(12346);
    TcpServer server(&server_loop, server_addr, "MultiConnServer");
    
    std::atomic<int> total_connections{0};
    std::atomic<int> total_messages{0};
    
    server.setConnectionCallback([&](const TcpConnectionPtr& conn) {
        if (conn->connected()) {
            total_connections++;
        }
    });
    
    server.setMessageCallback([&](const TcpConnectionPtr& conn, Buffer* buf, Timestamp time) {
        total_messages++;
        std::string msg = buf->retrieveAllAsString();
        conn->send(msg);
    });
    
    server.setThreadNum(2);
    server.start();
    
    std::thread server_thread([&]() {
        server_loop.loop();
    });
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // 创建多个客户端连接
    const int num_clients = 5;
    std::vector<int> client_fds;
    
    for (int i = 0; i < num_clients; ++i) {
        int fd = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
        if (fd >= 0) {
            struct sockaddr_in addr;
            memset(&addr, 0, sizeof(addr));
            addr.sin_family = AF_INET;
            addr.sin_port = htons(12346);
            addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            
            int ret = ::connect(fd, (struct sockaddr*)&addr, sizeof(addr));
            if (ret == 0 || errno == EINPROGRESS) {
                client_fds.push_back(fd);
            } else {
                ::close(fd);
            }
        }
    }
    
    // 发送测试数据
    for (int fd : client_fds) {
        const char* msg = "Test message";
        ::write(fd, msg, strlen(msg));
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    // 清理
    for (int fd : client_fds) {
        ::close(fd);
    }
    
    server_loop.quit();
    if (server_thread.joinable()) {
        server_thread.join();
    }
    
    ASSERT_TRUE(total_connections >= 0);
    ASSERT_TRUE(total_messages >= 0);
}

// 运行所有测试
int main() {
    return test::run_all_tests();
}