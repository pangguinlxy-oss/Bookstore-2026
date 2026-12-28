#pragma once
#include <list>
#include <unordered_map>
#include <utility>
#include <iterator>
template <class T>
class LRUCache{
private:
    using Item = std::pair<int,T>;
    using List = std::list<Item>;
    using Iterator = typename List::iterator;
    std::size_t capacity;
    List Order;
    std::unordered_map<int,Iterator> Index;
public:
    explicit LRUCache(std::size_t capacity):capacity(capacity){}
    const T* findData(int offset){
        auto it = Index.find(offset);
        if(it == Index.end()) return nullptr;
        Order.splice(Order.end(),Order,it->second);
        return &(it->second->second);
    }

    bool visitData(int offset,T& result){
        auto it = Index.find(offset);
        if(it == Index.end()) return false;
        result = it->second -> second;
        Order.splice(Order.end(),Order,it->second);
        return true;
    }

    void putData(int offset,const T& value){
        auto it = Index.find(offset);
        if(it != Index.end()){
            it->second->second = value;
            Order.splice(Order.end(),Order,it->second);
            return;
        }
        Order.push_back({offset,value});
        Index[offset] = std::prev(Order.end());
        if(Order.size() > capacity){
            int oldOffset = Order.front().first;
            Index.erase(oldOffset);
            Order.pop_front();
        }
    }
    void eraseData(int offset){
        auto it = Index.find(offset);
        if(it == Index.end()) return;
        Order.erase(it -> second);           
        Index.erase(it);                        
    };
    void clear(){
        Index.clear();
        Order.clear();
    }
};