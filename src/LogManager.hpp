#pragma once
#include <cstdint>
#include "storage/MemoryRiver.hpp"
#include <optional>

enum class TradeType: std::uint8_t {
    Income,
    Expense
};

struct FinanceRecord{
    TradeType type;
    double amount;
    char operator_[31];
};

enum class OperationResult: std::uint8_t {
    Success,
    ParseError,
    ExecutionError
};

struct Log{
    char operator_[31];//操作者的userID
    int privilege;
    char command[21];
    char target[61];
    OperationResult result;
};

class LogManager{
private:
    MemoryRiver<FinanceRecord> finance_; //文件头预留一个int，保存总交易笔数
    MemoryRiver<Log> operations;
    static std::string resultToString(OperationResult res);
    static std::string typeToString(TradeType type);
    int operations_cnt;
    int finance_cnt;
public:
    LogManager():finance_("finance.dat"),operations("operations.dat"){}
    ~LogManager(){
        operations.write_info(operations_cnt, 1);
        finance_.write_info(finance_cnt, 1);
    }
    void openLogManager(){
        finance_.open();
        operations.open();
        finance_.get_info(finance_cnt, 1);
        operations.get_info(operations_cnt, 1);
    }
    void initLogManager(){
        finance_.initialise();
        operations.initialise();
        operations_cnt = 0;
        finance_cnt = 0;
    }
    void addLog(const Log&);
    void addFinanceRecord(const FinanceRecord&);
    void printFinanceSum(std::optional<int>);
    void printAllLog();
    void printAllFinance();
    void printAllEmployee();
};