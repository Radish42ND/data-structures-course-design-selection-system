#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include "data.h"
#include "io.h"
#include "course.h"
#include "conflict.h"
#include "lottery.h"
#include "report.h"

/*
 * 读一行（去掉 \r\n），失败返回 0。
 * 如果输入超过缓冲区长度，丢弃这一行剩余部分，避免残留字符影响下一次读取。
 */
static int read_line(char *buf, int size)
{
    if (!fgets(buf, size, stdin)) return 0;

    size_t n = strlen(buf);
    if (n > 0 && buf[n - 1] != '\n') {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }

    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r'))
        buf[--n] = '\0';
    return 1;
}

/* 等用户按回车 */
static void pause_enter(void)
{
    char b[8];
    printf("\n按回车继续...");
    fflush(stdout);
    read_line(b, sizeof(b));
}

/* 保存课程和学生数据，全部成功返回 1，否则返回 0。 */
static int save_all_data(const Course *courses, int courseCnt,
                         const Student *students, int studentCnt)
{
    if (save_courses("data/courses.csv", courses, courseCnt) != OK) return 0;
    if (save_students("data/students.csv", students, studentCnt) != OK) return 0;
    return 1;
}

int main(void)
{
    Course courses[MAX_COURSES];
    Student students[MAX_STUDENTS];
    WaitList waitlists[MAX_COURSES];
    int courseCnt = 0, studentCnt = 0;
    int coursesLoaded = 0, studentsLoaded = 0;

    if (load_courses("data/courses.csv", courses, &courseCnt) != OK) {
        printf("提示：读取 data/courses.csv 失败，课程为空。\n");
        courseCnt = 0;
    } else {
        coursesLoaded = 1;
    }
    if (load_students("data/students.csv", students, &studentCnt) != OK) {
        printf("提示：读取 data/students.csv 失败，学生为空。\n");
        studentCnt = 0;
    } else {
        studentsLoaded = 1;
    }

    /* 按 chosen 重算 enrolled（load_* 不做这一步） */
    for (int i = 0; i < courseCnt; i++) courses[i].enrolled = 0;
    for (int i = 0; i < studentCnt; i++) {
        for (int j = 0; j < students[i].chosenCnt; j++) {
            int idx = course_find(courses, courseCnt, students[i].chosen[j]);
            if (idx >= 0) courses[idx].enrolled++;
        }
    }

    for (int i = 0; i < MAX_COURSES; i++) waitlist_init(&waitlists[i]);

    /*
     * 让选课阶段使用的默认优先级在每次运行中不同。
     * lottery_run 会用自己的 seed 再调用 srand，所以抽签结果仍可复现。
     */
    srand((unsigned)time(nullptr));

    char line[128];

    while (1) {
        printf("\n========= 高校选课调度系统 =========\n");
        printf(" 1. 查看全部课程\n");
        printf(" 2. 学生选课\n");
        printf(" 3. 学生退课\n");
        printf(" 4. 查看个人课表\n");
        printf(" 5. 查询课程候补\n");
        printf(" 6. 运行统一抽签\n");
        printf(" 7. 统计报表\n");
        printf(" 0. 保存并退出\n");
        printf("请选择: ");
        fflush(stdout);

        if (!read_line(line, sizeof(line))) break;
        if (line[0] == '\0') continue;

        int choice;
        if (sscanf(line, "%d", &choice) != 1) {
            printf("输入无效，请输入 0~7 之间的数字。\n");
            continue;
        }

        switch (choice) {
        case 1:
            print_course_list(courses, courseCnt);
            pause_enter();
            break;

        case 2: {
            char sid[MAX_SID];
            printf("请输入学号: ");
            if (!read_line(sid, sizeof(sid))) break;
            printf("请输入课程号: ");
            if (!read_line(line, sizeof(line))) break;
            int cid = atoi(line);

            int r = enroll_course(courses, courseCnt, students, studentCnt,
                                  waitlists, sid, cid);
            if (r == OK) printf("选课成功。\n");
            else if (r == STATUS_WAITLISTED) printf("课程已满，已进入候补队列。\n");
            else if (r == ERR_NOT_FOUND) printf("学号或课程不存在。\n");
            else if (r == ERR_DUPLICATE) printf("已经选过这门课，或已在候补队列中。\n");
            else if (r == ERR_CONFLICT) printf("与已选课程时间冲突。\n");
            else if (r == ERR_PREREQ) printf("先修课未满足。\n");
            else if (r == ERR_FULL) printf("课表已满，或候补队列已满。\n");
            else printf("选课失败（错误码 %d）\n", r);
            pause_enter();
            break;
        }

        case 3: {
            char sid[MAX_SID];
            printf("请输入学号: ");
            if (!read_line(sid, sizeof(sid))) break;
            printf("请输入课程号: ");
            if (!read_line(line, sizeof(line))) break;
            int cid = atoi(line);

            int r = drop_course(courses, courseCnt, students, studentCnt,
                                waitlists, sid, cid);
            if (r == OK) printf("退课成功（若有人候补，已自动递补）。\n");
            else if (r == ERR_NOT_FOUND) printf("学生、课程不存在，或该学生没选这门课。\n");
            else printf("退课失败（错误码 %d）\n", r);
            pause_enter();
            break;
        }

        case 4: {
            char sid[MAX_SID];
            printf("请输入学号: ");
            if (!read_line(sid, sizeof(sid))) break;
            int idx = student_find(students, studentCnt, sid);
            if (idx < 0) printf("找不到该学号。\n");
            else print_student_schedule(courses, courseCnt, &students[idx]);
            pause_enter();
            break;
        }

        case 5: {
            printf("请输入课程号: ");
            if (!read_line(line, sizeof(line))) break;
            int cid = atoi(line);
            int idx = course_find(courses, courseCnt, cid);
            if (idx < 0) {
                printf("找不到该课程。\n");
            } else {
                printf("课程 %d %s 候补 %d 人（按优先级从高到低）：\n",
                       courses[idx].id, courses[idx].name, waitlists[idx].size);

                /* 堆数组不是按优先级排序的，拷贝一份再逐个弹出堆顶显示。 */
                WaitList temp = waitlists[idx];
                char ignored[MAX_SID];
                while (temp.size > 0) {
                    printf("  %s（优先级 %d）\n",
                           temp.a[0].sid, temp.a[0].priority);
                    if (waitlist_pop(&temp, ignored) != OK) break;
                }
            }
            pause_enter();
            break;
        }

        case 6: {
            printf("请输入随机种子（直接回车 = 1）: ");
            if (!read_line(line, sizeof(line))) break;
            unsigned seed = (line[0] != '\0') ? (unsigned)atoi(line) : 1u;
            lottery_run(courses, courseCnt, students, studentCnt, waitlists, seed);
            printf("抽签完成（种子 %u）。\n", seed);
            pause_enter();
            break;
        }

        case 7:
            report_summary(courses, courseCnt, students, studentCnt);
            report_top_courses(courses, courseCnt, 10);
            report_waitlist(courses, courseCnt, waitlists);
            pause_enter();
            break;

        case 0:
            if (!save_all_data(courses, courseCnt, students, studentCnt)) {
                printf("保存失败，请检查 data/ 目录是否可写。\n");
                return 1;
            }
            printf("已保存，退出。\n");
            return 0;

        default:
            printf("没有这个选项。\n");
            break;
        }
    }

    /*
     * 输入结束（例如 Ctrl+D / 管道输入结束）时自动保存。
     * 只有课程、学生两份数据都成功加载时才保存，避免把读取失败的文件覆盖成空文件。
     */
    if (coursesLoaded && studentsLoaded) {
        if (!save_all_data(courses, courseCnt, students, studentCnt)) {
            printf("保存失败，请检查 data/ 目录是否可写。\n");
            return 1;
        }
        printf("\n输入结束，已自动保存并退出。\n");
    } else {
        printf("\n输入结束，数据未完整加载，未自动保存。\n");
    }

    return 0;
}
