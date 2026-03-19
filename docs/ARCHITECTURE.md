# mymuduo 架构设计

## 总体架构

mymuduo是一个基于Reactor模式的高性能网络库，采用"one loop per thread"的线程模型。

```
┌─────────────────────────────────────────────────────────┐
│                    应用层 (Application)                  │
│  TcpServer, TcpConnection, Buffer, 用户业务逻辑         │
└─────────────────────────────────────────────────────────┘
                            │
┌─────────────────────────────────────────────────────────┐
│                    事件循环层 (EventLoop)                │
│  EventLoop, Channel, Poller, TimerQueue                │
└─────────────────────────────────────────────────────────┘
                            │
┌─────────────────────────────────────────────────────────┐
│                    网络I/O层 (Network I/O)               │
│  Socket, Acceptor, Connector, InetAddress              │
└─────────────────────────────────────────────────────────┘
                            │
┌─────────────────────────────────────────────────────────┘
│                    操作系统层 (OS)                       │
│  epoll, eventfd, timerfd, pthread                     │
└─────────────────────────────────────────────────────────┘
```

## 核心组件

### 1. EventLoop（事件循环）

EventLoop是Reactor模式的核心，负责事件的分发和处理。

**职责**：
- 运行事件循环，监听和分发事件
- 管理Channel的生命周期
- 处理异步任务队列
- 线程间通信（通过eventfd唤醒）

**关键机制**：
```cpp
while (!quit_) {
    // 1. 获取活跃事件
    activeChannels_.clear();
    pollReturnTime_ = poller_->poll(kPollTimeMs, &activeChannels_);
    
    // 2. 处理事件
    for (Channel* channel : activeChannels_) {
        channel->handleEvent(pollReturnTime_);
    }
    
    // 3. 执行待处理回调
    doPendingFunctors();
}
```

### 2. Channel（通道）

Channel封装了文件描述符和其感兴趣的事件，是事件处理的基本单元。

**职责**：
- 封装fd和事件（EPOLLIN, EPOLLOUT等）
- 注册事件回调函数
- 处理fd上的事件

**事件处理流程**：
```
事件触发 -> Poller返回 -> Channel::handleEvent() -> 调用回调函数
```

### 3. Poller（轮询器）

Poller是I/O多路复用的抽象基类，支持不同的实现。

**类层次**：
```
Poller (抽象基类)
    └── EPollPoller (epoll实现)
```

**关键接口**：
```cpp
virtual Timestamp poll(int timeoutMs, ChannelList* activeChannels) = 0;
virtual void updateChannel(Channel* channel) = 0;
virtual void removeChannel(Channel* channel) = 0;
```

### 4. TcpServer（TCP服务器）

TcpServer是服务器编程的主要接口，封装了服务器的创建和管理。

**内部组件**：
- Acceptor：监听新连接
- EventLoopThreadPool：IO线程池
- ConnectionMap：管理所有连接

**启动流程**：
```
1. 创建Acceptor，监听端口
2. 启动EventLoopThreadPool
3. 注册Acceptor到mainLoop
4. 开始事件循环
```

### 5. TcpConnection（TCP连接）

TcpConnection表示一个客户端连接，封装了连接的生命周期。

**生命周期**：
```
连接建立 -> 读事件 -> 解析数据 -> 业务处理 -> 发送响应 -> 连接关闭
```

**关键状态**：
- `connected_`：连接是否建立
- `highWaterMark_`：发送缓冲区高水位

### 6. Buffer（缓冲区）

Buffer提供高效的数据读写缓冲区，支持自动扩容。

**设计特点**：
- 预留空间（prependable）用于添加头部信息
- 自动扩容机制
- 支持直接从fd读取数据

**内存布局**：
```
| prependable | readable | writable |
|    8字节    |  数据区  |  可写区  |
```

## 线程模型

### One Loop Per Thread

每个线程运行一个EventLoop，负责一组连接的I/O事件。

```
Main Thread (Main EventLoop)
    ├── Acceptor (监听新连接)
    ├── TcpConnection 1
    └── TcpConnection 2

IO Thread 1 (Sub EventLoop)
    ├── TcpConnection 3
    ├── TcpConnection 4
    └── TcpConnection 5

IO Thread 2 (Sub EventLoop)
    ├── TcpConnection 6
    ├── TcpConnection 7
    └── TcpConnection 8
```

### 线程分配策略

新连接通过轮询算法分配给IO线程：
```cpp
// EventLoopThreadPool::getNextLoop()
if (!loops_.empty()) {
    loop = loops_[next_];
    ++next_;
    if (next_ >= loops_.size()) {
        next_ = 0;
    }
}
```

### 线程间通信

通过eventfd实现线程间唤醒：
```cpp
// 主线程唤醒IO线程处理新连接
void EventLoop::wakeup() {
    uint64_t one = 1;
    ssize_t n = ::write(wakeupFd_, &one, sizeof one);
}
```

## 事件处理流程

### 新连接建立

```
1. Acceptor监听到新连接
2. 创建socket，获取fd
3. 创建TcpConnection对象
4. 轮询选择一个Sub EventLoop
5. 将TcpConnection分配到Sub EventLoop
6. Sub EventLoop注册读事件
```

### 数据读取

```
1. epoll检测到读事件
2. Channel::handleEvent()被调用
3. 调用TcpConnection::handleRead()
4. 从socket读取数据到Buffer
5. 调用用户设置的messageCallback
```

### 数据发送

```
1. 用户调用TcpConnection::send()
2. 数据写入outputBuffer_
3. 如果outputBuffer_为空，直接write()
4. 否则注册写事件，等待可写时发送
5. 写事件触发，发送剩余数据
6. 数据发送完毕，调用writeCompleteCallback
```

## 设计模式应用

### 1. Reactor模式

- **Event Demultiplexer**：epoll
- **Event Handler**：Channel
- **Reactor**：EventLoop

### 2. Observer模式

- Channel观察事件变化
- 事件触发时通知回调函数

### 3. Factory模式

- Poller::newDefaultPoller()创建默认Poller

### 4. Singleton模式

- 每个线程最多一个EventLoop

## 性能优化

### 1. 零拷贝优化

- 使用`readv`分散读取，减少数据拷贝
- Buffer设计支持prependable，避免添加头部时的拷贝

### 2. 批量处理

- 一次poll返回多个活跃事件
- 批量处理事件，减少系统调用

### 3. 异步日志

- 使用异步日志，避免阻塞主线程

### 4. 内存池

- 对象池管理频繁创建销毁的对象

## 扩展性设计

### 1. 自定义协议

用户可以通过设置messageCallback实现自定义协议解析。

### 2. 自定义线程池

可以通过继承EventLoopThreadPool实现自定义的线程分配策略。

### 3. 自定义Poller

可以继承Poller实现不同的I/O多路复用机制（如kqueue）。

## 已知限制

1. **平台限制**：目前只支持Linux（使用epoll）
2. **协议支持**：只支持TCP，不支持UDP
3. **SSL/TLS**：不支持加密连接
4. **定时器**：定时器功能有限

## 未来扩展方向

1. 支持UDP协议
2. 支持SSL/TLS加密
3. 支持Windows平台（使用IOCP）
4. 添加HTTP协议支持
5. 添加连接池支持