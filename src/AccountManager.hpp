#pragma once
#include "storage/BlockList.hpp"

struct Account{
    char UserID[31];
    char Password[31];
    char Username[31];
    int privilege;
    Account() = default;
    Account(const std::string userId,const std::string passWord,const std::string userName,const std::string Privilege){
        std::strcpy(UserID,userId.c_str());
        std::strcpy(Password,passWord.c_str());
        std::strcpy(Username,userName.c_str());
        privilege = stoi(Privilege);
    }
    Account(const std::string userId,const std::string passWord,const std::string userName,int Privilege):privilege(Privilege){
        std::strcpy(UserID,userId.c_str());
        std::strcpy(Password,passWord.c_str());
        std::strcpy(Username,userName.c_str());
    }
};

class AccountManager{
private:
    MemoryRiver<Account> accounts_;
    BlockList<31> accountIndex;
public:
    AccountManager():accounts_("accounts.dat"),accountIndex("account_index.dat"){}
    void openAccountManager(){
        accounts_.open();
        accountIndex.openFile();
    }
    void initAccountManager(){
        accounts_.initialise();
        accountIndex.initialise();
        int offset = accounts_.write(Account{"root","sjtu","root","7"});
        accountIndex.Insert("root",offset);
    }
    int getPrivilege(const string& userID);
    //找到返回文件偏移量，没找到返回-1
    int findAccount(const string& userID) { return accountIndex.Find(userID);}
    std::string getPassword(const string& userID);
    void addAccount(const Account&);
    void deleteAccount(int,const string&);
    void readAccount(Account&,int);
    void updateAccount(Account&,int);
};