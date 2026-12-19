#pragma once
#include <optional>
#include <string>
#include "LogManager.hpp"
struct ExecutionContext;
class Statement{
    //statement的基类
private:
    std::string command;

protected:
    explicit Statement(std::string cmd);
public:
    Statement() = default;
    virtual ~Statement() = default;
    //根据不同指令类型，检查操作是否合法（不合法则抛出异常），合法则执行操作，Manager状态通过参数传入
    virtual void execute(ExecutionContext& context) = 0;
    virtual void fillLog(Log& log) const = 0;
};

class QuitStmt : public Statement {
public:
    QuitStmt();
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;
};

class ExitStmt : public Statement {
public:
    ExitStmt();
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;
};

class SuStmt : public Statement {
public:
    SuStmt(std::string userID, std::optional<std::string> password);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    std::string UserID;
    std::optional<std::string> Password;
};

class LogoutStmt : public Statement {
public:
    LogoutStmt();
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;
};

class RegisterStmt : public Statement {
public:
    RegisterStmt(std::string userID, std::string password, std::string username);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    std::string UserID;
    std::string Password;
    std::string Username;
};

class PasswdStmt : public Statement {
public:
    PasswdStmt(
        std::string userID,
        std::optional<std::string> currentPassword,
        std::string newPassword);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    std::string UserID;
    std::optional<std::string> CurrentPassword;
    std::string NewPassword;
};

class UseraddStmt : public Statement {
public:
    UseraddStmt(std::string userID, std::string password, int privilege, std::string username);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    std::string UserID;
    std::string Password;
    int Privilege;
    std::string Username;
};

class DeleteStmt : public Statement {
public:
    explicit DeleteStmt(std::string userID);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    std::string UserID;
};

class ShowStmt : public Statement {
public:
    ShowStmt(
        std::optional<std::string> isbn,
        std::optional<std::string> bookName,
        std::optional<std::string> author,
        std::optional<std::string> keyword);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    std::optional<std::string> ISBN;
    std::optional<std::string> BookName;
    std::optional<std::string> Author;
    std::optional<std::string> Keyword;
};

class BuyStmt : public Statement {
public:
    BuyStmt(std::string isbn, int quantity);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    std::string ISBN;
    int Quantity;
};

class SelectStmt : public Statement {
public:
    explicit SelectStmt(std::string isbn);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    std::string ISBN;
};

class ModifyStmt : public Statement {
public:
    ModifyStmt(
        std::optional<std::string> isbn,
        std::optional<std::string> bookName,
        std::optional<std::string> author,
        std::optional<std::string> keyword,
        std::optional<double> price);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    std::optional<std::string> ISBN;
    std::optional<std::string> BookName;
    std::optional<std::string> Author;
    std::optional<std::string> Keyword;
    std::optional<double> Price;
};

class ImportStmt : public Statement {
public:
    ImportStmt(int quantity, double totalCost);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    int Quantity;
    double TotalCost;
};

class ShowFinanceStmt : public Statement {
public:
    explicit ShowFinanceStmt(std::optional<int> count);
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;

private:
    std::optional<int> Count;
};

class LogStmt : public Statement {
public:
    LogStmt();
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;
};

class ReportFinanceStmt : public Statement {
public:
    ReportFinanceStmt();
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;
};

class ReportEmployeeStmt : public Statement {
public:
    ReportEmployeeStmt();
    void execute(ExecutionContext& context) override;
    void fillLog(Log& log) const override;
};
