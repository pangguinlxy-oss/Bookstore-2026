#include <fstream>
#include <iostream>
#include <cstring>
using std::string;
using std::fstream;
using std::ifstream;
using std::ofstream;

template<class T, int info_len = 2>
class MemoryRiver {
private:
    /* your code here */
    fstream file;
    string file_name;
    int sizeofT = sizeof(T);
public:
    MemoryRiver() = default;

    MemoryRiver(const string& file_name) : file_name(file_name) {}

    void open(){
        file.open(file_name,std::ios::in | std::ios::out | std::ios::binary);
    }

    void close(){
        file.close();
    }

    void initialise(string FN = "") {
        if (FN != "") file_name = FN;
        file.open(file_name, std::ios::out | std::ios::binary);
        int tmp = 0;
        for (int i = 0; i < info_len; ++i)
            file.write(reinterpret_cast<char *>(&tmp), sizeof(int));
        file.close();
    }

    //读出第n个int的值赋给tmp，1_base
    void get_info(int &tmp, int n) {
        if (n > info_len) return;
        /* your code here */
        if(n<1) return;
        file.seekg((n-1)*sizeof(int),std::ios::beg);
        file.read(reinterpret_cast<char*>(&tmp),sizeof(int));
    }

    //将tmp写入第n个int的位置，1_base
    void write_info(int tmp, int n) {
        if (n > info_len) return;
        /* your code here */
        if(n < 1) return;
        file.seekp((n-1)*sizeof(int),std::ios::beg);
        file.write(reinterpret_cast<char*>(&tmp),sizeof(int));
    }

    //在文件合适位置写入类对象t，并返回写入的位置索引index
    //位置索引意味着当输入正确的位置索引index，在以下三个函数中都能顺利的找到目标对象进行操作
    //位置索引index可以取为对象写入的起始位置
    int write(T &t) {
        /* your code here */
        file.seekp(0,std::ios::end);
        int idx = static_cast<int>(file.tellp());
        file.write(reinterpret_cast<char*>(&t),sizeofT);
        return idx;
    }

    //用t的值更新位置索引index对应的对象，保证调用的index都是由write函数产生
    void update(T &t, const int index) {
        /* your code here */
        file.seekp(index,std::ios::beg);
        file.write(reinterpret_cast<char*>(&t),sizeofT);
    }
    //读取完整对象
    //读出位置索引index对应的T对象的值并赋值给t，保证调用的index都是由write函数产生
    void read(T &t, const int index) {
        /* your code here */
        file.seekg(index,std::ios::beg);
        file.read(reinterpret_cast<char*>(&t),sizeofT);
    }
    //读取块头
    template <class Header>
    void readHeader(Header &t,const int index){
        file.seekg(index,std::ios::beg);
        file.read(reinterpret_cast<char*>(&t),sizeof(Header));
    }

};
constexpr int CAPACITY = 1200;
struct Entry{
    char index[65];
    int value;
    friend bool operator < (const Entry& a,const Entry& b){
        int res = strcmp(a.index,b.index);
        if(res) return (res < 0 ? true : false);
        else return a.value < b.value;
    }

    friend bool operator == (const Entry& a,const Entry& b){
        int res = strcmp(a.index,b.index);
        return res == 0 && a.value == b.value;
    }

    friend bool operator <= (const Entry& a,const Entry& b){
        return a < b || a == b;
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

class BlockList{
private:
    MemoryRiver<Block> storage;
    int head;

public:
    void closeFile(){
        storage.close();
    }

    explicit BlockList(const string& filename):storage(filename){
        ifstream check(filename,std::ios::binary);
        bool exists = check.is_open();
        check.close();
        //若存在，读入文件起始位置；若不存在，创建文件
        if(exists) {
            storage.open();
            storage.get_info(head, 1);
        }
        else {
            storage.initialise(filename);
            head = -1;
            storage.open();
            storage.write_info(head,1);
        }
    }

    //服务于Insert Find Delete，找到目标键值对所处的块，返回这个块的文件起始位置
    int locate(const Entry& target,int& previous){//previous为了Delete函数执行后，与前一块合并更方便
        Block block;
        previous = -1;
        int pos = head;
        while(pos != -1){
            storage.readHeader(block.header,pos);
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
            storage.update(block,pos);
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
        block.header.next = storage.write(newBlock);
        storage.update(block,pos);
    }
    //负责删除后判断容量并裂块，不裂块直接写入文件
    void merge(Block& block,int pos,int prev_pos){
        //最后一块，考虑能否与前面一块合并
        if(block.header.size >= CAPACITY / 4){
            storage.update(block,pos);
            return;
        }
        if(block.header.next == -1){
            if(prev_pos != - 1) {
                Block prev_block;
                storage.readHeader(prev_block.header,prev_pos);
                if(prev_block.header.size + block.header.size <= CAPACITY){
                    storage.read(prev_block,prev_pos);
                    for(int i = 0; i < block.header.size; i++){
                        prev_block.data[prev_block.header.size + i] = block.data[i];
                    }
                    prev_block.header.next = -1;
                    prev_block.header.size += block.header.size;
                    prev_block.header.max_Entry = prev_block.data[prev_block.header.size - 1];
                    storage.update(prev_block,prev_pos);
                    return;
                }
            }
        }
        //不是最后一块，分别考虑能否与后一块和前一块合并
        else{
            Block next_block;
            storage.readHeader(next_block.header,block.header.next);
            if(block.header.size + next_block.header.size <= CAPACITY){
                storage.read(next_block,block.header.next);
                for(int i = 0; i < next_block.header.size;i++){
                    block.data[block.header.size + i] = next_block.data[i];
                }
                block.header.next = next_block.header.next;
                block.header.size += next_block.header.size;
                block.header.max_Entry = block.data[block.header.size - 1];
                storage.update(block,pos);
                return;
            }
            else{
                if(prev_pos != -1){
                    Block prev_block;
                    storage.readHeader(prev_block.header,prev_pos);
                    if(block.header.size + prev_block.header.size <= CAPACITY){
                        storage.read(prev_block,prev_pos);
                        for(int i = 0; i < block.header.size; i++){
                            prev_block.data[prev_block.header.size + i] = block.data[i];
                        } 
                        prev_block.header.next = block.header.next;
                        prev_block.header.size += block.header.size;     
                        prev_block.header.max_Entry = prev_block.data[prev_block.header.size - 1];
                        storage.update(prev_block,prev_pos);    
                        return;         
                    }
                }
            }
        }
        storage.update(block,pos);
    }
    void Insert(const Entry& entry){
        //处理第一条entry
        if(head == -1){
            Block block;
            block.header.size = 1;
            block.header.max_Entry = entry;
            block.data[0] = entry;
            head = storage.write(block);
            storage.write_info(head,1);
            return;
        }
        int temp;
        int block_pos = locate(entry,temp);//应该位于的块的文件位置
        Block block;
        storage.read(block,block_pos);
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
    void Delete(const Entry& entry){
        if(head == -1) return;
        int prev_pos;
        int block_pos = locate(entry,prev_pos);
        Block block;
        storage.read(block,block_pos);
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
    void Find(const string& index){
        //构造{index,0}
        Entry entry{};
        std::strcpy(entry.index,index.c_str());
        entry.value = 0;
        int cursor = head;
        Block block;
        while(cursor != -1){
            storage.readHeader(block.header,cursor);
            if(entry <= block.header.max_Entry){//这个块中有index
                storage.read(block,cursor);
                int entry_pos = lowerBound(block,entry);
                int i;
                bool hasFound = false;
                //处理散块
                for(i = entry_pos; i < block.header.size; i++){
                    if(std::strcmp(block.data[i].index, index.c_str())) break;
                    else {
                        hasFound = true;
                        std::cout << block.data[i].value << ' ';
                    }
                }
                if(i != block.header.size) { //散块中结束，未进入整块，但有可能是没找到
                    if(!hasFound) std::cout << "null";
                    std::cout << '\n';
                    return;
                }
                //处理整块
                else{
                    int current = block.header.next;
                    Block target;
                    while(current != -1){
                        storage.read(target,current);
                        for(int i = 0; i < target.header.size; i++){
                            if(std::strcmp(target.data[i].index , index.c_str())) {
                                std::cout << '\n';
                                return;
                            }
                            else std::cout << target.data[i].value << ' ';
                        }
                        current = target.header.next;
                    }
                    std::cout << '\n';
                    return;
                }
            }
            else cursor = block.header.next;
        }
        std::cout << "null\n";
    }
};
int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n;
    std::cin >> n;
    string cmd,index;
    int value;
    BlockList database("data");
    while(n--){
        std::cin >> cmd >> index;
        if(cmd != "find") std::cin >> value;
        Entry entry{};
        std::strcpy(entry.index,index.c_str());
        entry.value = value;
        if(cmd == "insert") database.Insert(entry);
        else if(cmd == "delete") database.Delete(entry);
        else database.Find(index);
    }
    database.closeFile();
}