#ifndef BOOK_H
#define BOOK_H
#include <string>

using namespace std;

/**
 * 图书结点结构体（单链表）
 * 数据域：编号、书名、作者、出版社、价格、借阅人编号、借阅标志、累计借阅次数
 * 指针域：next 指向下一个结点
 */
typedef struct libraryBook {
    int id;                      // 图书编号
    string name;            // 书名
    string author;          // 作者
    string press;           // 出版社
    double price;                // 价格
    string borrowerNo;      // 借阅人编号，"0" 表示未借出
    bool borrowed;               // 借阅标志，true 表示已借出
    int borrowCount;             // 累计借阅次数（特色功能用）
    struct libraryBook *next;    // 指向下一个结点
} book;

/* ===== 界面模块 ===== */
void init();                                    // 初始化系统界面，输出主菜单
void printBooks(book *head);                    // 输出全部图书信息
void printBook(book *p);                        // 输出某一本图书信息
void printHeader();                             // 输出表格表头

/* ===== 查询模块 ===== */
void select(book *head);                        // 进入查询子菜单
void selectById(book *head);                    // 按编号查询
void selectByName(book *head);                  // 按书名部分查询
void selectByAuthor(book *head);                // 按作者部分查询
void selectAll(book *head);                     // 查询全部图书
book* findById(book *head, int id);             // 辅助：按编号查找结点（返回指针）

/* ===== 增删改模块 ===== */
book* deleteBook(book *head);                   // 删除图书信息
book* updateBook(book *head);                   // 修改图书信息
void insertBook(book *head);                    // 插入新图书到链表末尾

/* ===== 排序模块 ===== */
void sort(book *head);                          // 进入排序子菜单
void sortById(book *head);                      // 按编号排序（升序）
void sortByPrice(book *head);                   // 按价格排序（升序）

/* ===== 借阅模块 ===== */
book* borrowBook(book *head);                   // 借阅图书
book* returnBook(book *head);                   // 归还图书

/* ===== 统计模块（特色功能） ===== */
void statistics(book *head);                    // 借阅统计与报表
void queryBorrower(book *head);                 // 借阅人情况查询（按借书人编号查在借图书）
void borrowerOverview(book *head);              // 在借情况总览（按借书人分组）
void checkBorrowConsistency(book *head);        // 借阅数据一致性检查

/* ===== 文件模块 ===== */
book* reader(const string &filename);      // 从文件读取图书信息，返回头结点
void infoToFile(book *head, const string &filename); // 将图书信息写入文件
void freeList(book *head);                      // 释放链表内存

/* ===== 工具函数 ===== */
void pauseScreen();                             // 暂停并等待用户按键
int readInt(const string &prompt);         // 安全读取整数，输入非法时提示重输
double readDouble(const string &prompt);   // 安全读取浮点数
string trim(const string &s);         // 去除字符串首尾空白

#endif
