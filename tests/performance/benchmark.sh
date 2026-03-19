#!/bin/bash

# mymuduo 性能测试脚本

set -e

echo "=== mymuduo 性能测试 ==="
echo ""

# 检查是否已构建
if [ ! -f "../lib/libmymuduo.so" ]; then
    echo "错误: 请先构建项目"
    echo "运行: mkdir build && cd build && cmake .. && make"
    exit 1
fi

# 设置库路径
export LD_LIBRARY_PATH=../lib

echo "1. 编译性能测试服务器..."
cd ../build
make example_benchmark

echo ""
echo "2. 启动性能测试服务器..."
./example/example_benchmark &
SERVER_PID=$!

# 等待服务器启动
sleep 2

echo ""
echo "3. 运行性能测试..."
echo ""

# 使用简单的nc进行基本测试
echo "基本功能测试:"
echo "测试1: 单次发送"
echo "hello" | nc localhost 9999 &
sleep 1

echo "测试2: 连续发送10次"
for i in {1..10}; do
    echo "message $i" | nc localhost 9999 &
done
sleep 2

echo ""
echo "4. 使用更专业的工具进行压力测试 (如果可用):"
echo ""

# 检查是否有wrk
if command -v wrk &> /dev/null; then
    echo "使用wrk进行HTTP压力测试 (如果httpserver正在运行):"
    echo "wrk -t4 -c100 -d10s http://localhost:8080/"
else
    echo "wrk未安装，跳过HTTP压力测试"
    echo "安装命令: sudo apt-get install wrk"
fi

echo ""
echo "5. 使用ab进行HTTP压力测试 (如果httpserver正在运行):"
if command -v ab &> /dev/null; then
    echo "ab -n 1000 -c 10 http://localhost:8080/"
else
    echo "ab未安装，跳过HTTP压力测试"
    echo "安装命令: sudo apt-get install apache2-utils"
fi

echo ""
echo "6. 使用netperf进行TCP性能测试 (如果已安装):"
if command -v netperf &> /dev/null; then
    echo "netperf -H localhost -p 9999 -t TCP_RR"
else
    echo "netperf未安装，跳过TCP性能测试"
    echo "安装命令: sudo apt-get install netperf"
fi

echo ""
echo "7. 手动测试建议:"
echo "   a. 启动echo服务器: ./example/example_testserver"
echo "   b. 使用多个终端运行: while true; do echo 'test' | nc localhost 8000; done"
echo "   c. 监控系统资源: top, htop, nmon"
echo "   d. 监控网络连接: netstat -an | grep 8000"
echo "   e. 监控系统调用: strace -p <pid>"

echo ""
echo "8. 性能指标监控:"
echo "   - 吞吐量: 每秒处理的消息数"
echo "   - 延迟: 消息往返时间"
echo "   - 并发连接数: 同时保持的连接数"
echo "   - CPU使用率: 服务器CPU占用"
echo "   - 内存使用: 服务器内存占用"

# 清理
echo ""
echo "清理..."
kill $SERVER_PID 2>/dev/null || true

echo ""
echo "=== 性能测试完成 ==="