#include "Parser.hpp"
#include "LogManager.hpp"
#include "Statement.hpp"
#include <sstream>
#include <unordered_map>
#include <cctype>
#include <charconv>
#include <system_error>
#include <iomanip>
#include <set>

void Parser::check_userID(const std::string& str){
    if(!str.empty() && str.size() <= 30) {
        for(char ch:str){
            if(!std::isalnum(ch) && ch != '_') throw OperationResult::ParseError;
        }
        return;
    }
    throw OperationResult::ParseError;
}

void Parser::check_userName(const std::string& username){
    if(!username.empty() && username.size() <= 30) {
        for(unsigned char ch:username){
            if(ch < 0x21 || ch > 0x7E) throw OperationResult::ParseError;
        }
        return;
    }
    throw OperationResult::ParseError;
}

int Parser::parse_privilege(const std::string& privilege){
    if(privilege == "0" || privilege == "1" || privilege == "3" || privilege == "7") return stoi(privilege);
    throw OperationResult::ParseError;
}

void Parser::check_isbn(const std::string& isbn) {
    if(!isbn.empty() && isbn.size() <= 20){
        for(unsigned char ch:isbn){
            if(ch < 0x21 || ch > 0x7E) throw OperationResult::ParseError;
        }
        return;
    }
    throw OperationResult::ParseError;
}

void Parser::check_bookName(const std::string& str){
    if(str.empty() || str.size() > 60) throw OperationResult::ParseError;
    for(unsigned char ch:str){
        if(ch < 0x21 || ch > 0x7E || ch == '"') throw OperationResult::ParseError;
    }
    return;
}


int Parser::parse_quantity(const std::string& x){
    if(x.empty() || x.size() > 10 || x.find_first_not_of("0123456789") != std::string::npos){
        throw OperationResult::ParseError;
    }
    int quantity = 0;
    const char* end = x.data() + x.size();
    auto [ptr,error] = std::from_chars(x.data(),end,quantity);
    //成功返回errc{}
    if(error != std::errc{} || ptr != end || quantity <= 0)  throw OperationResult::ParseError;
    return quantity;
}

int Parser::parse_count(const std::string& x){
    if(x.empty() || x.size() > 10 || x.find_first_not_of("0123456789") != std::string::npos){
        throw OperationResult::ParseError;
    }
    int count = 0;
    const char* end = x.data() + x.size();
    auto [ptr,error] = std::from_chars(x.data(),end,count);
    //成功返回errc{}
    if(error != std::errc{} || ptr != end)  throw OperationResult::ParseError;
    return count;
}

double Parser::parse_price(const std::string& x){
    if (x.empty() || x.size() > 13 || x.find_first_not_of("0123456789.") != std::string::npos) {
        throw OperationResult::ParseError;
    }
    double price = 0;
    const char* end = x.data() + x.size();
    auto [ptr,error] = std::from_chars(x.data(),end,price,std::chars_format::fixed);
    if(error != std::errc{} || ptr != end)  throw OperationResult::ParseError;
    return price;
}

double Parser::parse_totalCost(const std::string& x){
    if (x.empty() || x.size() > 13 || x.find_first_not_of("0123456789.") != std::string::npos) {
        throw OperationResult::ParseError;
    }
    double cost = 0;
    const char* end = x.data() + x.size();
    auto [ptr,error] = std::from_chars(x.data(),end,cost,std::chars_format::fixed);
    if(error != std::errc{} || ptr != end || cost <= 0)  throw OperationResult::ParseError;
    return cost;
}

bool Parser::check_keyWord(const std::string& str){
    std::istringstream iss(str);
    std::string word;
    std::set<std::string> keywords;
    if(str.back() == '|') throw OperationResult::ParseError;
    while(std::getline(iss,word,'|')){
        if(word.empty()) throw OperationResult::ParseError;
        if(!(keywords.insert(word).second) || keywords.size() > 1) throw OperationResult::ParseError; //insert返回std::pair，第二个值为bool，false表示没有成功插入
    }
    return true;
}

bool Parser::check_keyWords(const std::string& str){
    std::istringstream iss(str);
    std::string word;
    std::set<std::string> keywords;
    if(str.back() == '|') throw OperationResult::ParseError;
    while(std::getline(iss,word,'|')){
        if(word.empty()) throw OperationResult::ParseError;
        if(!(keywords.insert(word).second)) throw OperationResult::ParseError; //insert返回std::pair，第二个值为bool，false表示没有成功插入
    }
    return true;
}
std::unique_ptr<Statement> Parser::parseLine(const std::string& line){
    if(line.find('\t') != std::string::npos) throw OperationResult::ParseError;
    std::istringstream input(line);
    input >> std::ws;
    std::string cmd;
    input >> cmd;
    using Handler = std::unique_ptr<Statement> (*)(std::istringstream&);
    static const std::unordered_map<std::string,Handler> handlers{
        {"quit",      &Parser::parseQuit},
        {"exit",      &Parser::parseExit},
        {"su",        &Parser::parseSu},
        {"logout",    &Parser::parseLogout},
        {"register",  &Parser::parseRegister},
        {"passwd",    &Parser::parsePasswd},
        {"useradd",   &Parser::parseUserAdd},
        {"delete",    &Parser::parseDelete},
        {"show",      &Parser::parseShow},
        {"buy",       &Parser::parseBuy},
        {"select",    &Parser::parseSelect},
        {"modify",    &Parser::parseModify},
        {"import",    &Parser::parseImport},
        {"log",       &Parser::parseLog},
        {"report",    &Parser::parseReport},
    };
    auto it = handlers.find(cmd);
    if(it == handlers.end()) throw OperationResult::ParseError;
    return it -> second(input);
}

std::unique_ptr<Statement> Parser::parseQuit(std::istringstream& input) {
    input >> std::ws;
    if(!input.eof()) throw OperationResult::ParseError;
    return std::make_unique<QuitStmt>();
}

std::unique_ptr<Statement> Parser::parseExit(std::istringstream& input) {
    input >> std::ws;
    if(!input.eof()) throw OperationResult::ParseError;
    return std::make_unique<QuitStmt>();
}

std::unique_ptr<Statement> Parser::parseSu(std::istringstream& input) {
    //throw OperationResult::ParseError;
    std::string userID;
    if(!(input >> userID)) throw OperationResult::ParseError;
    check_userID(userID);
    std::optional<std::string> passwd;
    std::string word;
    if(input >> word){
        check_userID(word);
        passwd = word;
        if(input >> word) throw OperationResult::ParseError;
    }
    return std::make_unique<SuStmt>(userID,passwd);
}

std::unique_ptr<Statement> Parser::parseLogout(std::istringstream& input) {
    input >> std::ws;
    if(!input.eof()) throw OperationResult::ParseError;
    return std::make_unique<LogoutStmt>();
}

std::unique_ptr<Statement> Parser::parseRegister(std::istringstream& input) {
    std::string userID,passwd,userName;
    if(!(input >> userID >> passwd >> userName)) throw OperationResult::ParseError;
    check_userID(userID); 
    check_userID(passwd);
    check_userName(userName);
    input >> std::ws;//先跳过空格，再检查是否到达行尾，否则会误判
    if(!input.eof()) throw OperationResult::ParseError;
    return std::make_unique<RegisterStmt> (userID,passwd,userName);
}

std::unique_ptr<Statement> Parser::parsePasswd(std::istringstream& input) {
    std::string userID,first,second;
    if(!(input >> userID >> first)) throw OperationResult::ParseError;
    check_userID(first);
    if(input >> second) {
        check_userID(second);
        input >> std::ws;
        if(!input.eof()) throw OperationResult::ParseError;
        return std::make_unique<PasswdStmt>(userID,first,second);
    }
    return std::make_unique<PasswdStmt>(userID,std::nullopt,first);
}

std::unique_ptr<Statement> Parser::parseUserAdd(std::istringstream& input) {
    std::string UserID, Password, privilegeToken, Username;
    if(!(input >> UserID >> Password >> privilegeToken >> Username)) throw OperationResult::ParseError;
    input >> std::ws;
    if(!input.eof()) throw OperationResult::ParseError;
    const int Privilege = parse_privilege(privilegeToken);
    check_userID(UserID);
    check_userID(Password);
    check_userName(Username);
    return std::make_unique<UseraddStmt>(UserID,Password,Privilege,Username);

}

std::unique_ptr<Statement> Parser::parseDelete(std::istringstream& input) {
    std::string UserID;
    if(input >> UserID) {
        check_userID(UserID);
        input >> std::ws;
        if(input.eof()) return std::make_unique<DeleteStmt>(UserID);
    }
    throw OperationResult::ParseError;
}

std::unique_ptr<Statement> Parser::parseShow(std::istringstream& input) {
    input >> std::ws;
    if(input.eof()) {
        return std::make_unique<ShowStmt> (std::nullopt,std::nullopt,std::nullopt,std::nullopt);
    }
    else{
        if(input.peek() == '-'){
            std::string line;
            std::getline(input,line);
            if(line.find('=') == std::string::npos) throw OperationResult::ParseError;
            std::istringstream iss(line);
            std::string option,value;
            std::getline(iss,option,'=');
            if(option == "-ISBN") {
                if(iss.peek() == ' ' ||!(iss >> value)) throw OperationResult::ParseError;
                check_isbn(value);
            }
            else if(option == "-name" || option == "-author" || option == "-keyword") {
                if(iss.peek() != '"' || !(iss >> std::quoted(value,'"','\0'))) throw OperationResult::ParseError;
                check_bookName(value); //是否符合字符要求
                if(option == "-keyword") check_keyWord(value); //如果为keyword 检查是否有重复 是否出现多个关键词
            }
            else throw OperationResult::ParseError;
            iss >> std::ws;
            if(!iss.eof()) throw OperationResult::ParseError;
            if(option == "-ISBN") {
                return std::make_unique<ShowStmt>(value,std::nullopt,std::nullopt,std::nullopt);
            }
            else if(option == "-name") {
                return std::make_unique<ShowStmt> (std::nullopt,value,std::nullopt,std::nullopt);
            }
            else if(option == "-author") {
                return std::make_unique<ShowStmt> (std::nullopt,std::nullopt,value,std::nullopt);
            }
            else if(option == "-keyword"){
                return std::make_unique<ShowStmt> (std::nullopt,std::nullopt,std::nullopt,value);
            }
        }
        else{
            std::string word;
            if(!(input >> word) || word != "finance")  throw OperationResult::ParseError;
            std::string countToken;
            if(input >> countToken){
                int count = parse_count(countToken);
                input >> std::ws;
                if(!input.eof()) throw OperationResult::ParseError;
                return std::make_unique<ShowFinanceStmt> (count);
            }
            return std::make_unique<ShowFinanceStmt> (std::nullopt);
        }
    }
    return nullptr;
}

std::unique_ptr<Statement> Parser::parseBuy(std::istringstream& input) {
    std::string isbn,quantityToken;
    if(!(input >> isbn >> quantityToken)) throw OperationResult::ParseError;
    check_isbn(isbn);
    int quantity = parse_quantity(quantityToken);
    input >> std::ws;
    if(!input.eof())  throw OperationResult::ParseError;
    return std::make_unique<BuyStmt>(isbn,quantity);
}

std::unique_ptr<Statement> Parser::parseSelect(std::istringstream& input) {
    std::string isbn;
    if(!(input >> isbn)) throw OperationResult::ParseError;
    check_isbn(isbn);
    input >> std::ws;
    if(!input.eof()) throw OperationResult::ParseError;
    return std::make_unique<SelectStmt> (isbn);
}

std::unique_ptr<Statement> Parser::parseModify(std::istringstream& input) {
    input >> std::ws;
    std::string line;
    std::getline(input,line);
    //只允许空格和可见ASCII字符
    for (unsigned char ch : line) {
        if (ch < 0x20 || ch > 0x7E) {
            throw OperationResult::ParseError;
        }
    }
    if(line.find('=') == std::string::npos || line[0] != '-') throw OperationResult::ParseError;
    std::istringstream iss(line);
    std::string option,value;
    bool isbn = false;
    bool name = false;
    bool author = false;
    bool keyword = false;
    bool price = false;
    std::optional<std::string> ISBN,bookName,Author,keyWord;
    ISBN = bookName = Author = keyWord = std::nullopt;
    std::optional<double> Price = std::nullopt;
    while(std::getline(iss,option,'=')){
        if(option == "-ISBN"){
            if(isbn || iss.peek() == ' ' || !(iss >> value)) throw OperationResult::ParseError;
            check_isbn(value);
            isbn = true;
            ISBN = value;
            if(iss.peek() == ' '){
                iss >> std::ws;
                continue;
            }
            else{
                if(iss.eof()) break;
                else throw OperationResult::ParseError;
            }
        }
        else if(option == "-name"){
            if(name || iss.peek() != '"' || !(iss >> std::quoted(value,'"','\0'))) throw OperationResult::ParseError;
            check_bookName(value);
            name = true;
            bookName = value;
            if(iss.peek() == ' '){
                iss >> std::ws;
                continue;
            }
            else{
                if(iss.eof()) break;
                else throw OperationResult::ParseError;
            }
        }
        else if(option == "-author"){
            if(author || iss.peek() != '"' || !(iss >> std::quoted(value,'"','\0'))) throw OperationResult::ParseError;
            check_bookName(value);
            author = true;
            Author = value;
            if(iss.peek() == ' '){
                iss >> std::ws;
                continue;
            }
            else{
                if(iss.eof()) break;
                else throw OperationResult::ParseError;
            }
        }
        else if(option == "-keyword"){
            if(keyword || iss.peek() != '"' || !(iss >> std::quoted(value,'"','\0'))) throw OperationResult::ParseError;
            check_bookName(value);
            check_keyWords(value);
            keyword = true;
            keyWord = value;
            if(iss.peek() == ' '){
                iss >> std::ws;
                continue;
            }
            else{
                if(iss.eof()) break;
                else throw OperationResult::ParseError;
            }
        }
        else if(option == "-price"){
            if(price || iss.peek() == ' ' || !(iss >> value)) throw OperationResult::ParseError;
            Price = parse_price(value);
            price = true;
            if(iss.peek() == ' '){
                iss >> std::ws;
                continue;
            }
            else{
                if(iss.eof()) break;
                else throw OperationResult::ParseError;
            }
        }
        else throw OperationResult::ParseError;
    }
    return std::make_unique<ModifyStmt> (ISBN,bookName,Author,keyWord,Price);
}

std::unique_ptr<Statement> Parser::parseImport(std::istringstream& input) {
    std::string quantityToken,costToken;
    if(!(input >> quantityToken >> costToken)) throw OperationResult::ParseError;
    int quantity = parse_quantity(quantityToken);
    double cost = parse_totalCost(costToken);
    input >> std::ws;
    if(!input.eof()) throw OperationResult::ParseError;
    return std::make_unique<ImportStmt> (quantity,cost);
}

std::unique_ptr<Statement> Parser::parseLog(std::istringstream& input) {
    input >> std::ws;
    if(!input.eof()) throw OperationResult::ParseError;
    return std::make_unique<LogStmt> ();
}

std::unique_ptr<Statement> Parser::parseReport(std::istringstream& input) {
    std::string target;
    if(!(input >> target)) throw OperationResult::ParseError;
    if(target == "finance") return parseReportFinance(input);
    else if(target == "employee") return parseReportEmployee(input);
    else throw OperationResult::ParseError;
}

std::unique_ptr<Statement> Parser::parseReportFinance(std::istringstream& input) {
    input >> std::ws;
    if(!input.eof()) throw OperationResult::ParseError;
    return std::make_unique<ReportFinanceStmt>();
}

std::unique_ptr<Statement> Parser::parseReportEmployee(std::istringstream& input) {
    input >> std::ws;
    if(!input.eof()) throw OperationResult::ParseError;
    return std::make_unique<ReportEmployeeStmt>();
}
