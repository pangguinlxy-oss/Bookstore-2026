#include "BookManager.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>
#include "LogManager.hpp"

std::vector<std::string>
BookManager::splitKeyword(const std::string &keywords) {
    std::vector<std::string> res;
    std::istringstream iss(keywords);
    std::string word;
    while (std::getline(iss, word, '|')) {
        res.push_back(word);
    }
    return res;
}

std::vector<int> BookManager::find_bookname(const std::string &bookname) {
    return bookname_Index.FindAll(bookname);
}
int BookManager::find_isbn(const std::string &isbn) {
    return isbn_Index.Find(isbn);
}
std::vector<int> BookManager::find_keyword(const std::string &keyword) {
    return keyword_Index.FindAll(keyword);
}
std::vector<int> BookManager::find_author(const std::string &author) {
    return author_Index.FindAll(author);
}
void BookManager::printBook(int offset) {
    Book target;
    books_.read(target, offset);
    std::cout << target.ISBN << '\t' << target.BookName << '\t' << target.Author
              << '\t' << target.Keyword << '\t' << std::fixed
              << std::setprecision(2) << target.Price << '\t' << target.Quantity
              << '\n';
}

void BookManager::readBook(Book& target,int offset){
    books_.read(target,offset);
}

void BookManager::updateBook(Book& target,int offset){
    books_.update(target,offset);
}
void BookManager::printBooks(const std::vector<int> &offsets) {
    std::vector<Book> books;
    books.reserve(offsets.size());
    Book target;
    for (auto offset : offsets) {
        books_.read(target, offset);
        books.push_back(target);
    }
    std::sort(books.begin(), books.end(), [](const Book &a, const Book &b) {
        return std::strcmp(a.ISBN, b.ISBN) < 0;
    });
    for (const Book &book : books) {
        std::cout << book.ISBN << '\t' << book.BookName << '\t' << book.Author  << '\t' 
                  << book.Keyword << '\t' << std::fixed << std::setprecision(2)
                  << book.Price << '\t' << book.Quantity << '\n';
    }
}

void BookManager::printAll() {
    std::vector<int> offsets;
    isbn_Index.enumerate(offsets);
    if (offsets.empty()) {
        std::cout << '\n';
        return;
    }
    for(auto offset:offsets){
        printBook(offset);
    }
}

double BookManager::buyBook(int offset, int quantity) {
    Book target;
    books_.read(target, offset);
    if(quantity > target.Quantity) throw OperationResult::ExecutionError;
    target.Quantity -= quantity;
    std::cout << std::fixed << std::setprecision(2) << target.Price * quantity
              << '\n';
    books_.update(target, offset);
    return target.Price * quantity;
}

void BookManager::importBook(int offset, int quantity) {
    Book book;
    books_.read(book, offset);
    book.Quantity += quantity;
    books_.update(book, offset);
}
// 创建仅拥有 [ISBN] 信息的新图书,返回文件偏移量
int BookManager::addBook(const std::string &isbn) {
    Book new_book{};
    strcpy(new_book.ISBN, isbn.c_str());
    int offset = books_.write(new_book);
    isbn_Index.Insert({isbn, offset});
    return offset;
}

const int BookManager::getQuantity(int offset) {
    Book target;
    books_.read(target, offset);
    return target.Quantity;
}
void BookManager::modify_isbn(const std::string &updated,
                              const std::string &original, int offset) {
    isbn_Index.Delete({original, offset});
    isbn_Index.Insert(updated, offset);
}
void BookManager::modify_bookname(const std::string &updated,
                                  const std::string &original, int offset) {
    bookname_Index.Delete({original, offset});
    bookname_Index.Insert(updated, offset);
}

void BookManager::modify_author(const std::string &updated,
                                const std::string &original, int offset) {
    author_Index.Delete({original, offset});
    author_Index.Insert(updated, offset);
}

void BookManager::modify_keyword(const std::string &updated,
                                 const std::string &original, int offset) {
    std::vector<std::string> old_keywords = splitKeyword(original);
    std::vector<std::string> new_keywords = splitKeyword(updated);
    for(const auto& old:old_keywords){
        if(std::find(new_keywords.begin(),new_keywords.end(),old) == new_keywords.end()){
            keyword_Index.Delete({old,offset});
        }
    }
    for(const auto& new_word: new_keywords) {
        if(std::find(old_keywords.begin(),old_keywords.end(),new_word) == old_keywords.end()){
            keyword_Index.Insert({new_word,offset});
        }
    }
}
