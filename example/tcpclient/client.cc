#include <mymuduo/InetAddress.h>
#include <mymuduo/Socket.h>
#include <mymuduo/Logger.h>
#include <mymuduo/Buffer.h>
#include <string>
#include <iostream>
#include <functional>
#include <unistd.h>

class SimpleTcpClient
{
public:
    SimpleTcpClient(const std::string &ip, uint16_t port)
        : serverAddr_(port, ip)
    {
        sockfd_ = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
        if (sockfd_ < 0)
        {
            LOG_FATAL("Failed to create socket");
        }
    }

    ~SimpleTcpClient()
    {
        if (sockfd_ >= 0)
        {
            ::close(sockfd_);
        }
    }

    bool connect()
    {
        int ret = ::connect(sockfd_, (struct sockaddr *)serverAddr_.getSockAddr(), sizeof(struct sockaddr_in));
        if (ret < 0)
        {
            if (errno == EINPROGRESS)
            {
                // 非阻塞连接正在进行中
                LOG_INFO("Connection in progress...");
                return true;
            }
            else
            {
                LOG_ERROR("Connection failed: %d", errno);
                return false;
            }
        }
        LOG_INFO("Connected to %s", serverAddr_.toIpPort().c_str());
        return true;
    }

    void send(const std::string &message)
    {
        ssize_t written = ::write(sockfd_, message.c_str(), message.size());
        if (written < 0)
        {
            LOG_ERROR("Send failed: %d", errno);
        }
        else
        {
            LOG_INFO("Sent %zd bytes", written);
        }
    }

    std::string receive()
    {
        char buffer[4096];
        ssize_t n = ::read(sockfd_, buffer, sizeof(buffer) - 1);
        if (n > 0)
        {
            buffer[n] = '\0';
            return std::string(buffer, n);
        }
        else if (n == 0)
        {
            LOG_INFO("Connection closed by server");
        }
        else
        {
            if (errno != EAGAIN && errno != EWOULDBLOCK)
            {
                LOG_ERROR("Receive failed: %d", errno);
            }
        }
        return "";
    }

    void close()
    {
        if (sockfd_ >= 0)
        {
            ::close(sockfd_);
            sockfd_ = -1;
        }
    }

private:
    int sockfd_;
    InetAddress serverAddr_;
};

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cout << "Usage: " << argv[0] << " <ip> <port>" << std::endl;
        std::cout << "Example: " << argv[0] << " 127.0.0.1 8000" << std::endl;
        return 1;
    }

    std::string ip = argv[1];
    uint16_t port = static_cast<uint16_t>(std::stoi(argv[2]));

    SimpleTcpClient client(ip, port);
    if (!client.connect())
    {
        LOG_ERROR("Failed to connect to server");
        return 1;
    }

    std::cout << "Connected to " << ip << ":" << port << std::endl;
    std::cout << "Type messages (type 'quit' to exit):" << std::endl;

    std::string line;
    while (std::getline(std::cin, line))
    {
        if (line == "quit")
        {
            break;
        }

        client.send(line + "\n");
        std::string response = client.receive();
        if (!response.empty())
        {
            std::cout << "Server: " << response;
        }
    }

    client.close();
    return 0;
}