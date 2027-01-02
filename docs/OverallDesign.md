# 书店管理系统

### 作者：罗昕玥

## 1. 程序功能概述

一个通过命令行交互的书店管理系统，提供账户管理、图书管理、日志管理等功能。系统支持嵌套登录，根据当前登陆账户的权限提供相关服务。账户、图书、交易记录和系统操作日志保存在文件中。
- **游客**可以注册和登录账户。
- **顾客**在游客权限的基础上，还可以查询和购买图书，并修改账户密码。
- **员工**在顾客权限的基础上，还可以选择图书，然后录入、修改和进货，或者创建权限更低的账户。
- **店主**在员工权限的基础上，还可以删除账户、查询财务收支、生成财务报表和员工工作报告、查看系统日志。

## 2.程序主体逻辑

程序从`main()`进入，创建`BookStore`对象，调用`run()`函数启动。`BookStore` 持有登录栈、`Parser`、`AccountManager`、`BookManager` 和 `LogManager`。

**1. 启动与初始化。** `run()` 根据 `books.dat` 是否能打开，判断系统是否为首次启动。若首次启动，则各模块初始化记录和索引文件，创建最高权限账户 `root`; 若再次启动，则直接打开已有文件。登录栈从空状态开始。

**2. 读取与解析。** `run()` 逐行读取标准输入并跳过纯空格行。`Parser` 检查命令文法和参数格式，成功时返回 `std::unique_ptr<Statement>`，失败时抛出解析异常。

**3. 执行与输出。** `run()` 通过 `ExecutionContext` 将登录栈和各 `Manager` 的引用传给 `Statement::execute()`。`Statement`保存本条命令的参数，并调用相关 `Manager` 执行操作。若命令因权限不足、图书不存在等原因执行失败，`execute()` 抛出执行异常。

**4. 记录操作日志。** `BookStore::run()` 在处理每条非空白命令前取得当前操作者，在本轮处理结果确定后调用 `LogManager`，将操作者、命令摘要和处理结果追加到系统日志文件。解析失败和执行失败也记录结果.

**5. 退出。** 读到 EOF 或收到合法的 `quit`、`exit` 命令时，`run()` 结束。登录栈随本次运行结束而清空，已经写入文件的业务数据可在下次启动时继续使用。

## 3.代码文件结构

```text
src/
├── main.cpp                          创建 BookStore 并调用 run()
├── BookStore.hpp / BookStore.cpp     管理登录栈，负责初始化、命令循环和日志记录
├── ExecutionContext.hpp              封装登录栈和各个模块
├── Parser.hpp / Parser.cpp           检查命令文法和参数格式，构造 Statement 对象
├── Validator.hpp                     提供 expect() 链式参数校验
├── Statement.hpp / Statement.cpp     检查并执行合法命令
├── AccountManager.hpp / .cpp         账户查询、身份验证、账户管理
├── BookManager.hpp / .cpp            图书查询、信息修改、库存管理
├── LogManager.hpp / .cpp             系统日志、财务记录和工作报表
├── LRUCache.hpp                      按文件偏移缓存块头和完整块，按 LRU 淘汰
└── storage/                          文件读写与索引
    ├── MemoryRiver.hpp               按文件偏移读写记录的模板类
    └── BlockList.hpp                 基于 MemoryRiver 的块状链表模板
```

`main()` 创建 `BookStore` 并调用 `run()`。`BookStore` 持有登录栈、`Parser` 和三个 `Manager`。每读入一条命令，`run()` 调用 `Parser` 构造对应的 `Statement` 派生类对象，再通过基类接口调用 `execute()`。`execute()` 通过 `ExecutionContext` 获取登录栈和 `Manager` 的引用，执行相关操作。各 `Manager` 管理自己的文件读写，财务记录和系统日志通过 `MemoryRiver` 顺序追加。

## 4.功能设计

### 功能描述

| 功能模块 | 对应命令 | 主要处理与结果 |
|---|---|---|
| 账户管理 | `su`、`logout`、`register`、`passwd`、`useradd`、`delete` | 登录和登出更新登录栈，账户维护更新账户文件。 |
| 图书查询 | `show` | 支持全量查询及按 ISBN、书名、作者或单个关键词查询。结果按 ISBN 字典升序输出，没有匹配项时输出一个空行。 |
| 图书维护 | `select`、`modify` | `select` 按 ISBN 选书，查无此书时创建记录。`modify` 在原位置更新指定字段，并维护对应索引。 |
| 销售与进货 | `buy`、`import` | `buy` 按给定 ISBN 和数量扣减库存、记录收入，`import` 为当前选中的图书增加库存并记录支出。 |
| 财务与日志 | `show finance`、`report finance`、`report employee`、`log` | 汇总指定笔数的交易，生成财务报表和员工工作报告，展示系统操作日志 |
| 程序控制 | `quit`、`exit` | 结束命令循环并退出程序。 |

### 功能结构图

```text
书店管理系统
├── 账户管理
│   ├── 登录与登出
│   └── 账户维护
│       ├── 密码修改
│       ├── 账户创建
│       └── 账户删除
├── 图书管理
│   ├── 图书查询
│   ├── 图书维护
│   └── 销售与进货
├── 财务与日志
│   ├── 汇总收入支出
│   ├── 生成财务报表
│   ├── 生成工作报告
│   └── 展示系统日志
└── 程序控制
```

## 5.数据库设计

### 1. 数据文件

系统使用文件保存账户、图书、财务交易和系统日志。各 Manager 负责读写自己的记录与索引。

| 文件 | 模块 | 数据 | 存储与访问方式 |
|---|---|---|---|
| `accounts.dat` | `AccountManager` | 用户 ID、用户名、密码、权限 |  `MemoryRiver<Account>` 保存账户记录，根据账户索引定位。 |
| `books.dat` | `BookManager` | ISBN、书名、作者、关键词、单价、库存、总成本字段 | 通过 `MemoryRiver<Book>` 保存图书记录，根据图书索引定位。 |
| `finance.dat` | `LogManager` | 操作者ID、收支类型、交易金额 |  `MemoryRiver<FinanceRecord>` 按交易完成顺序追加记录。 |
| `operations.dat` | `LogManager` | 操作者账号和权限、命令类型、操作对象、执行结果 | 按命令处理顺序追加。员工工作报告从系统操作日志中筛选生成。 |

### 2.索引文件

| 索引文件 | 键 | 值 |
|---|---|---|
| `account_index.dat` | 用户 ID | 账户记录在 `accounts.dat` 中的偏移 |
| `isbn_Index` | ISBN | 图书记录在 `books.dat` 中的偏移 |
| `bookname_Index` | 完整书名 | 同名图书的记录偏移 |
| `author_Index` | 完整作者名 | 同作者图书的记录偏移 |
| `keyword_Index` | 单个关键词 | 包含该关键词的图书记录偏移 |

文件记录的偏移在图书信息更新时保持稳定。

### 3.运行时内存数据

登录栈使用 vector 保存，每个元素记录账号ID、选书状态和用户权限。程序启动时登录栈为空，退出时清空。

## 6.类与结构体设计

### 类设计

#### 主程序

```cpp
class BookStore {
private:
    std::vector<LogInEntry> loginStack;
    Parser parser_;
    BookManager bookManager_;
    AccountManager accountManager_;
    LogManager logManager_;

public:
    // 初始化或打开数据文件，逐条解析命令、填写日志、执行并记录结果。
    void run();
    //打开已有文件
    void openAll();
    //首次初始化
    void initBookStore();
};
```

#### 命令解析

```cpp
class Parser {
private:
    // 按命令解析参数，构造相应的 Statement 派生对象。
    static std::unique_ptr<Statement> parseQuit(std::istringstream& input);
    static std::unique_ptr<Statement> parseExit(std::istringstream& input);
    static std::unique_ptr<Statement> parseSu(std::istringstream& input);
    static std::unique_ptr<Statement> parseLogout(std::istringstream& input);
    static std::unique_ptr<Statement> parseRegister(std::istringstream& input);
    static std::unique_ptr<Statement> parsePasswd(std::istringstream& input);
    static std::unique_ptr<Statement> parseUserAdd(std::istringstream& input);
    static std::unique_ptr<Statement> parseDelete(std::istringstream& input);
    static std::unique_ptr<Statement> parseShow(std::istringstream& input);
    static std::unique_ptr<Statement> parseBuy(std::istringstream& input);
    static std::unique_ptr<Statement> parseSelect(std::istringstream& input);
    static std::unique_ptr<Statement> parseModify(std::istringstream& input);
    static std::unique_ptr<Statement> parseImport(std::istringstream& input);
    static std::unique_ptr<Statement> parseLog(std::istringstream& input);
    static std::unique_ptr<Statement> parseReport(std::istringstream& input);
    static std::unique_ptr<Statement> parseReportFinance(std::istringstream& input);
    static std::unique_ptr<Statement> parseReportEmployee(std::istringstream& input);

    // 字符串字段校验，失败时抛出解析异常。
    static void check_userID(const std::string&);
    static void check_userName(const std::string&);
    static void check_isbn(const std::string&);
    static void check_bookName(const std::string&);
    // 单个关键词和多关键词的校验。
    static bool check_keyWord(const std::string&);
    static bool check_keyWords(const std::string&);
    // 校验并转换数值参数，转换失败时抛出解析异常。
    static int parse_privilege(const std::string&);
    static int parse_quantity(const std::string&);
    static int parse_count(const std::string&);
    static double parse_price(const std::string&);
    static double parse_totalCost(const std::string&);

public:
    // 解析一行命令，按命令名分发并返回智能指针，失败时抛出异常
    std::unique_ptr<Statement> parseLine(const std::string& line);
};
```
```cpp
// 链式校验同一个值，任一检查失败时抛出异常。
template<class T>
class Validator {
public:
    explicit Validator(const T& value); 
    Validator& And; // 链式连接词，引用当前校验器
    Validator& Or;  // 链式连接词，引用当前校验器
    Validator& but; // 链式连接词，引用当前校验器
    Validator& Not(); // 对后续检查取反
    Validator& toBe(const T& other); // 检查值是否相等

    template<class U>
    Validator& toBe(); // 检查多态对象是否可向下转换为指定派生类型

    template<class First, class... Rest>
    Validator& toBeOneOf(const First& first, const Rest&... rest); // 检查是否等于至少一个候选值

    Validator& le(const T& other); // 检查是否小于等于给定值
    Validator& ge(const T& other); // 检查是否大于等于给定值
    Validator& toBeConsistedOf(const T& allowed); // 检查字符串的每个字符是否都在允许集合中
    Validator& toMatch(const T& pattern); // 检查整个字符串是否匹配正则表达式
};

template<class T>
Validator<T> expect(const T& value); 
```

#### 语句执行

`run()` 在解析成功后调用 `fillLog()`，由各派生类将命令名及操作摘要写入 `Log`，随后执行命令。`ShowStmt::fillLog()` 将 ISBN、书名、作者或关键词的筛选值写入 `log.target`，无筛选条件时填 `all`。`BuyStmt::fillLog()` 将 ISBN 和购买数量以空格连接后写入 `log.target`。

```cpp
class Statement {
private:
    std::string command;  // 命令名

protected:
    explicit Statement(std::string cmd); 

public:
    Statement() = default;          
    virtual ~Statement() = default; 
    // 通过 ExecutionContext 取得执行所需的状态并执行业务
    virtual void execute(ExecutionContext& context) = 0;
    virtual void fillLog(Log& log) const = 0; // 填写 log.command 和相应的 log.target
};
```

#### 账户、图书与日志模块

```cpp
//持有账户记录文件和账户索引文件，初始化时写入根账户和对应索引项。
class AccountManager {
private:
    MemoryRiver<Account> accounts_;
    BlockList<31> accountIndex;

public:
    AccountManager();         
    void openAccountManager(); // 打开已有账户记录和索引
    void initAccountManager(); // 初始化账户存储并写入根账户及索引
    int getPrivilege(const std::string& userID);        // 查询已存在账户的权限
    std::string getPassword(const std::string& userID);  // 读取已存在账户的密码
    int findAccount(const std::string& userID);          // 返回记录偏移，找不到时返回 -1
    void addAccount(const Account& target);              // 追加账户记录并建立索引
    void deleteAccount(int offset, const std::string& userID); // 按用户 ID 和记录偏移删除账户索引项
    void readAccount(Account& target, int offset);      // 按文件偏移读取账户记录
    void updateAccount(Account& new_object, int offset); // 在原文件偏移处写回账户记录
};
```

`PasswdStmt::execute()` 通过 `findAccount()` 取得账户记录的文件偏移，再用 `readAccount()` 读取记录。提供旧密码时，用已读取的记录验证密码。省略旧密码时，要求当前会话的权限为 7。校验通过后修改同一份记录，再用 `updateAccount()` 写回原偏移。

`DeleteStmt::execute()` 通过 `findAccount()` 取得目标账户的文件偏移，确认目标账户未出现在登录栈中后，将偏移和用户 ID 一起传给 `deleteAccount()`。该接口从 `account_index.dat` 删除对应索引项，原记录仍保留在 `accounts.dat` 中。同一用户 ID 再次注册时会追加新记录，并建立指向新偏移的索引。

```cpp
//持有图书记录文件及 ISBN、书名、关键词和作者索引
class BookManager {
private:
    MemoryRiver<Book> books_;
    BlockList<21> isbn_Index;
    BlockList<61> bookname_Index;
    BlockList<61> keyword_Index;
    BlockList<61> author_Index;
    std::vector<std::string> splitKeyword(const std::string& keywords); // 按竖线拆分关键词串

public:
    BookManager();         
    bool fileExist();      // 检查图书记录文件是否能打开
    void openBookManager(); // 打开已有图书记录和索引
    void initBookManager(); // 初始化图书记录和索引

    int find_isbn(const std::string& isbn);  // 返回记录偏移，找不到时返回 -1

    // 按书名、关键词或作者查找，返回所有匹配的记录偏移，找不到时返回空容器
    std::vector<int> find_bookname(const std::string& bookname);   
    std::vector<int> find_keyword(const std::string& keyword);
    std::vector<int> find_author(const std::string& author);

    void printBook(int offset);  // 按偏移读取并输出一本书
    void printBooks(const std::vector<int>& offsets); // 按 ISBN 字典升序输出给定记录
    void printAll();            // 输出全部记录

    // 库存不足时返回 std::nullopt
    std::optional<double> buyBook(int offset, int quantity); // 扣减库存、输出并返回成交金额
    void importBook(int offset, int quantity);              // 增加库存
    int addBook(const std::string& isbn);                // 创建只有ISBN 的记录并返回偏移

    // 根据新旧字段值维护相应索引；图书记录通过 updateBook() 写回
    void modify_isbn(const std::string& updated, const std::string& original, int offset);
    void modify_bookname(const std::string& updated, const std::string& original, int offset);
    void modify_author(const std::string& updated, const std::string& original, int offset);
    void modify_keyword(const std::string& updated, const std::string& original, int offset);
    // 按文件偏移读取或写回完整图书记录
    void readBook(Book& target, int offset);
    void updateBook(Book& target, int offset);
};
```

```cpp
//持有财务记录和系统操作日志
class LogManager {
private:
    MemoryRiver<FinanceRecord> finance_; // 文件头记录交易总笔数
    MemoryRiver<Log> operations;        // 文件头记录操作日志总条数
    static std::string resultToString(OperationResult res); // 将操作结果转换为文本
    static std::string typeToString(TradeType type);        // 将交易类型转换为收支符号
    int operations_cnt; // 当前操作日志总条数
    int finance_cnt; // 当前财务交易总笔数

public:
    LogManager();        
    ~LogManager(); // 析构时将两份内存计数分别写回对应文件头
    void openLogManager(); // 打开已有财务记录和操作日志
    void initLogManager(); // 初始化两个文件
    void addLog(const Log& log); // 追加操作日志并更新总条数
    void addFinanceRecord(const FinanceRecord& record); // 追加交易并更新总笔数
    void printFinanceSum(std::optional<int> count); // 计算并输出给定笔数的收支
    void printAllLog();      // 输出系统操作日志
    void printAllFinance();  // 输出逐笔财务记录
    void printAllEmployee(); // 输出员工报告
};
```

#### 文件存储与块状链表

```cpp
//管理一个二进制文件，文件头包含 info_len 个整数，按从 1 开始的编号读写。
template<class T, int info_len = 1>
class MemoryRiver {
private:
    std::fstream file;
    std::string file_name;
    int sizeofT = sizeof(T);
    bool writeAtEnd; // 文件流是否处于可连续追加的状态
    std::streamoff nextWriteOffset = 0; // 连续追加时下一条记录的起始偏移

public:
    MemoryRiver() = default;                      
    MemoryRiver(const std::string& file_name);     
    void open();                                  
    void close();                                 
    void initialise();                            // 首次启动时创建文件，写入值为 0 的文件头
    void get_info(int& tmp, int n);                // 读取文件头第 n 个整数
    void write_info(int tmp, int n);               // 改写文件头第 n 个整数
    int write(const T& t);                         // 追加记录并返回其起始偏移
    void update(T& t, const int index);            // 在给定偏移处写回记录
    void read(T& t, const int index);              // 读取给定偏移处的完整记录

    // 从给定偏移读取块头
    template<class Header>
    void readHeader(Header& t, const int index);
};
```

```cpp
// 以文件偏移为键的 LRU 缓存，队尾为最近使用项，超出容量时淘汰队头。
template<class T>
class LRUCache {
public:
    explicit LRUCache(std::size_t capacity);
    const T* findData(int offset);//命中时返回只读指针，未命中返回nullptr
    bool visitData(int offset,T& result); //命中时返回true并写入result，未命中返回false
    void putData(int offset, const T& value); // 更新或插入数据，移到队尾并处理容量淘汰
    void eraseData(int offset); // 删除指定偏移的缓存项，未找到时不做操作
    void clear(); // 清空缓存链表和查找表，不删除文件数据
};
```

```cpp
template<long long keyCapacity>
class BlockList {
private:
    MemoryRiver<Block> storage;
    LRUCache<BlockHeader> HeaderCache{1024}; // 按文件偏移缓存块头
    LRUCache<Block> BlockCache{8}; // 按文件偏移缓存完整块
    int head = -1;  // 首块的文件偏移，-1 表示空链表

public:
    explicit BlockList(const std::string& filename);
    void openFile(); // 清空缓存，打开文件并读取首块偏移
    void closeFile(); // 清空缓存并关闭文件
    void initialise(); // 清空缓存，创建索引文件并将首块偏移初始化为 -1

    void readHeaderCached(BlockHeader& result, int index); // 优先从缓存读取块头
    void readBlockCached(Block& result, int index); // 优先从缓存读取完整块，并更新块头缓存
    void updateBlockCached(Block& result, int index); // 写回文件并更新完整块和块头缓存
    int appendBlockCached(const Block& result); // 追加块、缓存数据并返回文件偏移

    // 按键与值插入或删除索引项
    void Insert(const std::string& key, int value);
    void Delete(const std::string& key, int value);

    int Find(const std::string& index);              // 查找唯一键，找不到时返回 -1
    std::vector<int> FindAll(const std::string& index); // 返回同键的全部值，找不到时返回空容器
    void enumerate(std::vector<int>& container);     // 按索引顺序将全部值追加到传入容器


    int locate(const Entry& target, int& previous);      // 定位目标所在块
    int lowerBound(const Block& block, const Entry& target); // 找块内首个不小于目标的下标
    int binarySearch(const Block& block, const Entry& target); // 精确查找，找不到时返回 -1
    void split(Block& block, int pos);                 // 写回当前块，容量超限时分裂
    void merge(Block& block, int pos, int prev_pos);    // 写回当前块，符合条件时合并相邻块
    void Insert(const Entry& entry);                   // 按内部索引项插入
    void Delete(const Entry& entry);                   // 按内部索引项删除
};
```

### 结构体设计

#### 登录状态与执行上下文

```cpp
//每次成功登录新增一个 LogInEntry
struct LogInEntry {
    std::string userID; 
    std::optional<int> selected = std::nullopt;  // 所选图书的记录偏移，未选书时为空
    int privilege = 0;
};

// 由 BookStore::run() 创建，命令通过其中的引用访问当前登录状态与业务模块。
struct ExecutionContext {
    std::vector<LogInEntry>& loginStack;  // 当前登录栈
    Parser& parser_;                    // 命令解析器
    BookManager& bookManager_;           // 图书管理模块
    AccountManager& accountManager_;     // 账户管理模块
    LogManager& logManager_;             // 财务和操作日志模块
    //quit 和 exit 使用 exitRequested 向主循环提出退出请求。
    bool exitRequested = false;
    bool commandFailed = false; // 由命令标记执行失败，主循环在下一条命令执行前重置
};
```

#### 账户与图书记录

```cpp

struct Account {
    char UserID[31];    
    char Password[31];  
    char Username[31]; 
    int privilege;      

    Account() = default;  
    Account(const std::string userId, const std::string passWord,
            const std::string userName, const std::string Privilege);
    Account(const std::string userId, const std::string passWord,
            const std::string userName, int Privilege);
};


struct Book {
    char ISBN[21];
    char BookName[61];
    char Author[61];    
    char Keyword[61]; 
    int Quantity;      
    double Price;      
    double TotalCost;  
};
```

#### 财务记录与系统操作日志

```cpp
enum class TradeType : std::uint8_t {
    Income,   
    Expense   
};


struct FinanceRecord {
    TradeType type;
    double amount;      
    char operator_[31]; // 交易发生时的操作者 ID
};

enum class OperationResult : std::uint8_t {
    Success,       
    ParseError,    
    ExecutionError  
};

// 操作者的账号及权限、命令名、操作对象和处理结果
struct Log {
    char operator_[31];  // 命令执行前的操作者 ID，游客为空字符串
    int privilege;       
    char command[21];    
    char target[61];     // 操作对象或命令参数摘要
    OperationResult result;
};
```

#### 索引项与文件块

每块最多保存 512 条有效索引项。块内数组多预留一个位置，用于插入后判断是否分块。容量决定索引块在文件中的二进制布局，由不同容量的程序生成的索引文件需要重建后才能使用。

```cpp
constexpr int CAPACITY = 512;

struct Entry {
    char index[keyCapacity]; // 索引键
    int value;               // 业务记录文件中的偏移

    Entry() = default;
    Entry(const std::string& str, int value);

    // 先比较索引键，键相同时比较文件偏移；相等要求两者均相等。
    friend bool operator<(const Entry& a, const Entry& b);
    friend bool operator==(const Entry& a, const Entry& b);
    friend bool operator<=(const Entry& a, const Entry& b);
};

//保存块内有效记录数、下一块偏移和当前块的最大索引项。
struct BlockHeader {
    int size = 0;   // 块内有效条目数
    int next = -1;  // 下一索引块的文件偏移，无后继时为 -1
    Entry max_Entry; // 当前块中最大的索引项
};

struct Block {
    BlockHeader header{};
    Entry data[CAPACITY + 1]; 
};
```

