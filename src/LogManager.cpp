#include "LogManager.hpp"
#include <iostream>
#include <iomanip>
std::string LogManager::resultToString(OperationResult res){
    switch(res) {
        case OperationResult::Success:
            return "Success";
        case OperationResult::ParseError:
            return "ParseError";
        case OperationResult::ExecutionError:
            return "ExecutionError";
        default:
            return "UnKnown";
    }
}

std::string LogManager::typeToString(TradeType type){
    switch(type) {
        case TradeType::Expense:
            return "-";
        case TradeType::Income:
            return "+";
        default:
            return "UnKnown";
    }
}

void LogManager::addLog(const Log& log){
    operations.write(log);
    int sum = 0;
    operations.get_info(sum, 1);
    operations.write_info(sum + 1,1);
}

void LogManager::addFinanceRecord(const FinanceRecord& record){
    finance_.write(record);
    int sum = 0;
    finance_.get_info(sum,1);
    finance_.write_info(sum + 1,1);
}

void LogManager::printFinanceSum(std::optional<int> count){
    int total;
    finance_.get_info(total,1);
    if(total == 0){
        std::cout << "+ 0.00 - 0.00\n";
        return;
    }
    int cnt = (count? *count : total);
    if(cnt == 0) {
        std::cout << '\n';
        return;
    }
    if(cnt > total) throw OperationResult::ExecutionError;
    double income = 0.00;
    double expense = 0.00;
    unsigned long long offset = 0;
    FinanceRecord record;
    for(int i = total - cnt; i < total; i++){
        offset = i * sizeof(FinanceRecord) + sizeof(int);
        finance_.read(record, offset);
        if(record.type == TradeType::Expense) expense += record.amount;
        else income += record.amount;
    }
    std::cout << std::fixed << std::setprecision(2) << "+ " << income <<" - " << expense << '\n'; 
}

void LogManager::printAllLog(){
    std::cout << "Operations\n";
    int total_operations = 0;
    operations.get_info(total_operations, 1);
    unsigned long long offset = 0;
    Log log;
    std::cout << std::left << std::setw(32) << "UserID" << std::setw(12) << "Privilege" 
        << std::setw(22) << "Command" << std::setw(62) << "Target" << std::setw(22) << "OperationResult" <<'\n';
    for(int i = 0; i < total_operations; i++){
        offset = sizeof(int) + i * sizeof(Log);
        operations.read(log,offset);
        std::cout << std::left << std::setw(32) << log.operator_ << std::setw(12) << log.privilege 
            << std::setw(22) << log.command << std::setw(62) << log.target 
            << std::setw(22) << resultToString(log.result) << '\n';
    }
}

void LogManager::printAllFinance(){
    std::cout << "Finance\n";
    FinanceRecord record;
    int total_records = 0;
    finance_.get_info(total_records, 1);
    unsigned long long offset = 0;
    std::cout << std::left << std::setw(32) << "UserID"  << std::setw(5) << "Type" <<  std::setw(8) << "$" <<'\n';
    for(int i = 0; i < total_records; i++) {
        offset = sizeof(int) + i * sizeof(FinanceRecord);
        finance_.read(record,offset);
        std::cout << std::left << std::setw(32) << record.operator_ << std::setw(5) << typeToString(record.type) 
        << std::setw(8) << record.amount << '\n';
    }
}

void LogManager::printAllEmployee(){
    std::cout << "Employee\n";
    int total_operations = 0;
    operations.get_info(total_operations, 1);
    unsigned long long offset = 0;
    Log log;
    std::cout << std::left << std::setw(32) << "UserID"  << std::setw(22) << "Command" 
        << std::setw(62) << "Target" << std::setw(22) << "OperationResult" <<'\n';
    for(int i = 0; i < total_operations; i++){
        offset = sizeof(int) + i * sizeof(Log);
        operations.read(log,offset);
        if(log.privilege == 3) {
            std::cout << std::left << std::setw(32) << log.operator_  << std::setw(22) << log.command 
            << std::setw(62) << log.target  << std::setw(22) << resultToString(log.result) << '\n';
        }
    }
}