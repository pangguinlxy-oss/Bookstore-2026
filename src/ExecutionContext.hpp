#pragma once
#include <vector>
#include <optional>
#include "Parser.hpp"
#include "BookManager.hpp"
#include "AccountManager.hpp"
#include "LogManager.hpp"

struct LogInEntry{ 
    std::string userID;
    std::optional<int> selected = std::nullopt;// 选书时为选中书的文件偏移量，未选书时std::nullopt
    int privilege = 0;
};

struct ExecutionContext{ 
    std::vector<LogInEntry>& loginStack;
    Parser& parser_;
    BookManager& bookManager_;
    AccountManager& accountManager_;
    LogManager& logManager_;
    bool exitRequested = false;
    bool commandFailed = false;
};

