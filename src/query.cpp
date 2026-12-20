#include "book.h"
#include <iostream>
#include <string>
#include <cctype>

// 辅助：按编号查找结点，找到返回指针，未找到返回 NULL
book* findById(book *head, int id) {
    book *p = head->next;
    while (p != NULL) {
        if (p->id == id) return p;
        p = p->next;
    }
    return NULL;
}

// 转小写副本：只处理 ASCII 字母，中文等多字节字符（>127）原样保留
static std::string toLowerCopy(const std::string &s) {
    std::string r = s;
    for (size_t i = 0; i < r.size(); ++i) {
        r[i] = (char)std::tolower((unsigned char)r[i]);
    }
    return r;
}

// 判断子串 sub 是否为 s 的一部分（部分匹配，英文不区分大小写）
static bool contains(const std::string &s, const std::string &sub) {
    return toLowerCopy(s).find(toLowerCopy(sub)) != std::string::npos;
}

// 按编号查询
void selectById(book *head) {
    int id = readInt("请输入要查询的图书编号：");
    book *p = findById(head, id);
    if (p != NULL) {
        std::cout << "找到图书：\n";
        printHeader();
        printBook(p);
    } else {
        std::cout << "没有这本书！\n";
    }
}

// 按书名部分查询（英文不区分大小写）
void selectByName(book *head) {
    std::cout << "请输入要查询的书名（支持部分匹配）：";
    std::string name;
    std::getline(std::cin, name);
    name = trim(name);
    if (name.empty()) {
        std::cout << "输入不能为空，已取消查询！\n";
        return;
    }
    int found = 0;
    book *p = head->next;
    while (p != NULL) {
        if (contains(p->name, name)) {
            if (found == 0) printHeader();
            printBook(p);
            found++;
        }
        p = p->next;
    }
    if (found == 0) {
        std::cout << "没有这本书！\n";
    } else {
        std::cout << "共找到 " << found << " 本图书。\n";
    }
}

// 按作者部分查询（英文不区分大小写）
void selectByAuthor(book *head) {
    std::cout << "请输入要查询的作者（支持部分匹配）：";
    std::string author;
    std::getline(std::cin, author);
    author = trim(author);
    if (author.empty()) {
        std::cout << "输入不能为空，已取消查询！\n";
        return;
    }
    int found = 0;
    book *p = head->next;
    while (p != NULL) {
        if (contains(p->author, author)) {
            if (found == 0) printHeader();
            printBook(p);
            found++;
        }
        p = p->next;
    }
    if (found == 0) {
        std::cout << "没有这本书！\n";
    } else {
        std::cout << "共找到 " << found << " 本图书。\n";
    }
}

// 查询全部图书
void selectAll(book *head) {
    printBooks(head);
}

// 进入查询子菜单
void select(book *head) {
    while (true) {
        std::cout << "\n---- 查询图书信息 ----\n";
        std::cout << "1-按编号查询  2-按书名查询  3-按作者查询  4-查询全部  0-返回上级\n";
        int choice = readInt("请选择：");
        if (choice == 1) selectById(head);
        else if (choice == 2) selectByName(head);
        else if (choice == 3) selectByAuthor(head);
        else if (choice == 4) selectAll(head);
        else if (choice == 0) break;
        else std::cout << "输入有误，请重新输入！\n";
        if (choice != 0) pauseScreen();
    }
}
