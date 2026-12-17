/**
 * sort.cpp —— 排序模块：按编号升序、按价格升序
 *
 * 关键设计：只在数据域上排序，绝不交换 next 指针。
 * 原因是单链表的顺序完全由 next 决定，交换指针时要同步维护前驱指向，
 * 少改一处，链就在中间被切断又重接，排完看着是升序、字段却串了位。
 * 现在的做法是：把所有结点指针按原顺序收进 vector，插入排序只搬运 8 个数据字段，
 * 链接关系从头到尾不变 —— 出错的面积从"整条链"缩小到"一次数据拷贝"。
 *
 * 两处边界分支（空表 / 只有 1 条）在两个排序函数里各写一遍，没有抽成公共函数：
 * 提示语要区分"没有书可排"和"只有一条不用排"，抽出来反而要在函数里再分支，
 * 保持现在这样直白更好读，代价只有四行重复代码。
 */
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
 *
 * 内层循环的写法：每轮把当前结点的数据整体 capture 成 key，然后从右往左比较，
 * 比自己大的记录就 apply 右移一位；直到遇到不大于 key 的位置，再把 key 写回。
 * 这样只用到一次临时变量，不需要额外的数据副本数组，空间仍是 O(n)（vector 存指针）。
 * 相等时不交换（判断用的是严格大于），所以同价的两条记录保持录入顺序 —— 稳定排序。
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
