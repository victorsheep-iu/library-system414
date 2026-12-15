#include "book.h"
#include <iostream>
#include <vector>

// 保存结点的数据域（不含 next）
struct BookData {
    int id;
    std::string name, author, press;
    double price;
    std::string borrowerNo;
    bool borrowed;
    int borrowCount;
};

static BookData capture(book *p) {
    BookData d;
    d.id = p->id; d.name = p->name; d.author = p->author; d.press = p->press;
    d.price = p->price; d.borrowerNo = p->borrowerNo;
    d.borrowed = p->borrowed; d.borrowCount = p->borrowCount;
    return d;
}

static void apply(book *p, const BookData &d) {
    p->id = d.id; p->name = d.name; p->author = d.author; p->press = d.press;
    p->price = d.price; p->borrowerNo = d.borrowerNo;
    p->borrowed = d.borrowed; p->borrowCount = d.borrowCount;
}

/**
 * 插入排序：对单链表结点的数据域排序，不改变链表指针结构
 * byPrice = false 按编号升序；true 按价格升序
 * 时间复杂度：最坏与平均 O(n^2)，最好（原本已有序）O(n)
 */
static void insertionSort(book *head, bool byPrice) {
    std::vector<book*> nodes;
    for (book *p = head->next; p != NULL; p = p->next) nodes.push_back(p);

    for (size_t i = 1; i < nodes.size(); ++i) {
        BookData key = capture(nodes[i]);
        size_t j = i;
        while (j > 0) {
            BookData prev = capture(nodes[j - 1]);
            bool greater = byPrice ? (prev.price > key.price) : (prev.id > key.id);
            if (!greater) break;
            apply(nodes[j], prev);
            --j;
        }
        apply(nodes[j], key);
    }
}

// 按编号排序
void sortById(book *head) {
    if (head->next == NULL) {                  // 空表：没有数据可排
        std::cout << "图书馆里没有书，无法排序！\n";
        return;
    }
    if (head->next->next == NULL) {            // 只有 1 条记录：无需排序
        std::cout << "当前只有 1 条记录，无需排序，内容如下：\n";
        printBooks(head);
        return;
    }
    insertionSort(head, false);
    std::cout << "按编号排序完成（升序）：\n";
    printBooks(head);
}

// 按价格排序
void sortByPrice(book *head) {
    if (head->next == NULL) {
        std::cout << "图书馆里没有书，无法排序！\n";
        return;
    }
    if (head->next->next == NULL) {
        std::cout << "当前只有 1 条记录，无需排序，内容如下：\n";
        printBooks(head);
        return;
    }
    insertionSort(head, true);
    std::cout << "按价格排序完成（升序）：\n";
    printBooks(head);
}

// 进入排序子菜单
void sort(book *head) {
    while (true) {
        std::cout << "\n---- 图书排序 ----\n";
        std::cout << "1-按编号排序  2-按价格排序  0-返回上级\n";
        int choice = readInt("请选择：");
        if (choice == 1) sortById(head);
        else if (choice == 2) sortByPrice(head);
        else if (choice == 0) break;
        else std::cout << "输入有误，请重新输入！\n";
        if (choice != 0) pauseScreen();
    }
}
