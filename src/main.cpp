/**
 * main.cpp —— 主程序：菜单调度、启动加载与退出保存
 * 采用模块化设计，主函数只负责串起流程，各功能实现放在独立源文件中。
 */
#include "book.h"
#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // Windows 控制台默认使用 GBK(936)，这里切换为 UTF-8，保证中文输出正常显示
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const string dataFile = "data/books.txt";

    // 启动时从文件加载初始数据
    book *head = reader(dataFile);

    bool dirty = false;   // 标记数据是否被修改过

    while (true) {
        init();
        int choice = readInt("");

        if (choice == 0) {
            if (dirty) {
                cout << "检测到数据有改动，是否保存到文件？(1-保存 0-不保存)：";
                int save = readInt("");
                if (save == 1) infoToFile(head, dataFile);
            }
            cout << "感谢使用，再见！\n";
            break;
        }

        switch (choice) {
        case 1: select(head); break;
        case 2: deleteBook(head); dirty = true; break;
        case 3: updateBook(head); dirty = true; break;
        case 4: insertBook(head); dirty = true; break;
        case 5: sort(head); dirty = true; break;
        case 6: borrowBook(head); dirty = true; break;
        case 7: returnBook(head); dirty = true; break;
        case 8: statistics(head); break;
        case 9: infoToFile(head, dataFile); dirty = false; break;
        case 10: queryBorrower(head); break;
        case 11: borrowerOverview(head); break;
        case 12: checkBorrowConsistency(head); break;
        default: cout << "输入有误，请输入 0~12 之间的数字！\n"; break;
        }
        if (choice != 0) pauseScreen();
    }

    freeList(head);
    return 0;
}
