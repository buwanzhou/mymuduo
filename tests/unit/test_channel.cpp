#include "../test_framework.h"
#include "../../Channel.h"
#include "../../EventLoop.h"
#include <functional>
#include <atomic>
#include <sys/epoll.h>

TEST(ChannelTest, InitialState) {
    EventLoop loop;
    int pipefd[2];
    pipe(pipefd);
    
    Channel channel(&loop, pipefd[0]);
    
    ASSERT_EQ(channel.fd(), pipefd[0]);
    ASSERT_TRUE(channel.isNoneEvent());
    ASSERT_FALSE(channel.isReading());
    ASSERT_FALSE(channel.isWriting());
    
    close(pipefd[0]);
    close(pipefd[1]);
}

TEST(ChannelTest, EnableDisableReading) {
    EventLoop loop;
    int pipefd[2];
    pipe(pipefd);
    
    Channel channel(&loop, pipefd[0]);
    
    channel.enableReading();
    ASSERT_TRUE(channel.isReading());
    ASSERT_FALSE(channel.isNoneEvent());
    
    channel.disableReading();
    ASSERT_FALSE(channel.isReading());
    ASSERT_TRUE(channel.isNoneEvent());
    
    close(pipefd[0]);
    close(pipefd[1]);
}

TEST(ChannelTest, EnableDisableWriting) {
    EventLoop loop;
    int pipefd[2];
    pipe(pipefd);
    
    Channel channel(&loop, pipefd[0]);
    
    channel.enableWriting();
    ASSERT_TRUE(channel.isWriting());
    ASSERT_FALSE(channel.isNoneEvent());
    
    channel.disableWriting();
    ASSERT_FALSE(channel.isWriting());
    ASSERT_TRUE(channel.isNoneEvent());
    
    close(pipefd[0]);
    close(pipefd[1]);
}

TEST(ChannelTest, MultipleEvents) {
    EventLoop loop;
    int pipefd[2];
    pipe(pipefd);
    
    Channel channel(&loop, pipefd[0]);
    
    channel.enableReading();
    channel.enableWriting();
    
    ASSERT_TRUE(channel.isReading());
    ASSERT_TRUE(channel.isWriting());
    ASSERT_FALSE(channel.isNoneEvent());
    
    channel.disableAll();
    ASSERT_TRUE(channel.isNoneEvent());
    ASSERT_FALSE(channel.isReading());
    ASSERT_FALSE(channel.isWriting());
    
    close(pipefd[0]);
    close(pipefd[1]);
}

TEST(ChannelTest, Callbacks) {
    EventLoop loop;
    int pipefd[2];
    pipe(pipefd);
    
    Channel channel(&loop, pipefd[0]);
    
    std::atomic<bool> read_callback_called{false};
    std::atomic<bool> write_callback_called{false};
    std::atomic<bool> close_callback_called{false};
    std::atomic<bool> error_callback_called{false};
    
    channel.setReadCallback([&](Timestamp) { read_callback_called = true; });
    channel.setWriteCallback([&]() { write_callback_called = true; });
    channel.setCloseCallback([&]() { close_callback_called = true; });
    channel.setErrorCallback([&]() { error_callback_called = true; });
    
    // 注意：这里只是设置回调，实际触发需要事件循环运行
    // 这里只测试回调设置是否正确
    
    close(pipefd[0]);
    close(pipefd[1]);
}

TEST(ChannelTest, SetRevents) {
    EventLoop loop;
    int pipefd[2];
    pipe(pipefd);
    
    Channel channel(&loop, pipefd[0]);
    
    // 设置返回的事件
    channel.set_revents(EPOLLIN);
    // 注意：revents_是私有成员，无法直接测试
    // 这里只测试函数调用不崩溃
    
    close(pipefd[0]);
    close(pipefd[1]);
}

// 运行所有测试
int main() {
    return test::run_all_tests();
}