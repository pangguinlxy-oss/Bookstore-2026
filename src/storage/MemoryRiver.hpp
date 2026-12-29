#pragma once
#include <ios>
#include <fstream>
#include <string>
using std::string;
using std::fstream;
using std::ifstream;
using std::ofstream;
template<class T, int info_len = 1>
class MemoryRiver {
private:
    /* your code here */
    fstream file;
    string file_name;
    int sizeofT = sizeof(T);
    bool writeAtEnd;
    std::streamoff nextWriteOffset = 0;
public:
    MemoryRiver() = default;

    MemoryRiver(const string& file_name) : file_name(file_name) {}

    void open(){
        file.open(file_name,std::ios::in | std::ios::out | std::ios::binary);
        writeAtEnd = false;
    }

    void close(){
        file.close();
        writeAtEnd = false;
    }

    //创建新文件并将info_len个int初始化为0
    void initialise() {
        file.open(file_name,std::ios::in | std::ios::out | std::ios::binary | std::ios::trunc) ;
        int tmp = 0;
        for (int i = 0; i < info_len; ++i)
            file.write(reinterpret_cast<char *>(&tmp), sizeof(int));
        writeAtEnd = false;
    }

    //读出第n个int的值赋给tmp，1_base
    void get_info(int &tmp, int n) {
        if (n < 1 ||n > info_len) return;
        writeAtEnd = false;
        file.seekg((n-1)*sizeof(int),std::ios::beg);
        file.read(reinterpret_cast<char*>(&tmp),sizeof(int));
    }

    //将tmp写入第n个int的位置，1_base
    void write_info(int tmp, int n) {
        if (n < 1 ||n > info_len) return;
        writeAtEnd = false;
        file.seekp((n-1)*sizeof(int),std::ios::beg);
        file.write(reinterpret_cast<char*>(&tmp),sizeof(int));
    }

    //在文件合适位置写入类对象t，并返回写入的位置索引index
    //位置索引意味着当输入正确的位置索引index，在以下三个函数中都能顺利的找到目标对象进行操作
    //位置索引index可以取为对象写入的起始位置
    int write(const T &t) {
        /* your code here */
        if(!writeAtEnd){
            file.seekp(0,std::ios::end);
            nextWriteOffset = static_cast<std::streamoff>(file.tellp());
        }
        int offset = static_cast<int>(nextWriteOffset);
        writeAtEnd = true;
        file.write(reinterpret_cast<const char*>(&t),sizeofT);
        nextWriteOffset += sizeofT;
        return offset;
    }

    //用t的值更新位置索引index对应的对象，保证调用的index都是由write函数产生
    void update(T &t, const int index) {
        file.seekp(index,std::ios::beg);
        file.write(reinterpret_cast<char*>(&t),sizeofT);
        writeAtEnd = false;
    }
    //读取完整对象
    //读出位置索引index对应的T对象的值并赋值给t，保证调用的index都是由write函数产生
    void read(T &t, const int index) {
        file.seekg(index,std::ios::beg);
        file.read(reinterpret_cast<char*>(&t),sizeofT);
        writeAtEnd = false;
    }
    //读取块头
    template <class Header>
    void readHeader(Header &t,const int index){
        file.seekg(index,std::ios::beg);
        file.read(reinterpret_cast<char*>(&t),sizeof(Header));
        writeAtEnd = false;
    }

};