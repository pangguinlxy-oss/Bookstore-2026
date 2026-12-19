#pragma once
#include "Statement.hpp"
#include <iosfwd> //流类型前置声明头文件
#include <memory>
#include <string>
class Parser{
private:
    static std::unique_ptr<Statement> parseQuit(std::istringstream& input);
    static std::unique_ptr<Statement> parseExit(std::istringstream& input);
    static std::unique_ptr<Statement> parseSu(std::istringstream& input);
    static std::unique_ptr<Statement> parseLogout(std::istringstream& input);
    static std::unique_ptr<Statement> parseRegister(std::istringstream& input);
    static std::unique_ptr<Statement> parsePasswd(std::istringstream& input);
    static std::unique_ptr<Statement> parseUserAdd(std::istringstream& input);
    static std::unique_ptr<Statement> parseDelete(std::istringstream& input);
    static std::unique_ptr<Statement> parseShow(std::istringstream& input);
    static std::unique_ptr<Statement> parseBuy(std::istringstream& input);
    static std::unique_ptr<Statement> parseSelect(std::istringstream& input);
    static std::unique_ptr<Statement> parseModify(std::istringstream& input);
    static std::unique_ptr<Statement> parseImport(std::istringstream& input);
    static std::unique_ptr<Statement> parseLog(std::istringstream& input);
    static std::unique_ptr<Statement> parseReport(std::istringstream& input);
    static std::unique_ptr<Statement> parseReportFinance(std::istringstream& input);
    static std::unique_ptr<Statement> parseReportEmployee(std::istringstream& input);
    //也可以检查[Password], [CurrentPassword], [NewPassword],不成功直接抛出异常
    static void check_userID(const std::string&); 
    static void  check_userName(const std::string&);
    //成功直接转为int，不成功则抛出异常
    static int parse_privilege(const std::string&);
    static void check_isbn(const std::string&);
    //也可以检查author 和 keyword
    static void check_bookName(const std::string&);
    static int parse_quantity(const std::string&);
    static int parse_count(const std::string&);
    //检查keyword是否重复以及是否唯一
    static bool check_keyWord(const std::string&);
    //检查keyword是否重复，可以有多个关键词
    static bool check_keyWords(const std::string&);
    static double parse_price(const std::string&);
    static double parse_totalCost(const std::string&);

public:
    //读入字符串，参数格式错误则抛出异常，正确则构建对应命令的Statement
    std::unique_ptr<Statement> parseLine(const std::string& line);
};
