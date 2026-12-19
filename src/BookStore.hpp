# pragma once
#include "ExecutionContext.hpp"


class BookStore{
private:
    std::vector<LogInEntry> loginStack;
    Parser parser_;
    BookManager bookManager_;
    AccountManager accountManager_;
    LogManager logManager_;
public:
    //准备数据文件，逐行读取命令，直到收到退出指令或读到 EOF。
    void run();
    void openAll();
    void initBookStore();
};