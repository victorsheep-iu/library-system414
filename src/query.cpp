/**
 * query.cpp —— 查询模块：按编号 / 书名 / 作者 / 全部查询
 * 字符串匹配统一走 contains：支持部分匹配，英文不区分大小写，中文按字节原样保留。
 */
#include "book.h"
#include <iostream>
#include <string>
#include <cctype>

// 辅助：按编号查找结点，找到返回指针，未找到返回 nullptr
book* findById(book *head, int id) {
    book *p = head->next;
    while (p != nullptr) {
        if (p->id == id) return p;
        p = p->next;
    }
    return nullptr;
}

// 转小写副本：只处理 ASCII 字母，中文等多字节字符（>127）原样保留
static string toLowerCopy(const string &s) {
    string r = s;
    for (size_t i = 0; i < r.size(); ++i) {
        r[i] = (char)tolower((unsigned char)r[i]);
    }
    return r;
}

// 判断子串 sub 是否为 s 的一部分（部分匹配，英文不区分大小写）
static bool contains(const string &s, const string &sub) {
    return toLowerCopy(s).find(toLowerCopy(sub)) != string::npos;
}

// 按编号查询
void selectById(book *head) {
    int id = readInt("请输入要查询的图书编号：");
    book *p = findById(head, id);
    if (p != nullptr) {
        cout << "找到图书：\n";
        printHeader();
        printBook(p);
    } else {
        cout << "没有这本书！\n";
    }
}

// 按书名部分查询（英文不区分大小写）
void selectByName(book *head) {
    cout << "请输入要查询的书名（支持部分匹配）：";
    string name;
    getline(cin, name);
    name = trim(name);
    if (name.empty()) {
        cout << "输入不能为空，已取消查询！\n";
        return;
    }
    int found = 0;
    book *p = head->next;
    while (p != nullptr) {
        if (contains(p->name, name)) {
            if (found == 0) printHeader();
            printBook(p);
            found++;
        }
        p = p->next;
    }
    if (found == 0) {
        cout << "没有这本书！\n";
    } else {
        cout << "共找到 " << found << " 本图书。\n";
    }
}

// 按作者部分查询（英文不区分大小写）
void selectByAuthor(book *head) {
    cout << "请输入要查询的作者（支持部分匹配）：";
    string author;
    getline(cin, author);
    author = trim(author);
    if (author.empty()) {
        cout << "输入不能为空，已取消查询！\n";
        return;
    }
    int found = 0;
    book *p = head->next;
    while (p != nullptr) {
        if (contains(p->author, author)) {
            if (found == 0) printHeader();
            printBook(p);
            found++;
        }
        p = p->next;
    }
    if (found == 0) {
        cout << "没有这本书！\n";
    } else {
        cout << "共找到 " << found << " 本图书。\n";
    }
}

// 查询全部图书
void selectAll(book *head) {
    printBooks(head);
}

// 进入查询子菜单
void select(book *head) {
    while (true) {
        cout << "\n---- 查询图书信息 ----\n";
        cout << "1-按编号查询  2-按书名查询  3-按作者查询  4-查询全部  0-返回上级\n";
        int choice = readInt("请选择：");
        if (choice == 1) selectById(head);
        else if (choice == 2) selectByName(head);
        else if (choice == 3) selectByAuthor(head);
        else if (choice == 4) selectAll(head);
        else if (choice == 0) break;
        else cout << "输入有误，请重新输入！\n";
        if (choice != 0) pauseScreen();
    }
}
