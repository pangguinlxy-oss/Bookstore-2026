#include "Statement.hpp"
#include "ExecutionContext.hpp"
#include "LogManager.hpp"
#include <string>
#include <utility>
#include <algorithm>
#include <iostream>

Statement::Statement(std::string cmd) : command(std::move(cmd)) {}

QuitStmt::QuitStmt() : Statement("quit") {}

ExitStmt::ExitStmt() : Statement("exit") {}   

SuStmt::SuStmt(std::string userID, std::optional<std::string> password)
    : Statement("su"),
        UserID(std::move(userID)),
        Password(std::move(password)) {}

LogoutStmt::LogoutStmt() : Statement("logout") {}

RegisterStmt::RegisterStmt(std::string userID, std::string password, std::string username)
    : Statement("register"),
        UserID(std::move(userID)),
        Password(std::move(password)),
        Username(std::move(username)) {}

PasswdStmt::PasswdStmt(
    std::string userID,
    std::optional<std::string> currentPassword,
    std::string newPassword)
    : Statement("passwd"),
        UserID(std::move(userID)),
        CurrentPassword(std::move(currentPassword)),
        NewPassword(std::move(newPassword)) {}

UseraddStmt::UseraddStmt(
    std::string userID,
    std::string password,
    int privilege,
    std::string username)
    : Statement("useradd"),
        UserID(std::move(userID)),
        Password(std::move(password)),
        Privilege(privilege),
        Username(std::move(username)) {}

DeleteStmt::DeleteStmt(std::string userID)
    : Statement("delete"),
        UserID(std::move(userID)) {}

ShowStmt::ShowStmt(
    std::optional<std::string> isbn,
    std::optional<std::string> bookName,
    std::optional<std::string> author,
    std::optional<std::string> keyword)
    : Statement("show"),
        ISBN(std::move(isbn)),
        BookName(std::move(bookName)),
        Author(std::move(author)),
        Keyword(std::move(keyword)) {}

BuyStmt::BuyStmt(std::string isbn, int quantity)
    : Statement("buy"),
        ISBN(std::move(isbn)),
        Quantity(quantity) {}

SelectStmt::SelectStmt(std::string isbn)
    : Statement("select"),
        ISBN(std::move(isbn)) {}

ModifyStmt::ModifyStmt(
    std::optional<std::string> isbn,
    std::optional<std::string> bookName,
    std::optional<std::string> author,
    std::optional<std::string> keyword,
    std::optional<double> price)
    : Statement("modify"),
        ISBN(std::move(isbn)),
        BookName(std::move(bookName)),
        Author(std::move(author)),
        Keyword(std::move(keyword)),
        Price(price) {}

ImportStmt::ImportStmt(int quantity, double totalCost)
    : Statement("import"),
        Quantity(quantity),
        TotalCost(totalCost) {}

ShowFinanceStmt::ShowFinanceStmt(std::optional<int> count)
    : Statement("show finance"),
        Count(count) {}

LogStmt::LogStmt() : Statement("log") {}

ReportFinanceStmt::ReportFinanceStmt() : Statement("report finance") {}

ReportEmployeeStmt::ReportEmployeeStmt() : Statement("report employee") {}

void QuitStmt::execute(ExecutionContext& context) {
    context.exitRequested = true;
}

void ExitStmt::execute(ExecutionContext& context) {
    context.exitRequested = true;
}

void SuStmt::execute(ExecutionContext& context) {
    if(context.accountManager_.findAccount(UserID) == -1) throw OperationResult::ExecutionError;
    int cur_privilege = 0;
    if(!context.loginStack.empty()) {
        cur_privilege = context.accountManager_.getPrivilege(context.loginStack.back().userID);
    }
    if(Password == std::nullopt){
        int target_privilege = context.accountManager_.getPrivilege(UserID);
        if(cur_privilege > target_privilege) {
            context.loginStack.push_back(LogInEntry{UserID,std::nullopt});
            return;
        }
        else throw OperationResult::ExecutionError;
    }
    else{
        if(Password != context.accountManager_.getPassword(UserID)) throw OperationResult::ExecutionError;
        context.loginStack.push_back(LogInEntry{UserID,std::nullopt});
    }
}

void LogoutStmt::execute(ExecutionContext& context) {
    if(context.loginStack.empty()) throw OperationResult::ExecutionError;
    std::string currentUser = context.loginStack.back().userID;
    if(context.accountManager_.getPrivilege(currentUser) < 1 || 
    context.loginStack.empty()) throw OperationResult::ExecutionError;
    else context.loginStack.pop_back();
}

void RegisterStmt::execute(ExecutionContext& context) {
    if(context.accountManager_.findAccount(UserID) != -1) throw OperationResult::ExecutionError;
    Account target{UserID,Password,Username.c_str(),"1"};
    context.accountManager_.addAccount(target);
}

void PasswdStmt::execute(ExecutionContext& context) {
    if(context.accountManager_.findAccount(UserID) == -1) throw OperationResult::ExecutionError;
    if(context.loginStack.empty()) throw OperationResult::ExecutionError;
    std::string currentUser = context.loginStack.back().userID;
    if(CurrentPassword == std::nullopt){
        if(context.accountManager_.getPrivilege(currentUser) == 7) {
            context.accountManager_.modifyPassword(UserID, NewPassword);
            return;
        }
        else throw OperationResult::ExecutionError;
    }
    else{
        if(CurrentPassword != context.accountManager_.getPassword(UserID)) throw OperationResult::ExecutionError;
        context.accountManager_.modifyPassword(UserID, NewPassword); 
    }
}

void UseraddStmt::execute(ExecutionContext& context) {
    if(context.accountManager_.findAccount(UserID) != -1) throw OperationResult::ExecutionError;
    if(context.loginStack.empty()) throw OperationResult::ExecutionError;
    std::string currentUser = context.loginStack.back().userID;
    int curPrivilege = context.accountManager_.getPrivilege(currentUser);
    if(curPrivilege < 3 || Privilege >= curPrivilege) throw OperationResult::ExecutionError;
    context.accountManager_.addAccount(Account{UserID,Password,Username,Privilege});
}

void DeleteStmt::execute(ExecutionContext& context) {
    if (context.loginStack.empty())  throw OperationResult::ExecutionError;
    std::string currentUser = context.loginStack.back().userID;
    int curPrivilege = context.accountManager_.getPrivilege(currentUser);
    if(curPrivilege != 7) throw OperationResult::ExecutionError;
    if(context.accountManager_.findAccount(UserID) == -1) throw OperationResult::ExecutionError;
    bool isLoggedIn = std::any_of(context.loginStack.begin(),context.loginStack.end(),
    [this](const LogInEntry& entry){  return entry.userID == UserID; });
    if(isLoggedIn) throw OperationResult::ExecutionError;
    context.accountManager_.deleteAccount(UserID);
}

void ShowStmt::execute(ExecutionContext& context) {
    if(context.loginStack.empty()) throw OperationResult::ExecutionError;
    std::string currentUser = context.loginStack.back().userID;
    int curPrivilege = context.accountManager_.getPrivilege(currentUser);
    if(curPrivilege < 1) throw OperationResult::ExecutionError;
    if(ISBN){
        int offset = context.bookManager_.find_isbn(*ISBN);
        if(offset == -1) {
            std::cout << '\n';
            return;
        }
        else {
            context.bookManager_.printBook(offset);
            return;
        }
    }
    if(BookName) {
        if(context.bookManager_.find_bookname(*BookName).empty()) {
            std::cout << '\n';
            return;
        }
        else {
            context.bookManager_.printBooks(context.bookManager_.find_bookname(*BookName));
            return;
        }
    }
    if(Author) {
        if(context.bookManager_.find_author(*Author).empty()) {
            std::cout << '\n';
            return;
        }
        else {
            context.bookManager_.printBooks(context.bookManager_.find_author(*Author));
            return;
        }
    }
    if(Keyword) {
        if(context.bookManager_.find_keyword(*Keyword).empty()) {
            std::cout << '\n';
            return;
        }
        else {
            context.bookManager_.printBooks(context.bookManager_.find_keyword(*Keyword));
            return;
        }
    }
    context.bookManager_.printAll();
}

void BuyStmt::execute(ExecutionContext& context) {
    if(context.loginStack.empty()) throw OperationResult::ExecutionError;
    std::string currentUser = context.loginStack.back().userID;
    int curPrivilege = context.accountManager_.getPrivilege(currentUser);
    if(curPrivilege < 1) throw OperationResult::ExecutionError;
    int offset = context.bookManager_.find_isbn(ISBN);
    if(offset == -1) throw OperationResult::ExecutionError;
    int real_quantity = context.bookManager_.getQuantity(offset);
    if(real_quantity < Quantity) throw OperationResult::ExecutionError;
    double income = context.bookManager_.buyBook(offset,Quantity);
    FinanceRecord record{TradeType::Income,income};
    std::strcpy(record.operator_,currentUser.c_str());
    context.logManager_.addFinanceRecord(record);
}

void SelectStmt::execute(ExecutionContext& context) {
    if(context.loginStack.empty()) throw OperationResult::ExecutionError;
    std::string currentUser = context.loginStack.back().userID;
    int curPrivilege = context.accountManager_.getPrivilege(currentUser);
    if(curPrivilege < 3 || context.loginStack.empty()) throw OperationResult::ExecutionError;
    int offset = context.bookManager_.find_isbn(ISBN);
    if(offset == -1) offset = context.bookManager_.addBook(ISBN);
    context.loginStack.back().selected = offset;
}

void ModifyStmt::execute(ExecutionContext& context) {
    if(context.loginStack.empty()) throw OperationResult::ExecutionError;
    std::optional<int> selected = context.loginStack.back().selected;
    if(selected == std::nullopt) throw OperationResult::ExecutionError;
    Book target;
    context.bookManager_.readBook(target,*selected);
    if(ISBN) {
        std::string original = target.ISBN;
        if(original == *ISBN) throw OperationResult::ExecutionError;
        //检查新修改的ISBN是否已经存在                
        if(context.bookManager_.find_isbn(*ISBN) != -1) throw OperationResult::ExecutionError;
        context.bookManager_.modify_isbn(*ISBN,original,*selected);
        std::strcpy(target.ISBN,(*ISBN).c_str());
    }
    if(BookName) {
        context.bookManager_.modify_bookname(*BookName,target.BookName,*selected);
        std::strcpy(target.BookName,(*BookName).c_str());
    }
    if(Author) {
        context.bookManager_.modify_author(*Author,target.Author,*selected);
        std::strcpy(target.Author,(*Author).c_str());
    }
    //TODO
    if(Keyword) {
        context.bookManager_.modify_keyword(*Keyword,target.Keyword,*selected);
        std::strcpy(target.Keyword,(*Keyword).c_str());
    }
    if(Price) {
        target.Price = *Price;
    }
    context.bookManager_.updateBook(target, *selected);
}

void ImportStmt::execute(ExecutionContext& context) {
    if(context.loginStack.empty()) throw OperationResult::ExecutionError;
    std::string currentUser = context.loginStack.back().userID;
    int curPrivilege = context.accountManager_.getPrivilege(currentUser);
    std::optional<int> target = context.loginStack.back().selected;
    if(curPrivilege < 3 || target == std::nullopt) throw OperationResult::ExecutionError;
    context.bookManager_.importBook(*target, Quantity);
    FinanceRecord record{TradeType::Expense,TotalCost};
    std::strcpy(record.operator_,currentUser.c_str());
    context.logManager_.addFinanceRecord(record);
}

void ShowFinanceStmt::execute(ExecutionContext& context) {
    if(context.loginStack.empty()) throw OperationResult::ExecutionError;
    std::string currentUser = context.loginStack.back().userID;
    int curPrivilege = context.accountManager_.getPrivilege(currentUser);
    if(curPrivilege < 7) throw OperationResult::ExecutionError;
    context.logManager_.printFinanceSum(Count);
}

void LogStmt::execute(ExecutionContext& context) {
    context.logManager_.printAllLog();
    context.logManager_.printAllFinance();
}

void ReportFinanceStmt::execute(ExecutionContext& context) {
    context.logManager_.printAllFinance();
}

void ReportEmployeeStmt::execute(ExecutionContext& context) {
    context.logManager_.printAllEmployee();
}

void QuitStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"quit");
}

void ExitStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"exit");
}

void SuStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"su");
    std::strcpy(log.target,UserID.c_str());
}

void LogoutStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"logout");
}

void RegisterStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"register");
    std::strcpy(log.target,UserID.c_str());
}

void PasswdStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"passwd");
    std::strcpy(log.target,UserID.c_str());
}

void UseraddStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"useradd");
    std::strcpy(log.target,UserID.c_str());
}

void DeleteStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"delete");
    std::strcpy(log.target,UserID.c_str());
}

void ShowStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"show");
    if(ISBN) std::strcpy(log.target,(*ISBN).c_str());
    else std::strcpy(log.target,"all");
}

void BuyStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"buy");
    std::string info = ISBN;
    info += " ";
    info += std::to_string(Quantity);
}

void SelectStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"select");
    std::strcpy(log.target,ISBN.c_str());
}

void ModifyStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"modify");
    std::string info;
    if(ISBN) info += "ISBN ";
    if(BookName) info += "BookName ";
    if(Author) info += "Author ";
    if(Keyword) info += "Keyword ";
    if(Price) info += "Price";
    std::strcpy(log.target,info.c_str());
}

void ImportStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"import");
    std::string info = std::to_string(Quantity);
    info += " ";
    info += std::to_string(TotalCost);
    std::strcpy(log.target,info.c_str());
}

void ShowFinanceStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"show finance");
    std::string count = (Count? std::to_string(*Count) : "all");
    std::strcpy(log.target,count.c_str());
}

void LogStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"log");
}

void ReportFinanceStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"report finance");
}

void ReportEmployeeStmt::fillLog(Log& log) const {
    std::strcpy(log.command,"report employee");
}
