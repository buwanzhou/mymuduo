# mymuduo

高性能C++网络库，基于Reactor模式实现。

## 特性

- 基于Reactor模式的事件驱动架构
- 非阻塞I/O，支持高并发连接
- 线程池模型，one loop per thread
- 简单易用的API接口
- 跨平台支持（Linux）

## 快速开始

### 依赖

- C++11或更高版本
- CMake 3.5+
- Linux操作系统（使用epoll）

### 构建

```bash
git clone https://github.com/buwanzhou/mymuduo.git
cd mymuduo
mkdir build && cd build
cmake ..
make
```

### 构建选项

```bash
# 调试版本
cmake -DCMAKE_BUILD_TYPE=Debug ..

# 发布版本
cmake -DCMAKE_BUILD_TYPE=Release ..

# 编译示例
make examples

# 编译测试
make tests

# 运行所有测试
make test
```

### 安装（可选）

```bash
sudo make install
```

这将把头文件安装到`/usr/include/mymuduo`，库文件安装到`/usr/lib`。

## 使用示例

### Echo服务器

```cpp
#include <mymuduo/TcpServer.h>
#include <mymuduo/Logger.h>
#include <string>
#include <functional>

class EchoServer
{
public:
    EchoServer(EventLoop *loop, const InetAddress &addr, const std::string &name)
        : server_(loop, addr, name), loop_(loop)
    {
        server_.setConnectionCallback(
            std::bind(&EchoServer::onConnection, this, std::placeholders::_1));
        server_.setMessageCallback(
            std::bind(&EchoServer::onMessage, this,
                      std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
        server_.setThreadNum(3);
    }

    void start() { server_.start(); }

private:
    void onConnection(const TcpConnectionPtr &conn)
    {
        if (conn->connected())
            LOG_INFO("Connection UP : %s", conn->peerAddress().toIpPort().c_str());
        else
            LOG_INFO("Connection DOWN : %s", conn->peerAddress().toIpPort().c_str());
    }

    void onMessage(const TcpConnectionPtr &conn, Buffer *buf, Timestamp time)
    {
        std::string msg = buf->retrieveAllAsString();
        conn->send(msg);
        conn->shutdown();
    }

    EventLoop *loop_;
    TcpServer server_;
};

int main()
{
    EventLoop loop;
    InetAddress addr(8000);
    EchoServer server(&loop, addr, "EchoServer-01");
    server.start();
    loop.loop();
    return 0;
}
```

编译并运行：

```bash
cd example
g++ -o testserver testserver.cc -I.. -L../lib -lmymuduo -lpthread -g
LD_LIBRARY_PATH=../lib ./testserver
```

测试：

```bash
echo "hello" | nc localhost 8000
# 输出：hello
```

## 目录结构

```
mymuduo/
├── Acceptor.cc/h          # 连接接收器
├── Buffer.cc/h            # 缓冲区
├── Channel.cc/h           # 通道，封装文件描述符和事件
├── CMakeLists.txt         # CMake构建文件
├── EventLoop.cc/h         # 事件循环
├── EventLoopThread.cc/h   # 事件循环线程
├── EventLoopThreadPool.cc/h # 事件循环线程池
├── InetAddress.cc/h       # 网络地址封装
├── Logger.cc/h            # 日志系统
├── Poller.cc/h            # 轮询器抽象基类
├── EPollPoller.cc/h       # epoll实现
├── Socket.cc/h            # socket封装
├── TcpConnection.cc/h     # TCP连接
├── TcpServer.cc/h         # TCP服务器
├── Thread.cc/h            # 线程封装
├── Timestamp.cc/h         # 时间戳
├── example/               # 示例程序
├── tests/                 # 测试代码
└── docs/                  # 文档
```

## API文档

核心类：

- `TcpServer`：TCP服务器类，用于创建服务器
- `EventLoop`：事件循环类，Reactor模式的核心
- `Channel`：通道类，封装文件描述符和事件回调
- `Buffer`：缓冲区类，用于数据读写
- `TcpConnection`：TCP连接类，表示一个客户端连接
- `Acceptor`：连接接收器，监听新连接
- `EventLoopThreadPool`：事件循环线程池

## 测试

### 运行单元测试

```bash
cd build
make tests  # 编译测试
ctest --verbose  # 运行所有测试
```

### 运行特定测试

```bash
# 运行Buffer测试
./tests/test_buffer

# 运行Channel测试
./tests/test_channel

# 运行TCP集成测试
./tests/test_tcp_communication
```

### 性能测试

```bash
cd tests/performance
./benchmark.sh
```

### 测试覆盖率（可选）

```bash
# 安装gcovr
sudo apt-get install gcovr

# 编译时添加覆盖率选项
cmake -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="--coverage" ..

# 运行测试后生成报告
gcovr -r . --html --html-details -o coverage.html
```

## 性能

- 支持数千并发连接
- 低延迟，高吞吐量
- 高效的内存使用

## 贡献

欢迎提交Issue和Pull Request。

## 许可证

待定。

## 致谢

本项目参考了muduo网络库的设计思想。