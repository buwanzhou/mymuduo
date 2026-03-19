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

## 示例程序

项目包含多个示例程序，展示不同功能：

### 1. Echo服务器（基本示例）
```bash
cd build
./example/example_testserver
# 测试：echo "hello" | nc localhost 8000
```

### 2. HTTP服务器
```bash
cd build
./example/example_httpserver
# 访问：http://localhost:8080/
```

### 3. 聊天服务器
```bash
cd build
./example/example_chatserver
# 使用多个终端连接：nc localhost 9000
```

### 4. 性能测试服务器
```bash
cd build
./example/example_benchmark
# 使用：echo "test" | nc localhost 9999
```

### 5. TCP客户端
```bash
cd build
./example/example_tcpclient 127.0.0.1 8000
# 连接到echo服务器并发送消息
```

### 编译示例

```bash
cd build
make examples  # 编译所有示例
```

### 示例代码

更多示例代码请查看 `example/` 目录。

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