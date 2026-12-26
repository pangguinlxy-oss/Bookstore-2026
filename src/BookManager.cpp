#include "BookManager.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>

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
    printBooks(offsets);
}

double BookManager::buyBook(const std::string &isbn, int quantity) {
    int offset = isbn_Index.Find(isbn);
    Book target;
    books_.read(target, offset);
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

const std::string BookManager::getISBN(int offset) {
    Book target;
    books_.read(target, offset);
    return target.ISBN;
}

const std::string BookManager::getBookName(int offset) {
    Book target;
    books_.read(target, offset);
    return target.BookName;
}

const std::string BookManager::getAuthor(int offset) {
    Book target;
    books_.read(target, offset);
    return target.Author;
}

const std::string BookManager::getKeyword(int offset) {
    Book target;
    books_.read(target, offset);
    return target.Keyword;
}

const int BookManager::getQuantity(int offset) {
    Book target;
    books_.read(target, offset);
    return target.Quantity;
}
void BookManager::modify_isbn(const std::string &updated,
                              const std::string &original, int offset) {
    Book book;
    books_.read(book, offset);
    strcpy(book.ISBN, updated.c_str());
    books_.update(book, offset);
    isbn_Index.Delete({original, offset});
    isbn_Index.Insert(updated, offset);
}
void BookManager::modify_bookname(const std::string &updated,
                                  const std::string &original, int offset) {
    Book book;
    books_.read(book, offset);
    strcpy(book.BookName, updated.c_str());
    books_.update(book, offset);
    bookname_Index.Delete({original, offset});
    bookname_Index.Insert(updated, offset);
}

void BookManager::modify_author(const std::string &updated,
                                const std::string &original, int offset) {
    Book book;
    books_.read(book, offset);
    strcpy(book.Author, updated.c_str());
    books_.update(book, offset);
    author_Index.Delete({original, offset});
    author_Index.Insert(updated, offset);
}

void BookManager::modify_keyword(const std::string &updated,
                                 const std::string &original, int offset) {
    Book book;
    books_.read(book, offset);
    strcpy(book.Keyword, updated.c_str());
    books_.update(book, offset);
    std::vector<std::string> old_keywords = splitKeyword(original);
    std::vector<std::string> new_keywords = splitKeyword(updated);
    for (auto item : old_keywords) {
        keyword_Index.Delete({item, offset});
    }
    for (auto item : new_keywords) {
        keyword_Index.Insert({item, offset});
    }
}

void BookManager::modify_price(double newPrice, int offset) {
    Book book;
    books_.read(book, offset);
    book.Price = newPrice;
    books_.update(book, offset);
}