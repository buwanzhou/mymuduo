# mymuduo API文档

## 核心类

### EventLoop

事件循环类，Reactor模式的核心组件。

```cpp
class EventLoop : noncopyable {
public:
    using Functor = std::function<void()>;
    
    EventLoop();
    ~EventLoop();
    
    // 开启事件循环
    void loop();
    // 退出事件循环
    void quit();
    
    // 获取poller返回时间
    Timestamp pollReturnTime() const;
    
    // 在当前loop中执行回调
    void runInLoop(Functor cb);
    // 把回调放入队列，唤醒loop线程执行
    void queueInLoop(Functor cb);
    
    // 唤醒loop线程
    void wakeup();
    
    // Channel管理
    void updateChannel(Channel *channel);
    void removeChannel(Channel *channel);
    bool hasChannel(Channel *channel);
    
    // 判断是否在loop线程中
    bool isInLoopThread() const;
};
```

**使用模式**：
```cpp
EventLoop loop;
// 添加事件处理
loop.updateChannel(&channel);
// 启动事件循环
loop.loop();
```

### TcpServer

TCP服务器类，用于创建服务器应用。

```cpp
class TcpServer : noncopyable {
public:
    using ThreadInitCallback = std::function<void(EventLoop*)>;
    
    enum Option {
        kNoReusePort,
        kReusePort,
    };
    
    TcpServer(EventLoop *loop,
              const InetAddress &listenAddr,
              const std::string &nameArg,
              Option option = kNoReusePort);
    ~TcpServer();
    
    // 设置回调函数
    void setConnectionCallback(const ConnectionCallback &cb);
    void setMessageCallback(const MessageCallback &cb);
    void setWriteCompleteCallback(const WriteCompleteCallback &cb);
    void setThreadInitcallback(const ThreadInitCallback &cb);
    
    // 设置线程数量
    void setThreadNum(int numThreads);
    
    // 开启服务器监听
    void start();
};
```

**使用示例**：
```cpp
EventLoop loop;
InetAddress addr(8080);
TcpServer server(&loop, addr, "MyServer");

server.setConnectionCallback([](const TcpConnectionPtr& conn) {
    // 处理连接
});

server.setMessageCallback([](const TcpConnectionPtr& conn, Buffer* buf, Timestamp time) {
    // 处理消息
});

server.setThreadNum(4);
server.start();
loop.loop();
```

### Channel

通道类，封装文件描述符和事件回调。

```cpp
class Channel : noncopyable {
public:
    using EventCallback = std::function<void()>;
    using ReadEventCallback = std::function<void(Timestamp)>;
    
    Channel(EventLoop *loop, int fd);
    ~Channel();
    
    // 事件处理
    void handleEvent(Timestamp receiveTime);
    
    // 设置回调函数
    void setReadCallback(ReadEventCallback cb);
    void setWriteCallback(EventCallback cb);
    void setCloseCallback(EventCallback cb);
    void setErrorCallback(EventCallback cb);
    
    // 获取fd
    int fd() const;
    int events() const;
    void set_revents(int revt);
    
    // 设置事件状态
    void enableReading();
    void disableReading();
    void enableWriting();
    void disableWriting();
    void disableAll();
    
    // 查询事件状态
    bool isNoneEvent() const;
    bool isWriting() const;
    bool isReading() const;
    
    // 绑定到shared_ptr
    void tie(const std::shared_ptr<void>&);
};
```

### Buffer

缓冲区类，用于网络数据的读写。

```cpp
class Buffer {
public:
    static const size_t kCheapPrepend = 8;
    static const size_t kInitialSize = 1024;
    
    Buffer(size_t initialSize = kInitialSize);
    
    // 可读字节数
    size_t readableBytes() const;
    // 可写字节数
    size_t writableBytes() const;
    // 前面可prepend字节数
    size_t prependableBytes() const;
    
    // 返回可读位置指针
    const char* peek() const;
    
    // 读取数据
    void retrieve(size_t len);
    void retrieveUntil(const char* end);
    void retrieveAll();
    std::string retrieveAllAsString();
    std::string retrieveAsString(size_t len);
    
    // 写入数据
    void append(const char* data, size_t len);
    void append(const std::string& str);
    
    // 确保有足够写空间
    void ensureWritableBytes(size_t len);
    
    // 从fd读取数据
    ssize_t readFd(int fd, int* savedErrno);
};
```

### TcpConnection

TCP连接类，表示一个客户端连接。

```cpp
class TcpConnection : noncopyable, 
                     public std::enable_shared_from_this<TcpConnection> {
public:
    TcpConnection(EventLoop *loop,
                  const std::string &name,
                  int sockfd,
                  const InetAddress &localAddr,
                  const InetAddress &peerAddr);
    ~TcpConnection();
    
    // 获取信息
    EventLoop* getLoop() const;
    const std::string& name() const;
    const InetAddress& localAddress() const;
    const InetAddress& peerAddress() const;
    bool connected() const;
    
    // 发送数据
    void send(const std::string &message);
    void send(const void *message, int len);
    void send(Buffer *message);
    
    // 关闭连接
    void shutdown();
    
    // 强制关闭
    void forceClose();
    
    // 设置回调函数
    void setConnectionCallback(const ConnectionCallback &cb);
    void setMessageCallback(const MessageCallback &cb);
    void setWriteCompleteCallback(const WriteCompleteCallback &cb);
    void setCloseCallback(const CloseCallback &cb);
    void setHighWaterMarkCallback(const HighWaterMarkCallback &cb, size_t highWaterMark);
    
    // 获取缓冲区
    Buffer* inputBuffer();
    Buffer* outputBuffer();
    
    // 连接建立和销毁
    void connectEstablished();
    void connectDestroyed();
};
```

### InetAddress

网络地址封装类。

```cpp
class InetAddress {
public:
    // 通过IP和端口构造
    explicit InetAddress(uint16_t port = 0, std::string ip = "127.0.0.1");
    
    // 通过sockaddr_in构造
    explicit InetAddress(const struct sockaddr_in &addr);
    
    // 获取信息
    std::string toIp() const;
    std::string toIpPort() const;
    uint16_t toPort() const;
    
    // 获取sockaddr
    const struct sockaddr_in* getSockAddr() const;
    void setSockAddr(const struct sockaddr_in &addr);
};
```

## 回调函数类型

```cpp
using ConnectionCallback = std::function<void(const TcpConnectionPtr&)>;
using CloseCallback = std::function<void(const TcpConnectionPtr&)>;
using WriteCompleteCallback = std::function<void(const TcpConnectionPtr&)>;
using HighWaterMarkCallback = std::function<void(const TcpConnectionPtr&, size_t)>;
using MessageCallback = std::function<void(const TcpConnectionPtr&, Buffer*, Timestamp)>;
```

## 使用模式

### 基本服务器模式

```cpp
#include <mymuduo/TcpServer.h>
#include <mymuduo/EventLoop.h>

int main() {
    EventLoop loop;
    InetAddress addr(8080);
    TcpServer server(&loop, addr, "Server");
    
    server.setConnectionCallback([](const TcpConnectionPtr& conn) {
        if (conn->connected()) {
            printf("Connection from %s\n", conn->peerAddress().toIpPort().c_str());
        }
    });
    
    server.setMessageCallback([](const TcpConnectionPtr& conn, Buffer* buf, Timestamp time) {
        std::string msg = buf->retrieveAllAsString();
        conn->send(msg);  // echo
    });
    
    server.start();
    loop.loop();
    return 0;
}
```

### 多线程模式

```cpp
EventLoop loop;
InetAddress addr(8080);
TcpServer server(&loop, addr, "MultiThreadServer");

// 设置4个IO线程
server.setThreadNum(4);

// 线程初始化回调
server.setThreadInitcallback([](EventLoop* subLoop) {
    printf("Thread started\n");
});

server.start();
loop.loop();
```

## 注意事项

1. **线程安全**：EventLoop不是线程安全的，必须在创建它的线程中使用
2. **生命周期管理**：使用智能指针管理TcpConnection的生命周期
3. **回调函数**：回调函数应该快速返回，避免阻塞事件循环
4. **缓冲区管理**：及时消费Buffer中的数据，避免内存占用过大

## 性能优化建议

1. 合理设置线程数量（通常为CPU核心数）
2. 使用writeCompleteCallback避免发送缓冲区溢出
3. 对于大量小数据，考虑批量发送
4. 使用高水位回调监控发送缓冲区大小