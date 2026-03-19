#include "../test_framework.h"
#include "../../Buffer.h"
#include <string>
#include <cstring>

TEST(BufferTest, InitialState) {
    Buffer buf;
    ASSERT_EQ(buf.readableBytes(), 0);
    ASSERT_EQ(buf.writableBytes(), Buffer::kInitialSize);
    ASSERT_EQ(buf.prependableBytes(), Buffer::kCheapPrepend);
}

TEST(BufferTest, AppendAndRetrieve) {
    Buffer buf;
    std::string data = "Hello, World!";
    buf.append(data);
    
    ASSERT_EQ(buf.readableBytes(), data.size());
    ASSERT_EQ(buf.writableBytes(), Buffer::kInitialSize - data.size());
    
    std::string retrieved = buf.retrieveAllAsString();
    ASSERT_EQ(retrieved, data);
    ASSERT_EQ(buf.readableBytes(), 0);
}

TEST(BufferTest, Prepend) {
    Buffer buf;
    std::string data = "World!";
    buf.append(data);
    
    std::string prepend = "Hello, ";
    buf.prepend(prepend.c_str(), prepend.size());
    
    ASSERT_EQ(buf.readableBytes(), prepend.size() + data.size());
    
    std::string retrieved = buf.retrieveAllAsString();
    ASSERT_EQ(retrieved, "Hello, World!");
}

TEST(BufferTest, AutoExpand) {
    Buffer buf(16);  // 小初始大小
    
    // 写入大量数据，触发自动扩容
    std::string large_data(1000, 'X');
    buf.append(large_data);
    
    ASSERT_EQ(buf.readableBytes(), large_data.size());
    ASSERT_TRUE(buf.writableBytes() >= 0);
    
    std::string retrieved = buf.retrieveAllAsString();
    ASSERT_EQ(retrieved, large_data);
}

TEST(BufferTest, MultipleAppends) {
    Buffer buf;
    
    buf.append("Hello");
    buf.append(", ");
    buf.append("World");
    buf.append("!");
    
    ASSERT_EQ(buf.readableBytes(), 13);
    
    std::string retrieved = buf.retrieveAllAsString();
    ASSERT_EQ(retrieved, "Hello, World!");
}

TEST(BufferTest, PartialRetrieve) {
    Buffer buf;
    std::string data = "Hello, World!";
    buf.append(data);
    
    // 只读取部分数据
    std::string part1 = buf.retrieveAsString(5);
    ASSERT_EQ(part1, "Hello");
    ASSERT_EQ(buf.readableBytes(), data.size() - 5);
    
    // 读取剩余数据
    std::string part2 = buf.retrieveAllAsString();
    ASSERT_EQ(part2, ", World!");
}

TEST(BufferTest, EmptyRetrieve) {
    Buffer buf;
    
    // 从空缓冲区读取
    std::string retrieved = buf.retrieveAllAsString();
    ASSERT_EQ(retrieved, "");
    ASSERT_EQ(buf.readableBytes(), 0);
}

TEST(BufferTest, WriteToBuffer) {
    Buffer buf;
    
    // 模拟写入数据到可写区域
    buf.ensureWriteableBytes(100);
    ASSERT_TRUE(buf.writableBytes() >= 100);
    
    // 写入一些数据
    char* write_ptr = buf.beginWrite();
    std::string data = "Test data";
    std::memcpy(write_ptr, data.c_str(), data.size());
    buf.hasWritten(data.size());
    
    ASSERT_EQ(buf.readableBytes(), data.size());
    std::string retrieved = buf.retrieveAllAsString();
    ASSERT_EQ(retrieved, data);
}

// 运行所有测试
int main() {
    return test::run_all_tests();
}