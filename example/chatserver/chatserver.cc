#include <mymuduo/TcpServer.h>
#include <mymuduo/Logger.h>
#include <mymuduo/Buffer.h>
#include <string>
#include <functional>

class ChatServer
{
public:
    ChatServer(EventLoop *loop, const InetAddress &addr, const std::string &name)
        : server_(loop, addr, name), loop_(loop)
    {
        server_.setConnectionCallback(
            std::bind(&ChatServer::onConnection, this, std::placeholders::_1));
        server_.setMessageCallback(
            std::bind(&ChatServer::onMessage, this,
                      std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
        server_.setThreadNum(4);
    }

    void start() { server_.start(); }

private:
    void onConnection(const TcpConnectionPtr &conn)
    {
        if (conn->connected())
        {
            LOG_INFO("User connected: %s", conn->peerAddress().toIpPort().c_str());
            // 广播新用户加入
            std::string message = "User " + conn->peerAddress().toIpPort() + " joined the chat\n";
            broadcastMessage(message, conn);
        }
        else
        {
            LOG_INFO("User disconnected: %s", conn->peerAddress().toIpPort().c_str());
            // 广播用户离开
            std::string message = "User " + conn->peerAddress().toIpPort() + " left the chat\n";
            broadcastMessage(message, nullptr);
        }
    }

    void onMessage(const TcpConnectionPtr &conn, Buffer *buf, Timestamp time)
    {
        std::string msg = buf->retrieveAllAsString();
        LOG_INFO("Message from %s: %s", conn->peerAddress().toIpPort().c_str(), msg.c_str());
        
        // 广播消息给所有其他用户
        std::string broadcast = "[" + conn->peerAddress().toIpPort() + "]: " + msg;
        broadcastMessage(broadcast, conn);
    }

    void broadcastMessage(const std::string &message, const TcpConnectionPtr &sender)
    {
        // 注意：这里需要TcpServer提供获取所有连接的接口
        // 暂时简化处理，只回复给发送者
        if (sender)
        {
            sender->send(message);
        }
    }

    EventLoop *loop_;
    TcpServer server_;
};

int main()
{
    EventLoop loop;
    InetAddress addr(9000);
    ChatServer server(&loop, addr, "ChatServer");
    
    LOG_INFO("ChatServer started on port 9000");
    server.start();
    loop.loop();
    
    return 0;
}