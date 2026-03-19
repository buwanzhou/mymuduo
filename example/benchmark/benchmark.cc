#include <mymuduo/TcpServer.h>
#include <mymuduo/Logger.h>
#include <mymuduo/Buffer.h>
#include <string>
#include <functional>
#include <atomic>
#include <chrono>

class EchoServer
{
public:
    EchoServer(EventLoop *loop, const InetAddress &addr, const std::string &name)
        : server_(loop, addr, name), loop_(loop), message_count_(0)
    {
        server_.setConnectionCallback(
            std::bind(&EchoServer::onConnection, this, std::placeholders::_1));
        server_.setMessageCallback(
            std::bind(&EchoServer::onMessage, this,
                      std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
        server_.setThreadNum(4);
        
        start_time_ = std::chrono::steady_clock::now();
    }

    void start() { server_.start(); }

private:
    void onConnection(const TcpConnectionPtr &conn)
    {
        if (conn->connected())
        {
            LOG_INFO("New connection from %s", conn->peerAddress().toIpPort().c_str());
        }
    }

    void onMessage(const TcpConnectionPtr &conn, Buffer *buf, Timestamp time)
    {
        std::string msg = buf->retrieveAllAsString();
        message_count_++;
        
        // 回显消息
        conn->send(msg);
        
        // 每1000条消息打印一次统计
        if (message_count_ % 1000 == 0)
        {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start_time_).count();
            if (elapsed > 0)
            {
                LOG_INFO("Processed %d messages, throughput: %ld msg/s", 
                         message_count_.load(), message_count_.load() / elapsed);
            }
        }
    }

    EventLoop *loop_;
    TcpServer server_;
    std::atomic<int> message_count_;
    std::chrono::steady_clock::time_point start_time_;
};

int main()
{
    EventLoop loop;
    InetAddress addr(9999);
    EchoServer server(&loop, addr, "BenchmarkServer");
    
    LOG_INFO("Benchmark server started on port 9999");
    LOG_INFO("Test with: echo \"test\" | nc localhost 9999");
    LOG_INFO("Or use a benchmark tool like wrk or ab");
    
    server.start();
    loop.loop();
    
    return 0;
}