#pragma once
#include "storage/BlockList.hpp"

struct Book{
    char ISBN[21];
    char BookName[61];
    char Author[61];
    char Keyword[61];
    int Quantity;
    double Price;
    double TotalCost;
};

class BookManager{
private: 
    MemoryRiver<Book> books_;
    BlockList<21> isbn_Index; //isbn -> 文件偏移
    BlockList<61> bookname_Index; // bookname -> 文件偏移
    BlockList<61> keyword_Index; //keyword -> 文件偏移
    BlockList<61> author_Index; // author -> 文件偏移

    std::vector<std::string> splitKeyword(const std::string& keywords);

public:
    BookManager():books_("books.dat"),isbn_Index("isbn_Index"),bookname_Index("bookname_Index"),
    keyword_Index("keyword_Index"),author_Index("author_Index"){}
    bool fileExist(){
        ifstream check("books.dat",std::ios::in | std::ios::binary);
        bool exists = check.is_open();
        check.close();
        return exists;
    }
    void openBookManager(){
        books_.open();
        isbn_Index.openFile();
        bookname_Index.openFile();
        keyword_Index.openFile();
        author_Index.openFile();
    }
    void initBookManager(){
        books_.initialise();
        isbn_Index.initialise();
        bookname_Index.initialise();
        keyword_Index.initialise();
        author_Index.initialise();
    }

    //根据bookname/isbn/keyword/author找书，返回文件偏移量或者一组文件偏移量
    std::vector<int> find_bookname(const std::string&);
    int find_isbn(const std::string&);
    std::vector<int> find_keyword(const std::string&);
    std::vector<int> find_author(const std::string&);
    //根据文件偏移量打印图书信息
    void printBook(int);
    void printBooks(const std::vector<int>&);
    void printAll();
    //购买指定数量的指定图书，以浮点数输出购买图书所需的总金额
    double buyBook(int,int);
    void importBook(int offset,int quantity);
    int addBook(const std::string&);
    //根据文件偏移量返回相应信息
    const std::string getISBN(int);
    const std::string getBookName(int);
    const std::string getAuthor(int);
    const std::string getKeyword(int);
    const int getQuantity(int);
    void modify_isbn(const std::string&,const std::string&,int);
    void modify_bookname(const std::string&,const std::string&,int);
    void modify_author(const std::string&,const std::string&,int);
    void modify_keyword(const std::string&,const std::string&,int);
    //读取和修改图书信息的对外接口
    void readBook(Book& target,int offset);
    void updateBook(Book& target,int offset);
};