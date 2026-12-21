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
    if (p == NULL) {
        std::cout << "没有这本书，借阅失败！\n";
        return head;
    }
    if (p->borrowed) {
        std::cout << "该书已借出（借书人：" << p->borrowerNo << "），不能重复借阅！\n";
        return head;
    }
    std::cout << "请输入借书人编号：";
    std::string no; std::getline(std::cin, no);
    no = trim(no);
    if (no.empty()) {    // 借书人编号为空时拒绝借阅，避免统计里出现空白借阅人
        std::cout << "无借书人编号，无法借阅！\n";
        return head;
    }

    p->borrowed = true;
    p->borrowerNo = no;
    p->borrowCount++;
    std::cout << "借书成功！所借图书信息如下：\n";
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
    if (p == NULL) {
        std::cout << "没有这本书，归还失败！\n";
        return head;
    }
    if (!p->borrowed) {
        std::cout << "该书未被借出，无需归还！\n";
        return head;
    }
    std::cout << "还书成功！《" << p->name << "》已归还（原借书人：" << p->borrowerNo << "）。\n";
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
    std::vector<book*> all;

    book *p = head->next;
    while (p != NULL) {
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

    std::cout << "\n========== 借阅统计报表 ==========\n";
    std::cout << "藏书总数：      " << total << " 本\n";
    std::cout << "在馆图书：      " << inLibrary << " 本\n";
    std::cout << "已借出图书：    " << borrowed << " 本\n";
    std::cout << "库存总价值：    ￥" << std::fixed << std::setprecision(2) << totalValue << " 元\n";
    std::cout << "已借出图书价值：￥" << borrowedValue << " 元\n";
    std::cout << "累计借阅次数：  " << totalBorrowTimes << " 次\n";
    if (total > 0) {
        std::cout << "借出率：        " << std::setprecision(1)
                  << (borrowed * 100.0 / total) << "%\n";
    }

    // 借阅排行：按 borrowCount 降序，次数相同按编号升序
    std::sort(all.begin(), all.end(), [](book *a, book *b) {
        if (a->borrowCount != b->borrowCount) return a->borrowCount > b->borrowCount;
        return a->id < b->id;
    });

    std::cout << "\n---- 图书借阅次数排行 ----\n";
    printHeader();
    int shown = 0;
    for (size_t i = 0; i < all.size() && shown < 10; ++i) {
        // 临时把 borrowCount 显示出来
        book tmp = *all[i];
        printBook(&tmp);
        std::cout << "    借阅次数：" << all[i]->borrowCount << "\n";
        shown++;
    }
    
   // ========== 新增：按作者分组统计的实现 ==========
    std::map<std::string, std::vector<book*>> authorGroup;
    p = head->next;
    while(p != nullptr){
        // 作者字段为空时单独归组，避免统计表里出现空行
        std::string key = p->author.empty() ? "(未知作者)" : p->author;
        authorGroup[key].push_back(p);
        p = p->next;
    }
    std::cout << "\n---- 按作者分组统计 ----\n";
    std::cout << std::left
              << std::setw(16) << "作者"
              << std::setw(8) << "总册数"
              << std::setw(8) << "在馆"
              << std::setw(8) << "借出"
              << std::setw(12) << "总借阅次数"
              << "\n";
    std::cout << "--------------------------------------------------------\n";
    for(auto &entry : authorGroup){
        std::string authorName = entry.first;
        auto &bookList = entry.second;
        int cntAll = bookList.size();
        int cntIn = 0, cntOut = 0;
        int sumBor = 0;
        for(book *bk : bookList){
            sumBor += bk->borrowCount;
            if(bk->borrowed) cntOut++;
            else cntIn++;
        }
        std::cout << std::left
                  << std::setw(16) << authorName
                  << std::setw(8) << cntAll
                  << std::setw(8) << cntIn
                  << std::setw(8) << cntOut
                  << std::setw(12) << sumBor
                  << "\n";
    }
    // ==========================================

    // 当前在借图书清单
    std::cout << "\n---- 当前在借图书 ----\n";
    int any = 0;
    p = head->next;
    while (p != NULL) {
        if (p->borrowed) {
            std::cout << "  《" << p->name << "》 — 借书人 " << p->borrowerNo << "\n";
            any++;
        }
        p = p->next;
    }
    if (!any) std::cout << "  当前没有借出的图书。\n";
    std::cout << "================================\n";
}
