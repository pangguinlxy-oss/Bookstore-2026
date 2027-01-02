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

void AccountManager::deleteAccount(const string& userID){
    //确保userID一定存在
    int offset = accountIndex.Find(userID);
    accountIndex.Delete({userID,offset});
}

void AccountManager::readAccount(Account& target,int offset){
    accounts_.read(target,offset);
}

void AccountManager::updateAccount(Account& new_object,int offset){
    accounts_.update(new_object,offset);
}