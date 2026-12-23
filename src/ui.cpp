/**
 * ui.cpp —— 界面与输入工具：主菜单、表格输出、安全读数和暂停
 * 输入函数遇到流结束直接返回，避免重定向输入时死循环。
 */
#include "book.h"
#include <iostream>
#include <iomanip>
#include <limits>
#include <algorithm>
#include <cctype>

// 去除字符串首尾空白
string trim(const string &s) {
    size_t start = 0;
    while (start < s.size() && isspace((unsigned char)s[start])) start++;
    size_t end = s.size();
    while (end > start && isspace((unsigned char)s[end - 1])) end--;
    return s.substr(start, end - start);
}

// 安全读取整数：输入非法时清空缓冲并提示重输；输入流耗尽返回 0（退出）
int readInt(const string &prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        if (cin.eof()) return 0;    // 输入流结束，避免非交互环境死循环
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "输入有误，请输入整数！\n";
    }
}

// 安全读取浮点数：输入流耗尽返回 0
double readDouble(const string &prompt) {
    double value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        if (cin.eof()) return 0.0;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "输入有误，请输入数字！\n";
    }
}

// 暂停并等待用户按键（若输入流已耗尽则直接返回，避免非交互环境下空转）
void pauseScreen() {
    cout << "\n按回车键继续..." << endl;
    if (cin.eof()) return;          // 输入流结束（如重定向输入）时不再等待
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// 初始化系统界面（主菜单）
void init() {
    cout << "========================================\n";
    cout << "        图书管理系统  v1.0\n";
    cout << "========================================\n";
    cout << "  1. 查询图书信息\n";
    cout << "  2. 删除图书信息\n";
    cout << "  3. 修改图书信息\n";
    cout << "  4. 插入图书信息\n";
    cout << "  5. 图书排序\n";
    cout << "  6. 图书借阅\n";
    cout << "  7. 图书归还\n";
    cout << "  8. 借阅统计与报表\n";
    cout << "  9. 保存图书信息\n";
    cout << " 10. 借阅人情况查询\n";
    cout << " 11. 在借情况总览\n";
    cout << " 12. 借阅数据一致性检查\n";
    cout << "  0. 退出系统\n";
    cout << "----------------------------------------\n";
    cout << "请选择功能编号：";
}

// 表格分隔线宽度
static const string SEP(100, '-');

// 输出表格表头
void printHeader() {
    cout << SEP << "\n";
    cout << left
              << setw(8)  << "编号"
              << setw(24) << "书名"
              << setw(22) << "作者"
              << setw(22) << "出版社"
              << setw(10) << "价格"
              << setw(10) << "状态"
              << "\n";
    cout << SEP << "\n";
}

// 输出某一本图书信息
void printBook(book *p) {
    if (p == nullptr) return;
    cout << left << fixed << setprecision(2)
              << setw(8)  << p->id
              << setw(24) << p->name
              << setw(22) << p->author
              << setw(22) << p->press
              << setw(10) << p->price
              << setw(10) << (p->borrowed ? "已借出" : "未借出");
    if (p->borrowed) {
        cout << " (借书人:" << p->borrowerNo << ")";
    }
    cout << "\n";
}

// 输出全部图书信息
void printBooks(book *head) {
    if (head == nullptr || head->next == nullptr) {
        cout << "图书馆里没有书！\n";
        return;
    }
    printHeader();
    book *p = head->next;
    while (p != nullptr) {
        printBook(p);
        p = p->next;
    }
    cout << "----------------------------------------------------------------------------------------\n";
}
