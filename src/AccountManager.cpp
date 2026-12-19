#include "AccountManager.hpp"
int AccountManager::getPrivilege(const string& userID){
    //确保该userID一定存在
    Account target{};
    accounts_.read(target,accountIndex.Find(userID));
    return target.privilege;
}

std::string AccountManager::getPassword(const string& userID){
    Account target{};
    accounts_.read(target,accountIndex.Find(userID));
    return (std::string)target.Password;
}

void AccountManager::addAccount(const Account& target){
    accountIndex.Insert(target.UserID,accounts_.write(target));
}

void AccountManager::modifyPassword(const std::string& userID,const std::string& passwd){
    //确保userID一定存在
    Account target{};
    int idx = accountIndex.Find(userID);
    accounts_.read(target,idx);
    strcpy(target.Password,passwd.c_str());
    accounts_.update(target,idx);
}

void AccountManager::deleteAccount(const string& userID){
    //确保userID一定存在
    int offset = accountIndex.Find(userID);
    accountIndex.Delete({userID,offset});
}