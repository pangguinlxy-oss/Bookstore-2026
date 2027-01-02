#pragma once
#include <cstring>
#include <vector>
#include "MemoryRiver.hpp"
#include "../LRUCache.hpp"

constexpr int CAPACITY = 512;

template <long long keyCapacity>
class BlockList{
private:
struct Entry{
    char index[keyCapacity];
    int value;
    friend bool operator < (const Entry& a,const Entry& b){
        int res = strcmp(a.index,b.index);
        if(res) return (res < 0 ? true : false);
        else return a.value < b.value;
    }

    friend bool operator == (const Entry& a,const Entry& b){
        return strcmp(a.index,b.index) == 0 && a.value == b.value;
    }

    friend bool operator <= (const Entry& a,const Entry& b){
        return a < b || a == b;
    }
    Entry() = default;
    Entry(const std::string& str,int value):value(value){
        strcpy(index,str.c_str());
    }
};

struct BlockHeader{
    int size = 0;
    int next = -1;
    Entry max_Entry;
};

struct Block{
    BlockHeader header{};
    Entry data[CAPACITY + 1];
};

MemoryRiver<Block> storage;
LRUCache<BlockHeader> HeaderCache{64};
LRUCache<Block> BlockCache{8};
int head = -1;

public:
    void openFile(){
        HeaderCache.clear();
        BlockCache.clear();
        storage.open();
        storage.get_info(head,1);
    }
    void closeFile(){
        HeaderCache.clear();
        BlockCache.clear();
        storage.close();
    }

    explicit BlockList(const string& filename):storage(filename){}

    void initialise(){
        HeaderCache.clear();
        BlockCache.clear();
        storage.initialise();
        head = -1;
        storage.write_info(head, 1);
    }

    void readHeaderCached(BlockHeader& result,int index){
        if(HeaderCache.visitData(index,result)) return;
        storage.readHeader(result,index);
        HeaderCache.putData(index,result);
    }

    void readBlockCached(Block& result,int index){
        if(!BlockCache.visitData(index,result)) {
            storage.read(result,index);
            BlockCache.putData(index,result);
        }
        HeaderCache.putData(index, result.header);
    }

    void updateBlockCached(Block& result,int index){
        storage.update(result,index);
        BlockCache.putData(index, result);
        HeaderCache.putData(index,result.header);
    }

    int appendBlockCached(const Block& result){
        int offset = storage.write(result);
        BlockCache.putData(offset, result);
        HeaderCache.putData(offset,result.header);
        return offset;
    }

    //服务于Insert Find Delete，找到目标键值对所处的块，返回这个块的文件起始位置
    int locate(const Entry& target,int& previous){//previous为了Delete函数执行后，与前一块合并更方便
        Block block;
        previous = -1;
        int pos = head;
        while(pos != -1){
            readHeaderCached(block.header,pos);
            Entry max = block.header.max_Entry;
            if(!(max < target)) return pos;
            //本块中没有找到，则判断是否已经为最后一块
            if(block.header.next == -1) return pos;//为最后一块，则元素插在块末尾，读写头在最后一块的起始位置
            else {
                previous = pos;
                pos = block.header.next;
            }
        }
        return -1;//空链表
    }
    //在block中寻找第一个大于等于target的元素，返回其在数组中的下标
    int lowerBound(const Block& block,const Entry& target){ //找不到时返回.end()
        int l = 0;
        int r = block.header.size;
        while(l < r){//[l,r)
            int mid = l + (r - l)/2;
            if(target <= block.data[mid]) r = mid;
            else l = mid + 1;
        }
        return r;
    }
    //在block中查找是否有target，有则返回数组下标，没有则返回-1
    int binarySearch(const Block& block,const Entry& target){
        int l = 0;
        int r = block.header.size - 1;//[l,r];
        while(l <= r){
            int mid = l + (r - l)/ 2;
            if(target == block.data[mid]) return mid;
            else if(block.data[mid] < target) l = mid + 1;
            else r = mid - 1;
        }
        return -1;
    }
    //负责插入后判断容量并分块，不分块直接写入文件
    void split(Block& block,int pos){
        if(block.header.size <= CAPACITY) {
            updateBlockCached(block,pos);
            return;
        }
        Block newBlock;
        newBlock.header.size = block.header.size - CAPACITY / 2;
        for(int i = CAPACITY / 2; i < block.header.size; i++){
            newBlock.data[i - CAPACITY / 2] = block.data[i];
        }
        newBlock.header.max_Entry = newBlock.data[newBlock.header.size - 1];
        newBlock.header.next = block.header.next;
        block.header.size = CAPACITY / 2;
        block.header.max_Entry = block.data[block.header.size - 1];
        block.header.next = appendBlockCached(newBlock);
        updateBlockCached(block,pos);
    }
    //负责删除后判断容量并合并块，不并块直接写入文件
    void merge(Block& block,int pos,int prev_pos){
        if(block.header.size >= CAPACITY / 4){
            updateBlockCached(block,pos);
            return;
        }
        //最后一块，考虑能否与前面一块合并
        if(block.header.next == -1){
            if(prev_pos != - 1) {
                Block prev_block;
                readHeaderCached(prev_block.header,prev_pos);
                if(prev_block.header.size + block.header.size <= CAPACITY){
                    readBlockCached(prev_block,prev_pos);
                    for(int i = 0; i < block.header.size; i++){
                        prev_block.data[prev_block.header.size + i] = block.data[i];
                    }
                    prev_block.header.next = -1;
                    prev_block.header.size += block.header.size;
                    prev_block.header.max_Entry = prev_block.data[prev_block.header.size - 1];
                    updateBlockCached(prev_block,prev_pos);
                    return;
                }
            }
        }
        //不是最后一块，分别考虑能否与后一块和前一块合并
        else{
            Block next_block;
            readHeaderCached(next_block.header,block.header.next);
            if(block.header.size + next_block.header.size <= CAPACITY){
                readBlockCached(next_block,block.header.next);
                for(int i = 0; i < next_block.header.size;i++){
                    block.data[block.header.size + i] = next_block.data[i];
                }
                block.header.next = next_block.header.next;
                block.header.size += next_block.header.size;
                block.header.max_Entry = block.data[block.header.size - 1];
                updateBlockCached(block,pos);
                return;
            }
            else{
                if(prev_pos != -1){
                    Block prev_block;
                    readHeaderCached(prev_block.header,prev_pos);
                    if(block.header.size + prev_block.header.size <= CAPACITY){
                        readBlockCached(prev_block,prev_pos);
                        for(int i = 0; i < block.header.size; i++){
                            prev_block.data[prev_block.header.size + i] = block.data[i];
                        } 
                        prev_block.header.next = block.header.next;
                        prev_block.header.size += block.header.size;     
                        prev_block.header.max_Entry = prev_block.data[prev_block.header.size - 1];
                        updateBlockCached(prev_block,prev_pos);    
                        return;         
                    }
                }
            }
        }
        updateBlockCached(block,pos);
    }
    void Insert(const Entry& entry){
        //处理第一条entry
        if(head == -1){
            Block block;
            block.header.size = 1;
            block.header.max_Entry = entry;
            block.data[0] = entry;
            head = appendBlockCached(block);
            storage.write_info(head,1);
            return;
        }
        int temp;
        int block_pos = locate(entry,temp);//应该位于的块的文件位置
        Block block;
        readBlockCached(block,block_pos);
        int pos = lowerBound(block,entry);
        if(pos == block.header.size){
            block.data[block.header.size] = entry;
            block.header.size++;
            block.header.max_Entry = entry;
            split(block,block_pos);
        }
        else{
            for(int i = block.header.size; i >= pos + 1; i--){
                block.data[i]= block.data[i-1];
            }
            block.data[pos] = entry;
            block.header.size++;
            split(block,block_pos);
        }
    }

    void Insert(const std::string& key,int value) {
        Insert(Entry{key,value});
    }

    void Delete(const Entry& entry){
        if(head == -1) return;
        int prev_pos;
        int block_pos = locate(entry,prev_pos);
        Block block;
        readBlockCached(block,block_pos);
        int entry_pos = binarySearch(block,entry);
        if(entry_pos == -1) return;
        else {
            if(block_pos == head && block.header.size == 1){
                //删除头块的最后一条记录，头块消失，需要更改文件起始位置
                head = block.header.next;
                storage.write_info(head,1);
                return;
            }
            if(entry_pos == block.header.size - 1) {
                //删去块的最后一条entry
                block.header.size--;
                block.header.max_Entry = block.data[block.header.size - 1];
            }
            else{
                for(int i = entry_pos; i < block.header.size - 1; i++){
                    block.data[i]  = block.data[i+1];
                }
                block.header.size--;
            }
            merge(block,block_pos,prev_pos);//负责更新和读写
        }
    }

    void Delete(const std::string& key,int value) {
        Delete(Entry{key,value});
    }
    
    //根据键找值，返回-1表示没找到(键唯一的时候使用)
    int Find(const string& index){
        //构造{index,0}
        Entry entry{};
        std::strcpy(entry.index,index.c_str());
        entry.value = 0;
        int cursor = head;
        Block block;
        while(cursor != -1){
            readHeaderCached(block.header,cursor);
            if(entry <= block.header.max_Entry){//这个块中有index
                const Block* target = BlockCache.visitData(cursor);
                //未命中
                if(target == nullptr){
                    readBlockCached(block, cursor);
                    target = &block;
                }
                int entry_pos = lowerBound(*target,entry);
                if(strcmp(target->data[entry_pos].index,index.c_str()) == 0) return target->data[entry_pos].value;
                else return -1;
            }
            else cursor = block.header.next;
        }
        return -1;
    }

    //根据键找值，返回值的数组，空数组表示没找到(键不唯一时使用)
    std::vector<int> FindAll(const string& index){
        std::vector<int> res;
        //构造{index,0}
        Entry entry{};
        std::strcpy(entry.index,index.c_str());
        entry.value = 0;
        int cursor = head;
        Block block;
        while(cursor != -1){
            readHeaderCached(block.header,cursor);
            if(entry <= block.header.max_Entry){//这个块中有index
                const Block* target = BlockCache.visitData(cursor);
                if(target == nullptr){
                    readBlockCached(block,cursor);
                    target = &block;
                }
                int entry_pos = lowerBound(*target,entry);
                int i;
                bool hasFound = false;
                //处理散块
                for(i = entry_pos; i < target->header.size; i++){
                    if(std::strcmp(target->data[i].index, index.c_str())) return res;
                    else {
                        hasFound = true;
                        res.push_back(target->data[i].value);
                    }
                }
                //处理整块
                int current = block.header.next;
                while(current != -1){
                    const Block* whole = BlockCache.visitData(current);
                    if(whole == nullptr) {
                        readBlockCached(block,current);
                        whole = &block;
                    }
                    for(int i = 0; i < whole->header.size; i++){
                        if(std::strcmp(whole->data[i].index , index.c_str())) return res;
                        else res.push_back(whole->data[i].value);
                    }
                    current = whole->header.next;
                }
                return res;
            }
            else cursor = block.header.next;
        }
        return res;
    }

    //遍历所有的值，放入传入的空容器container中
    void enumerate(std::vector<int>& container){
        Block block;
        const Block* target = nullptr;
        int cursor = head;
        while(cursor != -1){
            target = BlockCache.visitData(cursor);
            if(target == nullptr) {
                readBlockCached(block,cursor);
                target = &block;
            }
            for(int i = 0; i < target->header.size; i++){
                container.push_back(target->data[i].value);
            }
            cursor = target->header.next;
        }
    }
};