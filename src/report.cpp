#include <cstdio>
#include "report.h"
#include "course.h"

/*
 * report 模块：统计报表（模块负责人：丁）。
 *
 * 所有报表都只读输入数组并向屏幕输出，不修改课程/学生数据。
 * <cstdio> 是 C++ 风格的 C 标准库头；等价的 C 语言写法是 <stdio.h>。
 */

/* ---------- 1. 总览 ---------- */
/*
 * 统计并打印：
 *   - 课程数、学生数；
 *   - 所有学生 chosenCnt 的总和（选课总人次）；
 *   - 平均每人选课数；
 *   - 总容量、已用容量、满员课程数。
 * 满员课程数把“已选人数 >= 容量”的课程都算进去，溢出课程也算满员。
 * 复杂度：O(课程数 + 学生数)。
 */
void report_summary(const Course *courses, int courseCnt,
                    const Student *students, int studentCnt)
{
    int totalCapacity = 0, totalEnrolled = 0, fullCnt = 0;

    /* 累积容量和已选人数，同时统计满员课程。 */
    for (int i = 0; i < courseCnt; i++) {
        totalCapacity += courses[i].capacity;
        totalEnrolled += courses[i].enrolled;
        if (courses[i].enrolled >= courses[i].capacity) fullCnt++;
    }

    /* 选课总人次也可以从学生一侧统计；正常情况下与课程 enrolled 总和一致。 */
    int totalChosen = 0;
    for (int i = 0; i < studentCnt; i++)
        totalChosen += students[i].chosenCnt;

    printf("\n========== 统计总览 ==========\n");
    printf("课程总数：%d\n", courseCnt);
    printf("学生总数：%d\n", studentCnt);
    printf("选课总人次：%d\n", totalChosen);
    /* 学生数为 0 时避免除零。 */
    if (studentCnt > 0)
        printf("平均每人选课：%.2f 门\n", (double)totalChosen / studentCnt);
    printf("总容量：%d，已用：%d，满员课程：%d 门\n",
           totalCapacity, totalEnrolled, fullCnt);
    printf("==============================\n");
}

/* ---------- 2. 热门课程 Top K ---------- */
/*
 * 按已选人数从高到低打印前 k 门热门课程。
 *
 * 实现：
 *   1. idx[i] 保存第 i 个“课程下标”，只移动下标，不移动课程结构体；
 *   2. 对 idx 做手写选择排序：每轮从未排序部分选出 enrolled 最大的下标；
 *   3. 截断 k 到合法范围后打印前 k 个。
 * 复杂度：O(courseCnt^2)（课程数最大 200，规模很小）。
 */
void report_top_courses(const Course *courses, int courseCnt, int k)
{
    int idx[MAX_COURSES];
    for (int i = 0; i < courseCnt; i++) idx[i] = i;

    /* 手写选择排序：按 enrolled 从大到小 */
    for (int i = 0; i < courseCnt - 1; i++) {
        int best = i;
        for (int j = i + 1; j < courseCnt; j++)
            if (courses[idx[j]].enrolled > courses[idx[best]].enrolled)
                best = j;
        if (best != i) {
            int t = idx[i]; idx[i] = idx[best]; idx[best] = t;
        }
    }

    /* K 不能超过课程总数，也不能小于 0。 */
    if (k > courseCnt) k = courseCnt;
    if (k < 0) k = 0;

    printf("\n========== 热门课程 Top %d ==========\n", k);
    for (int i = 0; i < k; i++) {
        /*
         * const Course &c 是 C++ 的“只读引用”：给 courses[idx[i]] 起别名，
         * 写起来比 courses[idx[i]].id 简单。C 语言里可以改用指针或直接写数组下标。
         */
        const Course &c = courses[idx[i]];
        printf("%2d. %-6d %-20s 已选 %d/%d\n",
               i + 1, c.id, c.name, c.enrolled, c.capacity);
    }
    printf("====================================\n");
}

/* ---------- 3. 候补概况 ---------- */
/*
 * 打印每门候补人数大于 0 的课程。
 * total 用于统计候补总人数；为 0 时打印“没有任何课程有人候补”。
 * 复杂度：O(课程数)。
 */
void report_waitlist(const Course *courses, int courseCnt,
                     const WaitList waitlists[])
{
    int total = 0;
    printf("\n========== 候补概况 ==========\n");

    for (int i = 0; i < courseCnt; i++) {
        /* 候补队列为空时不用打印这门课。 */
        if (waitlists[i].size <= 0) continue;
        total += waitlists[i].size;
        printf("%-6d %-20s 候补 %d 人\n",
               courses[i].id, courses[i].name, waitlists[i].size);
    }

    if (total == 0) printf("（当前没有任何课程有人候补）\n");
    printf("==============================\n");
}
