/**
 * file.cpp —— 文件模块：读取 books.txt 构建链表、保存链表、释放内存
 * 文件格式：编号|书名|作者|出版社|价格|借阅人编号|借阅标志|借阅次数
 * 读取时统计总行数、空行/纯空格行数、格式错误行数，便于发现脏数据。
 */
#include "book.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <iomanip>

book* reader(const string &filename) {
    book *head = new book();          // 头结点
    head->next = nullptr;
    head->id = 0;

    ifstream fin(filename.c_str());
    if (!fin.is_open()) {
        cout << "警告：无法打开文件 " << filename << "，将以空数据启动。\n";
        return head;
    }

    string line;
    int total = 0;        // 文件总行数
    int success = 0;      // 成功载入的记录数
    int blank = 0;        // 空行与纯空格行
    int skipped = 0;      // 字段不足的格式错误行

    while (getline(fin, line)) {
        total++;
        // 去掉首尾空白：空行、只有空格/制表符的行、行尾的 \r 都在这里被清掉
        line = trim(line);
        if (line.empty()) {
            blank++;
            continue;
        }

        string fields[8];
        stringstream ss(line);
        string field;
        int n = 0;
        while (getline(ss, field, '|') && n < 8) {
            fields[n++] = trim(field);
        }
        if (n < 7) {              // 前 7 个字段必须有
            skipped++;
            continue;
        }

        book *node = new book();
        node->id = atoi(fields[0].c_str());
        node->name = fields[1];
        node->author = fields[2];
        node->press = fields[3];
        node->price = atof(fields[4].c_str());
        node->borrowerNo = fields[5];
        node->borrowed = (fields[6] == "1");
        node->borrowCount = (n >= 8) ? atoi(fields[7].c_str()) : 0;

        // 尾插法：保持文件中原有顺序
        book *tail = head;
        while (tail->next != nullptr) tail = tail->next;
        tail->next = node;
        node->next = nullptr;
        success++;
    }
    fin.close();

    // 行数统计日志：读了多少行、装了几条、丢了几行，一眼能对上
    cout << "读取文件 " << filename << "：共 " << total << " 行，成功加载 "
              << success << " 条图书信息";
    if (blank > 0) cout << "，跳过空行/纯空格行 " << blank << " 行";
    if (skipped > 0) cout << "，跳过格式错误的行 " << skipped << " 行";
    cout << "。\n";

    return head;
}

/**
 * 将图书信息写入文件（覆盖写）
 */
void infoToFile(book *head, const string &filename) {
    ofstream fout(filename.c_str());
    if (!fout.is_open()) {
        cout << "保存失败：无法打开文件 " << filename << "！\n";
        return;
    }

    // 价格统一保留两位小数，和界面输出、数据文件格式保持一致
    fout << fixed << setprecision(2);

    int count = 0;
    book *p = head->next;
    while (p != nullptr) {
        fout << p->id << '|' << p->name << '|' << p->author << '|'
             << p->press << '|' << p->price << '|'
             << (p->borrowed ? p->borrowerNo : "0") << '|'
             << (p->borrowed ? 1 : 0) << '|'
             << p->borrowCount << '\n';
        count++;
        p = p->next;
    }
    fout.close();
    cout << "保存成功！已将 " << count << " 条图书信息写入 " << filename << "。\n";
}

/**
 * 释放链表内存
 */
void freeList(book *head) {
    book *p = head;
    while (p != nullptr) {
        book *next = p->next;
        delete p;
        p = next;
    }
}
