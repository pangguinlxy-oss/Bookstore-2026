#include "AccountManager.hpp"
void AccountManager::addAccount(const Account& target){
    accountIndex.Insert(target.UserID,accounts_.write(target));
}

void AccountManager::deleteAccount(int offset,const string& userID){
    //确保userID一定存在
    accountIndex.Delete({userID,offset});
}

void AccountManager::readAccount(Account& target,int offset){
    accounts_.read(target,offset);
}

void AccountManager::updateAccount(Account& new_object,int offset){
    accounts_.update(new_object,offset);
}