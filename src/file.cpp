#include "book.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>

/**
 * 从文件读取图书信息，构建带头结点的单链表
 * 文件格式：编号|书名|作者|出版社|价格|借阅人编号|借阅标志|借阅次数
 * 返回头结点指针；文件不存在或为空时返回只含头结点的空链表
 */
book* reader(const std::string &filename) {
    book *head = new book();          // 头结点
    head->next = NULL;
    head->id = 0;

    std::ifstream fin(filename.c_str());
    if (!fin.is_open()) {
        std::cout << "警告：无法打开文件 " << filename << "，将以空数据启动。\n";
        return head;
    }

    std::string line;
    int success = 0, skipped = 0;
    while (std::getline(fin, line)) {
        line = trim(line);
        if (line.empty()) continue;

        std::string fields[8];
        std::stringstream ss(line);
        std::string field;
        int n = 0;
        while (std::getline(ss, field, '|') && n < 8) {
            fields[n++] = trim(field);
        }
        if (n < 7) {              // 前 7 个字段必须有
            skipped++;
            continue;
        }

        book *node = new book();
        node->id = std::atoi(fields[0].c_str());
        node->name = fields[1];
        node->author = fields[2];
        node->press = fields[3];
        node->price = std::atof(fields[4].c_str());
        node->borrowerNo = fields[5];
        node->borrowed = (fields[6] == "1");
        node->borrowCount = (n >= 8) ? std::atoi(fields[7].c_str()) : 0;

        // 尾插法：保持文件中原有顺序
        book *tail = head;
        while (tail->next != NULL) tail = tail->next;
        tail->next = node;
        node->next = NULL;
        success++;
    }
    fin.close();

    if (success > 0) {
        std::cout << "已从 " << filename << " 加载 " << success << " 条图书信息。\n";
    }
    if (skipped > 0) {
        std::cout << "跳过 " << skipped << " 条格式错误的记录。\n";
    }
    return head;
}

/**
 * 将图书信息写入文件（覆盖写）
 */
void infoToFile(book *head, const std::string &filename) {
    std::ofstream fout(filename.c_str());
    if (!fout.is_open()) {
        std::cout << "保存失败：无法打开文件 " << filename << "！\n";
        return;
    }

    int count = 0;
    book *p = head->next;
    while (p != NULL) {
        fout << p->id << '|' << p->name << '|' << p->author << '|'
             << p->press << '|' << p->price << '|'
             << (p->borrowed ? p->borrowerNo : "0") << '|'
             << (p->borrowed ? 1 : 0) << '|'
             << p->borrowCount << '\n';
        count++;
        p = p->next;
    }
    fout.close();
    std::cout << "保存成功！已将 " << count << " 条图书信息写入 " << filename << "。\n";
}

/**
 * 释放链表内存
 */
void freeList(book *head) {
    book *p = head;
    while (p != NULL) {
        book *next = p->next;
        delete p;
        p = next;
    }
}
