#include "BookStore.hpp"
#include "ExecutionContext.hpp"
#include "LogManager.hpp"
void BookStore::run(){
    //检查文件存在状态(只检查一个文件，正常情况下六个文件同时存在或者同时不存在)
    if(bookManager_.fileExist()) openAll();
    else initBookStore();
    std::string line;
    ExecutionContext context{loginStack,parser_,bookManager_,accountManager_,logManager_};
    size_t linenumber = 1;
    while(getline(std::cin,line)){
        //跳过空行
       // std::cerr << "line: " << linenumber << '\n';
       // linenumber++;
        if(line.find_first_not_of(' ') == std::string::npos) continue;
        Log log{};
        if(!context.loginStack.empty()){
            auto userID = loginStack.back().userID;
            strcpy(log.operator_,userID.c_str());
            log.privilege = context.loginStack.back().privilege;
        }
        log.result = OperationResult::ParseError;
        try{
            auto stmt = parser_.parseLine(line);
            stmt -> fillLog(log);
            context.commandFailed = false;
            log.result = OperationResult::ExecutionError;
            stmt -> execute(context);
            if(!context.commandFailed) log.result = OperationResult::Success;
        }catch(...){
        }
        if(log.result != OperationResult::Success){
            std::cout << "Invalid\n";
        }
        logManager_.addLog(log);
        if(context.exitRequested) break;
    }
}

void BookStore::openAll(){
    bookManager_.openBookManager();
    logManager_.openLogManager();
    accountManager_.openAccountManager();
}
//创建所有文件并打开，创建根用户
void BookStore::initBookStore(){
    bookManager_.initBookManager();
    logManager_.initLogManager();
    accountManager_.initAccountManager();
}