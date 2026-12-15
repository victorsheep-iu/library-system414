#include "book.h"
#include <iostream>
#include <iomanip>
#include <limits>
#include <algorithm>
#include <cctype>

// 去除字符串首尾空白
std::string trim(const std::string &s) {
    size_t start = 0;
    while (start < s.size() && std::isspace((unsigned char)s[start])) start++;
    size_t end = s.size();
    while (end > start && std::isspace((unsigned char)s[end - 1])) end--;
    return s.substr(start, end - start);
}

// 安全读取整数：输入非法时清空缓冲并提示重输；输入流耗尽返回 0（退出）
int readInt(const std::string &prompt) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        if (std::cin.eof()) return 0;    // 输入流结束，避免非交互环境死循环
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "输入有误，请输入整数！\n";
    }
}

// 安全读取浮点数：输入流耗尽返回 0
double readDouble(const std::string &prompt) {
    double value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        if (std::cin.eof()) return 0.0;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "输入有误，请输入数字！\n";
    }
}

// 暂停并等待用户按键（若输入流已耗尽则直接返回，避免非交互环境下空转）
void pauseScreen() {
    std::cout << "\n按回车键继续..." << std::endl;
    if (std::cin.eof()) return;          // 输入流结束（如重定向输入）时不再等待
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

// 初始化系统界面（主菜单）
void init() {
    std::cout << "========================================\n";
    std::cout << "        图书管理系统  v1.0\n";
    std::cout << "========================================\n";
    std::cout << "  1. 查询图书信息\n";
    std::cout << "  2. 删除图书信息\n";
    std::cout << "  3. 修改图书信息\n";
    std::cout << "  4. 插入图书信息\n";
    std::cout << "  5. 图书排序\n";
    std::cout << "  6. 图书借阅\n";
    std::cout << "  7. 图书归还\n";
    std::cout << "  8. 借阅统计与报表\n";
    std::cout << "  9. 保存图书信息\n";
    std::cout << "  0. 退出系统\n";
    std::cout << "----------------------------------------\n";
    std::cout << "请选择功能编号：";
}

// 表格分隔线宽度
static const std::string SEP(100, '-');

// 输出表格表头
void printHeader() {
    std::cout << SEP << "\n";
    std::cout << std::left
              << std::setw(8)  << "编号"
              << std::setw(24) << "书名"
              << std::setw(22) << "作者"
              << std::setw(22) << "出版社"
              << std::setw(10) << "价格"
              << std::setw(10) << "状态"
              << "\n";
    std::cout << SEP << "\n";
}

// 输出某一本图书信息
void printBook(book *p) {
    if (p == NULL) return;
    std::cout << std::left << std::fixed << std::setprecision(2)
              << std::setw(8)  << p->id
              << std::setw(24) << p->name
              << std::setw(22) << p->author
              << std::setw(22) << p->press
              << std::setw(10) << p->price
              << std::setw(10) << (p->borrowed ? "已借出" : "未借出");
    if (p->borrowed) {
        std::cout << " (借书人:" << p->borrowerNo << ")";
    }
    std::cout << "\n";
}

// 输出全部图书信息
void printBooks(book *head) {
    if (head == NULL || head->next == NULL) {
        std::cout << "图书馆里没有书！\n";
        return;
    }
    printHeader();
    book *p = head->next;
    while (p != NULL) {
        printBook(p);
        p = p->next;
    }
    std::cout << "----------------------------------------------------------------------------------------\n";
}
