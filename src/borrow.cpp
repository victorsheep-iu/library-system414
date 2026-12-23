/**
 * borrow.cpp —— 借阅、归还与特色统计模块
 * 借阅次数只在成功借出时累加；统计报表按总量、排行和作者分组三个角度汇总。
 */
#include "book.h"
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <map>

/**
 * 借阅图书
 * 未找到 -> 提示；已借出 -> 提示；未借出 -> 置为已借出，记录借阅人编号，借阅次数+1
 * 借书人编号不能为空；为空时输出“无法借阅”并拒绝本次借阅
 */
book* borrowBook(book *head) {
    int id = readInt("请输入要借阅的图书编号：");
    book *p = findById(head, id);
    if (p == nullptr) {
        cout << "没有这本书，借阅失败！\n";
        return head;
    }
    if (p->borrowed) {
        cout << "该书已借出（借书人：" << p->borrowerNo << "），不能重复借阅！\n";
        return head;
    }
    cout << "请输入借书人编号：";
    string no; getline(cin, no);
    no = trim(no);
    if (no.empty()) {    // 借书人编号为空时拒绝借阅，避免统计里出现空白借阅人
        cout << "无借书人编号，无法借阅！\n";
        return head;
    }

    p->borrowed = true;
    p->borrowerNo = no;
    p->borrowCount++;
    cout << "借书成功！所借图书信息如下：\n";
    printHeader();
    printBook(p);
    return head;
}

/**
 * 归还图书
 * 未找到 -> 提示；未借出 -> 提示；已借出 -> 置为未借出
 */
book* returnBook(book *head) {
    int id = readInt("请输入要归还的图书编号：");
    book *p = findById(head, id);
    if (p == nullptr) {
        cout << "没有这本书，归还失败！\n";
        return head;
    }
    if (!p->borrowed) {
        cout << "该书未被借出，无需归还！\n";
        return head;
    }
    cout << "还书成功！《" << p->name << "》已归还（原借书人：" << p->borrowerNo << "）。\n";
    p->borrowed = false;
    p->borrowerNo = "0";
    return head;
}

/**
 * 特色功能：借阅统计与报表
 * 1) 总体统计：藏书总数、在馆数、借出数、库存总价值、总借阅次数
 * 2) 借阅排行：按累计借阅次数降序输出 TOP N
 * 3) 按作者分组统计
 */
void statistics(book *head) {
    int total = 0, borrowed = 0, inLibrary = 0, totalBorrowTimes = 0;
    double totalValue = 0.0, borrowedValue = 0.0;
    vector<book*> all;

    book *p = head->next;
    while (p != nullptr) {
        total++;
        totalValue += p->price;
        totalBorrowTimes += p->borrowCount;
        if (p->borrowed) {
            borrowed++;
            borrowedValue += p->price;
        } else {
            inLibrary++;
        }
        all.push_back(p);
        p = p->next;
    }

    cout << "\n========== 借阅统计报表 ==========\n";
    cout << "藏书总数：      " << total << " 本\n";
    cout << "在馆图书：      " << inLibrary << " 本\n";
    cout << "已借出图书：    " << borrowed << " 本\n";
    cout << "库存总价值：    ￥" << fixed << setprecision(2) << totalValue << " 元\n";
    cout << "已借出图书价值：￥" << borrowedValue << " 元\n";
    cout << "累计借阅次数：  " << totalBorrowTimes << " 次\n";
    if (total > 0) {
        cout << "借出率：        " << setprecision(1)
                  << (borrowed * 100.0 / total) << "%\n";
    }

    // 借阅排行：按 borrowCount 降序，次数相同按编号升序
    sort(all.begin(), all.end(), [](book *a, book *b) {
        if (a->borrowCount != b->borrowCount) return a->borrowCount > b->borrowCount;
        return a->id < b->id;
    });

    cout << "\n---- 图书借阅次数排行 ----\n";
    printHeader();
    int shown = 0;
    for (size_t i = 0; i < all.size() && shown < 10; ++i) {
        // 临时把 borrowCount 显示出来
        book tmp = *all[i];
        printBook(&tmp);
        cout << "    借阅次数：" << all[i]->borrowCount << "\n";
        shown++;
    }
    
    // 按作者分组统计：以作者为键汇总册数、在馆/借出与借阅次数
    map<string, vector<book*>> authorGroup;
    p = head->next;
    while(p != nullptr){
        // 作者字段为空时单独归组，避免统计表里出现空行
        string key = p->author.empty() ? "（未知作者）" : p->author;
        authorGroup[key].push_back(p);
        p = p->next;
    }
    cout << "\n---- 按作者分组统计 ----\n";
    cout << left
              << setw(16) << "作者"
              << setw(8) << "总册数"
              << setw(8) << "在馆"
              << setw(8) << "借出"
              << setw(12) << "总借阅次数"
              << "\n";
    cout << "--------------------------------------------------------\n";
    for(auto &entry : authorGroup){
        string authorName = entry.first;
        auto &bookList = entry.second;
        int cntAll = bookList.size();
        int cntIn = 0, cntOut = 0;
        int sumBor = 0;
        for(book *bk : bookList){
            sumBor += bk->borrowCount;
            if(bk->borrowed) cntOut++;
            else cntIn++;
        }
        cout << left
                  << setw(16) << authorName
                  << setw(8) << cntAll
                  << setw(8) << cntIn
                  << setw(8) << cntOut
                  << setw(12) << sumBor
                  << "\n";
    }

    // 当前在借图书清单
    cout << "\n---- 当前在借图书 ----\n";
    int any = 0;
    p = head->next;
    while (p != nullptr) {
        if (p->borrowed) {
            cout << "  《" << p->name << "》 — 借书人 " << p->borrowerNo << "\n";
            any++;
        }
        p = p->next;
    }
    if (!any) cout << "  当前没有借出的图书。\n";
    cout << "================================\n";
}

/**
 * 特色功能：借阅人情况查询
 * 输入借书人编号，输出该借书人当前所借的全部图书；无在借记录时输出“没有借书”。
 * 只读链表，不修改任何结点或数据文件。
 */
void queryBorrower(book *head) {
    cout << "\n========== 借阅人情况查询 ==========\n";
    cout << "请输入借书人编号：";
    string no; getline(cin, no);
    no = trim(no);
    if (no.empty()) {
        cout << "借书人编号不能为空！\n";
        return;
    }

    vector<book*> borrowedBooks;
    book *p = head->next;
    while (p != nullptr) {
        if (p->borrowed && p->borrowerNo == no) borrowedBooks.push_back(p);
        p = p->next;
    }

    if (borrowedBooks.empty()) {
        cout << "没有借书\n";
        return;
    }

    cout << "借书人 " << no << " 当前共借 " << borrowedBooks.size() << " 本图书：\n";
    printHeader();
    for (book *bk : borrowedBooks) printBook(bk);
    cout << "================================\n";
}

/**
 * 特色功能：在借情况总览（按借书人分组）
 * 一次列出所有有在借图书的借书人、在借册数与书名清单，只读不改数据。
 */
void borrowerOverview(book *head) {
    cout << "\n========== 在借情况总览 ==========\n";
    map<string, vector<book*>> group;
    int totalBorrowed = 0;
    book *p = head->next;
    while (p != nullptr) {
        if (p->borrowed) {
            string key = p->borrowerNo.empty() ? "（空）" : p->borrowerNo;
            group[key].push_back(p);
            totalBorrowed++;
        }
        p = p->next;
    }
    if (group.empty()) {
        cout << "当前没有借出的图书。\n";
        return;
    }
    cout << "当前共有 " << totalBorrowed << " 本图书借出，涉及 "
              << group.size() << " 位借书人。\n";
    cout << "----------------------------------------\n";
    for (auto &entry : group) {
        cout << "借书人 " << entry.first << "：在借 " << entry.second.size() << " 本\n";
        for (book *bk : entry.second) {
            cout << "  " << bk->id << " 《" << bk->name << "》 ￥"
                      << fixed << setprecision(2) << bk->price << "\n";
        }
    }
    cout << "================================\n";
}

/**
 * 特色功能：借阅数据一致性检查
 * 只读扫描链表，检出“已借出但借书人编号缺失”“未借出但残留借书人编号”
 * 及“累计借阅次数为负”三类异常，便于管理员核对数据文件。
 */
void checkBorrowConsistency(book *head) {
    cout << "\n========== 借阅数据一致性检查 ==========\n";
    int issues = 0;
    book *p = head->next;
    while (p != nullptr) {
        string no = trim(p->borrowerNo);
        if (p->borrowed && (no.empty() || no == "0")) {
            cout << "  [异常] 编号 " << p->id << "《" << p->name
                      << "》：已借出但借书人编号为空或 0\n";
            issues++;
        } else if (!p->borrowed && !no.empty() && no != "0") {
            cout << "  [异常] 编号 " << p->id << "《" << p->name
                      << "》：未借出但残留借书人编号 " << no << "\n";
            issues++;
        }
        if (p->borrowCount < 0) {
            cout << "  [异常] 编号 " << p->id << "《" << p->name
                      << "》：累计借阅次数为负（" << p->borrowCount << "）\n";
            issues++;
        }
        p = p->next;
    }
    if (issues == 0) {
        cout << "未发现异常，借阅数据一致。\n";
    } else {
        cout << "共发现 " << issues << " 处异常，建议核对数据文件。\n";
    }
    cout << "================================\n";
}
