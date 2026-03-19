#include <mymuduo/TcpServer.h>
#include <mymuduo/Logger.h>
#include <mymuduo/Buffer.h>
#include <string>
#include <functional>
#include <map>
#include <sstream>

class HttpServer
{
public:
    HttpServer(EventLoop *loop, const InetAddress &addr, const std::string &name)
        : server_(loop, addr, name), loop_(loop)
    {
        server_.setConnectionCallback(
            std::bind(&HttpServer::onConnection, this, std::placeholders::_1));
        server_.setMessageCallback(
            std::bind(&HttpServer::onMessage, this,
                      std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
        server_.setThreadNum(4);
    }

    void start() { server_.start(); }

private:
    void onConnection(const TcpConnectionPtr &conn)
    {
        if (conn->connected())
        {
            LOG_INFO("HTTP connection from %s", conn->peerAddress().toIpPort().c_str());
        }
    }

    void onMessage(const TcpConnectionPtr &conn, Buffer *buf, Timestamp time)
    {
        std::string request = buf->retrieveAllAsString();
        LOG_INFO("HTTP request from %s:\n%s", 
                 conn->peerAddress().toIpPort().c_str(), request.c_str());
        
        // 解析HTTP请求
        std::string response = processRequest(request);
        
        // 发送HTTP响应
        conn->send(response);
        conn->shutdown();
    }

    std::string processRequest(const std::string &request)
    {
        // 简单的HTTP请求解析
        std::string method, path, version;
        std::istringstream iss(request);
        iss >> method >> path >> version;
        
        std::string body;
        int status_code = 200;
        std::string status_text = "OK";
        
        if (method == "GET")
        {
            if (path == "/")
            {
                body = "<html><body><h1>Welcome to mymuduo HTTP Server</h1>"
                       "<p>This is a simple HTTP server built with mymuduo.</p></body></html>";
            }
            else if (path == "/time")
            {
                time_t now = time(nullptr);
                body = "<html><body><h1>Current Time</h1>"
                       "<p>" + std::string(ctime(&now)) + "</p></body></html>";
            }
            else if (path == "/status")
            {
                body = "<html><body><h1>Server Status</h1>"
                       "<p>Server is running normally.</p></body></html>";
            }
            else
            {
                status_code = 404;
                status_text = "Not Found";
                body = "<html><body><h1>404 Not Found</h1>"
                       "<p>The requested URL was not found on this server.</p></body></html>";
            }
        }
        else
        {
            status_code = 405;
            status_text = "Method Not Allowed";
            body = "<html><body><h1>405 Method Not Allowed</h1></body></html>";
        }
        
        // 构建HTTP响应
        std::string response = "HTTP/1.1 " + std::to_string(status_code) + " " + status_text + "\r\n";
        response += "Content-Type: text/html; charset=UTF-8\r\n";
        response += "Content-Length: " + std::to_string(body.size()) + "\r\n";
        response += "Connection: close\r\n";
        response += "Server: mymuduo/1.0\r\n";
        response += "\r\n";
        response += body;
        
        return response;
    }

    EventLoop *loop_;
    TcpServer server_;
};

int main()
{
    EventLoop loop;
    InetAddress addr(8080);
    HttpServer server(&loop, addr, "HttpServer");
    
    LOG_INFO("HTTP Server started on port 8080");
    server.start();
    loop.loop();
    
    return 0;
}