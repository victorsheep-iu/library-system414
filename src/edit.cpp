#include "book.h"
#include <iostream>
#include <string>

/**
 * 删除图书信息
 * 按编号查找；考虑头结点，用 prev 指针记录前驱
 */
book* deleteBook(book *head) {
    int id = readInt("请输入要删除的图书编号：");
    book *prev = head;
    book *p = head->next;
    while (p != NULL && p->id != id) {
        prev = p;
        p = p->next;
    }
    if (p == NULL) {
        std::cout << "没有这本书，删除失败！\n";
        return head;
    }
    if (p->borrowed) {
        std::cout << "该书当前已借出，请先归还再删除！\n";
        return head;
    }
    prev->next = p->next;
    std::cout << "删除成功！已删除《" << p->name << "》。\n";
    delete p;
    return head;
}

/**
 * 修改图书信息
 * 按编号查找，选择要修改的字段；不允许修改借阅状态
 */
book* updateBook(book *head) {
    int id = readInt("请输入要修改的图书编号：");
    book *p = findById(head, id);
    if (p == NULL) {
        std::cout << "没有这本书，修改失败！\n";
        return head;
    }
    std::cout << "找到图书：\n";
    printHeader();
    printBook(p);
    std::cout << "请选择要修改的内容：1-书名  2-作者  3-出版社  4-价格  0-取消\n";
    int choice = readInt("请选择：");
    std::cout << "当前值：" ;
    if (choice == 1) {
        std::cout << p->name << "\n";
        std::cout << "请输入新书名：";
        std::string v; std::getline(std::cin, v);
        p->name = trim(v);
        std::cout << "修改成功！\n";
    } else if (choice == 2) {
        std::cout << p->author << "\n";
        std::cout << "请输入新作者：";
        std::string v; std::getline(std::cin, v);
        p->author = trim(v);
        std::cout << "修改成功！\n";
    } else if (choice == 3) {
        std::cout << p->press << "\n";
        std::cout << "请输入新出版社：";
        std::string v; std::getline(std::cin, v);
        p->press = trim(v);
        std::cout << "修改成功！\n";
    } else if (choice == 4) {
        std::cout << p->price << "\n";
        p->price = readDouble("请输入新价格：");
        std::cout << "修改成功！\n";
    } else if (choice == 0) {
        std::cout << "已取消修改。\n";
    } else {
        std::cout << "输入有误，修改取消！\n";
    }
    return head;
}

/**
 * 插入新图书
 * 编号重复时拒绝；否则尾插到链表末尾，借阅标志初始为未借出
 */
void insertBook(book *head) {
    int id = readInt("请输入新图书编号：");
    if (findById(head, id) != NULL) {
        std::cout << "已经有这本书了（编号重复），插入失败！\n";
        return;
    }
    book *node = new book();
    node->id = id;
    std::cout << "请输入书名：";
    std::string v; std::getline(std::cin, v);
    node->name = trim(v);
    std::cout << "请输入作者：";
    std::getline(std::cin, v);
    node->author = trim(v);
    std::cout << "请输入出版社：";
    std::getline(std::cin, v);
    node->press = trim(v);
    node->price = readDouble("请输入价格：");
    node->borrowerNo = "0";
    node->borrowed = false;
    node->borrowCount = 0;
    node->next = NULL;

    book *tail = head;
    while (tail->next != NULL) tail = tail->next;
    tail->next = node;

    std::cout << "新增成功！新增图书信息如下：\n";
    printHeader();
    printBook(node);
}
