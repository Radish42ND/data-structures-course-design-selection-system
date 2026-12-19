#include <cstdio>
#include "report.h"
#include "course.h"

/* ---------- 1. 总览 ---------- */
void report_summary(const Course *courses, int courseCnt,
                    const Student *students, int studentCnt)
{
    int totalCapacity = 0, totalEnrolled = 0, fullCnt = 0;

    for (int i = 0; i < courseCnt; i++) {
        totalCapacity += courses[i].capacity;
        totalEnrolled += courses[i].enrolled;
        if (courses[i].enrolled >= courses[i].capacity) fullCnt++;
    }

    int totalChosen = 0;
    for (int i = 0; i < studentCnt; i++)
        totalChosen += students[i].chosenCnt;

    printf("\n========== 统计总览 ==========\n");
    printf("课程总数：%d\n", courseCnt);
    printf("学生总数：%d\n", studentCnt);
    printf("选课总人次：%d\n", totalChosen);
    if (studentCnt > 0)
        printf("平均每人选课：%.2f 门\n", (double)totalChosen / studentCnt);
    printf("总容量：%d，已用：%d，满员课程：%d 门\n",
           totalCapacity, totalEnrolled, fullCnt);
    printf("==============================\n");
}

/* ---------- 2. 热门课程 Top K ---------- */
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

    if (k > courseCnt) k = courseCnt;
    if (k < 0) k = 0;

    printf("\n========== 热门课程 Top %d ==========\n", k);
    for (int i = 0; i < k; i++) {
        const Course &c = courses[idx[i]];
        printf("%2d. %-6d %-20s 已选 %d/%d\n",
               i + 1, c.id, c.name, c.enrolled, c.capacity);
    }
    printf("====================================\n");
}

/* ---------- 3. 候补概况 ---------- */
void report_waitlist(const Course *courses, int courseCnt,
                     const WaitList waitlists[])
{
    int total = 0;
    printf("\n========== 候补概况 ==========\n");

    for (int i = 0; i < courseCnt; i++) {
        if (waitlists[i].size <= 0) continue;
        total += waitlists[i].size;
        printf("%-6d %-20s 候补 %d 人\n",
               courses[i].id, courses[i].name, waitlists[i].size);
    }

    if (total == 0) printf("（当前没有任何课程有人候补）\n");
    printf("==============================\n");
}