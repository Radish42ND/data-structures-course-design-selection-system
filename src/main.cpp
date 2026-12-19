/*
 * main 模块（模块负责人：joker）：程序入口、主菜单和输入校验。
 *
 * 程序流程：
 *   1. 从 data/courses.csv、data/students.csv 加载数据；
 *   2. 根据每个学生的 chosen 重算每门课的 enrolled；
 *   3. 初始化所有候补队列；
 *   4. 循环显示主菜单，根据选项调用各模块接口；
 *   5. 退出时保存 CSV；输入结束（EOF）时也会尝试自动保存。
 *
 * 这里的 ReadLine/prompt 函数都只是“菜单层”的输入输出代码，
 * 真正的数据结构和业务逻辑在 conflict.cpp、lottery.cpp、io.cpp 等模块里。
 * <cstdio> 等 C++ 头文件等价于 C 语言的 <stdio.h> 等。
 */
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#ifdef _WIN32
#include <windows.h>
#endif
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

/* 打印提示后等待用户按回车，让用户有时间看完当前输出。 */
static void pause_enter(void)
{
    char b[8];
    printf("\n按回车继续...");
    fflush(stdout);
    read_line(b, sizeof(b));
}

/*
 * 清屏：Windows 控制台使用 cls，其它终端使用 ANSI 控制序列。
 * 这样同一份源代码可以在 macOS / Linux / Windows 上编译运行。
 */
static void clear_screen(void)
{
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
    fflush(stdout);
#endif
}

/*
 * 读取一个整数，必须完整占一行且在 [minValue, maxValue] 内。
 * 输入不合法时重新提示；遇到 EOF 返回 0。
 */
static int prompt_int(const char *prompt, int minValue, int maxValue, int *out)
{
    char buf[128];
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        if (!read_line(buf, sizeof(buf))) return 0;

        /*
         * NULL 是空指针常量（C++98 和 C 都可用）；这里用旧式写法是为了兼容
         * Dev-C++ 自带的老编译器。strtol 会把 "123" 转成 123，并让 end
         * 指向数字后面的位置。
         */
        char *end = NULL;
        long value = strtol(buf, &end, 10);
        while (*end == ' ' || *end == '\t') end++;
        if (end == buf || *end != '\0') {
            printf("输入无效，请重新输入。\n");
            continue;
        }
        if (value < minValue || value > maxValue) {
            printf("请输入 %d~%d 之间的整数。\n", minValue, maxValue);
            continue;
        }
        *out = (int)value;
        return 1;
    }
}

/*
 * 读取一段非空文本；不允许英文逗号（避免破坏 CSV 格式）。
 * 返回 0 表示遇到输入结束（EOF），返回 1 表示读到合法文本并写入 out。
 */
static int prompt_text(const char *prompt, char *out, int outSize)
{
    char buf[256];
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        if (!read_line(buf, sizeof(buf))) return 0;

        size_t len = strlen(buf);
        if (len == 0) {
            printf("内容不能为空，请重新输入。\n");
            continue;
        }
        if (len >= (size_t)outSize) {
            printf("内容过长（最多 %d 字节），请重新输入。\n", outSize - 1);
            continue;
        }
        if (strchr(buf, ',') != NULL) {
            printf("不能包含英文逗号，请重新输入。\n");
            continue;
        }
        memcpy(out, buf, len + 1);
        return 1;
    }
}

/*
 * 读取一个时间段，格式为“星期:开始-结束”，例如 1:1-2。
 * sscanf 中的 %n 会把“已经读取的字符数”写进 pos，用来检查行尾是否还有多余字符。
 */
static int prompt_slot(const char *prompt, TimeSlot *slot)
{
    char buf[128];
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        if (!read_line(buf, sizeof(buf))) return 0;

        int d = 0, s = 0, e = 0, pos = 0;
        if (sscanf(buf, "%d:%d-%d%n", &d, &s, &e, &pos) != 3) {
            printf("格式错误，请输入如 1:1-2（星期:开始-结束）。\n");
            continue;
        }
        while (buf[pos] == ' ' || buf[pos] == '\t') pos++;
        if (buf[pos] != '\0' || d < 1 || d > 7 || s < 1 || s > 12 ||
            e < 1 || e > 12 || s > e) {
            printf("时间段非法，请输入如 1:1-2（星期 1..7，节次 1..12，开始不大于结束）。\n");
            continue;
        }
        slot->day = d;
        slot->start = s;
        slot->end = e;
        return 1;
    }
}

/* 数据管理二级菜单：添加课程。返回 0 表示遇到 EOF。 */
static int add_course_from_input(Course *courses, int *courseCnt)
{
    if (*courseCnt >= MAX_COURSES) {
        printf("课程数量已达上限（%d），无法继续添加。\n", MAX_COURSES);
        return 1;
    }

    Course c;
    memset(&c, 0, sizeof(c));
    printf("新增课程：\n");
    if (!prompt_int("课程号: ", 1, 999999, &c.id)) return 0;
    if (!prompt_text("课程名（不能含英文逗号）: ", c.name, MAX_NAME)) return 0;
    if (!prompt_int("学分: ", 1, 20, &c.credit)) return 0;
    if (!prompt_int("容量: ", 0, 999999, &c.capacity)) return 0;
    if (!prompt_int("时间段数量（0~4）: ", 0, MAX_SLOTS, &c.slotCnt)) return 0;
    for (int i = 0; i < c.slotCnt; i++) {
        char prompt[160];
        snprintf(prompt, sizeof(prompt),
                 "第 %d 个时间段（星期:开始-结束，如 1:1-2）: ", i + 1);
        if (!prompt_slot(prompt, &c.slots[i])) return 0;
    }
    if (!prompt_int("先修课数量（0~8）: ", 0, MAX_PREREQ, &c.prereqCnt)) return 0;
    for (int i = 0; i < c.prereqCnt; i++) {
        char prompt[160];
        snprintf(prompt, sizeof(prompt), "第 %d 个先修课的课程号: ", i + 1);
        if (!prompt_int(prompt, 1, 999999, &c.prereq[i])) return 0;
    }

    int r = add_course(courses, courseCnt, &c);
    if (r == OK) printf("课程添加成功。\n");
    else if (r == ERR_DUPLICATE) printf("课程号已存在，添加失败。\n");
    else if (r == ERR_NOT_FOUND) printf("先修课不存在，添加失败。\n");
    else if (r == ERR_FULL) printf("课程数量已达上限，添加失败。\n");
    else if (r == ERR_INVALID) printf("课程信息不合法，添加失败。\n");
    else printf("添加课程失败（错误码 %d）。\n", r);
    return 1;
}

/* 数据管理二级菜单：添加学生（初始未选课）。返回 0 表示遇到 EOF。 */
static int add_student_from_input(Student *students, int *studentCnt)
{
    if (*studentCnt >= MAX_STUDENTS) {
        printf("学生数量已达上限（%d），无法继续添加。\n", MAX_STUDENTS);
        return 1;
    }

    Student s;
    memset(&s, 0, sizeof(s));
    printf("新增学生（初始未选课）：\n");
    if (!prompt_text("学号: ", s.sid, MAX_SID)) return 0;
    if (!prompt_text("姓名（不能含英文逗号）: ", s.name, MAX_NAME)) return 0;
    if (!prompt_int("年级（如 2026）: ", 1, 9999, &s.grade)) return 0;

    int r = add_student(students, studentCnt, &s);
    if (r == OK) printf("学生添加成功。\n");
    else if (r == ERR_DUPLICATE) printf("学号已存在，添加失败。\n");
    else if (r == ERR_FULL) printf("学生数量已达上限，添加失败。\n");
    else if (r == ERR_INVALID) printf("学生信息不合法，添加失败。\n");
    else printf("添加学生失败（错误码 %d）。\n", r);
    return 1;
}

/*
 * 数据管理二级菜单：调整课程容量。
 * 主要用于演示统一抽签：先让满员课程产生候补，再调大容量放出空位。
 * 返回 0 表示遇到 EOF。
 */
static int adjust_capacity_from_input(Course *courses, int courseCnt)
{
    int cid;
    if (!prompt_int("课程号: ", 1, 999999, &cid)) return 0;

    int idx = course_find(courses, courseCnt, cid);
    if (idx < 0) {
        printf("找不到该课程。\n");
        return 1;
    }
    printf("课程 %d %s：当前已选 %d/%d。\n",
           courses[idx].id, courses[idx].name,
           courses[idx].enrolled, courses[idx].capacity);

    int newCapacity;
    if (!prompt_int("新容量: ", 0, 999999, &newCapacity)) return 0;
    int r = set_course_capacity(courses, courseCnt, cid, newCapacity);
    if (r == OK) {
        printf("容量已调整为 %d。\n", newCapacity);
        printf("若该课程已有候补且容量大于已选人数，可回主菜单运行统一抽签。\n");
    } else if (r == ERR_NOT_FOUND) {
        printf("找不到该课程。\n");
    } else {
        printf("调整容量失败（错误码 %d）。\n", r);
    }
    return 1;
}

/*
 * 数据管理二级菜单。
 * 每次进入这个子菜单都重新显示菜单；操作结束后按回车返回。
 * 0 返回主菜单；遇到 EOF 也直接返回。
 */
static void data_management_menu(Course *courses, int *courseCnt,
                                 Student *students, int *studentCnt)
{
    char line[128];
    while (1) {
        clear_screen();
        printf("========= 数据管理 =========\n");
        printf(" 1. 添加课程\n");
        printf(" 2. 添加学生\n");
        printf(" 3. 调整课程容量（用于演示抽签）\n");
        printf(" 0. 返回主菜单\n");
        printf("当前：%d 门课程，%d 名学生\n", *courseCnt, *studentCnt);
        printf("请选择: ");
        fflush(stdout);

        if (!read_line(line, sizeof(line))) return;
        if (line[0] == '\0') continue;

        int choice;
        if (sscanf(line, "%d", &choice) != 1) {
            printf("输入无效，请输入 0~3 之间的数字。\n");
            pause_enter();
            continue;
        }

        switch (choice) {
        case 1:
            if (!add_course_from_input(courses, courseCnt)) return;
            pause_enter();
            break;
        case 2:
            if (!add_student_from_input(students, studentCnt)) return;
            pause_enter();
            break;
        case 3:
            if (!adjust_capacity_from_input(courses, *courseCnt)) return;
            pause_enter();
            break;
        case 0:
            return;
        default:
            printf("没有这个选项。\n");
            pause_enter();
            break;
        }
    }
}

/*
 * 保存课程和学生数据。两个文件都保存成功才返回 1，否则返回 0。
 * 任何一个保存失败都会向调用方返回失败，让程序提示用户检查 data/ 目录。
 */
static int save_all_data(const Course *courses, int courseCnt,
                         const Student *students, int studentCnt)
{
    if (save_courses("data/courses.csv", courses, courseCnt) != OK) return 0;
    if (save_students("data/students.csv", students, studentCnt) != OK) return 0;
    return 1;
}

/*
 * main：程序主循环。
 *
 * 三组固定数组：
 *   courses[]   课程池，最多 MAX_COURSES 门；
 *   students[]  学生池，最多 MAX_STUDENTS 人；
 *   waitlists[] 每门课对应的候补队列，与 courses[] 下标一一对应。
 */
int main(void)
{
#ifdef _WIN32
#ifndef DS_GBK_CONSOLE
    /* 统一 Windows 控制台与标准流的编码，避免中文界面乱码。 */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
#endif

    /* 所有数据都使用固定大小的数组，程序运行期间不进行动态扩容。 */
    Course courses[MAX_COURSES];
    Student students[MAX_STUDENTS];
    WaitList waitlists[MAX_COURSES];
    int courseCnt = 0, studentCnt = 0;
    /* 记录两个 CSV 是否成功加载，EOF 自动保存时需要用到。 */
    int coursesLoaded = 0, studentsLoaded = 0;

    if (load_courses("data/courses.csv", courses, &courseCnt) != OK) {
        courseCnt = 0;
    } else {
        coursesLoaded = 1;
    }
    if (load_students("data/students.csv", students, &studentCnt) != OK) {
        studentCnt = 0;
    } else {
        studentsLoaded = 1;
    }

    /*
     * 学生文件里的 chosen 才是“选了哪些课”的原始记录，
     * 课程文件里的 enrolled 只是统计值，所以这里从 chosen 重新累加。
     */
    for (int i = 0; i < courseCnt; i++) courses[i].enrolled = 0;
    for (int i = 0; i < studentCnt; i++) {
        for (int j = 0; j < students[i].chosenCnt; j++) {
            int idx = course_find(courses, courseCnt, students[i].chosen[j]);
            if (idx >= 0) courses[idx].enrolled++;
        }
    }

    /*
     * 候补队列也按 MAX_COURSES 全部初始化。
     * 以后运行期新增课程时，新课程直接使用它对应的空候补队列槽位。
     */
    for (int i = 0; i < MAX_COURSES; i++) waitlist_init(&waitlists[i]);

    /*
     * 让选课阶段使用的默认优先级在每次运行中不同。
     * lottery_run 会用自己的 seed 再调用 srand，所以抽签结果仍可复现。
     */
    /* NULL 等价于 C++11 的 nullptr，但旧编译器也能识别。 */
    srand((unsigned)time(NULL));

    char line[128];
    /* 是否在每次清屏后自动打印全部课程；它只是当前运行期间的界面状态。 */
    int showAllCourses = 0;

    while (1) {
        /* 每一轮菜单都从清屏开始，避免上一轮输出越积越多。 */
        clear_screen();
        if (!coursesLoaded) printf("提示：读取 data/courses.csv 失败，课程为空。\n");
        if (!studentsLoaded) printf("提示：读取 data/students.csv 失败，学生为空。\n");
        printf("========= 高校选课调度系统 =========\n");
        printf(" 1. 查看全部课程（自动显示：%s）\n", showAllCourses ? "开" : "关");
        printf(" 2. 学生选课\n");
        printf(" 3. 学生退课\n");
        printf(" 4. 查看个人课表\n");
        printf(" 5. 查询课程候补\n");
        printf(" 6. 运行统一抽签\n");
        printf(" 7. 统计报表\n");
        printf(" 8. 数据管理（新增课程/学生/调整容量）\n");
        printf(" 0. 保存并退出\n");
        if (showAllCourses) {
            printf("\n");
            print_course_list(courses, courseCnt);
        }
        printf("请选择: ");
        fflush(stdout);

        if (!read_line(line, sizeof(line))) break;
        if (line[0] == '\0') continue;

        int choice;
        if (sscanf(line, "%d", &choice) != 1) {
            printf("输入无效，请输入 0~8 之间的数字。\n");
            pause_enter();
            continue;
        }

        switch (choice) {
        /* 1. 查看课程，并询问是否以后每次清屏后都自动显示全部课程。 */
        case 1:
            if (!showAllCourses) {
                print_course_list(courses, courseCnt);
            } else {
                printf("全部课程已显示在上方。\n");
            }
            printf("\n是否每次清屏后都自动显示全部课程？"
                   "（y=开启，n=关闭，直接回车保持当前[%s]）: ",
                   showAllCourses ? "开" : "关");
            fflush(stdout);
            if (read_line(line, sizeof(line))) {
                if (line[0] == 'y' || line[0] == 'Y') {
                    showAllCourses = 1;
                    printf("已开启自动显示。\n");
                } else if (line[0] == 'n' || line[0] == 'N') {
                    showAllCourses = 0;
                    printf("已关闭自动显示。\n");
                }
            }
            pause_enter();
            break;

        /* 2. 学生选课：真正逻辑在 lottery.cpp 的 enroll_course。 */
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

        /* 3. 学生退课：真正逻辑在 lottery.cpp 的 drop_course。 */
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

        /* 4. 查看个人课表。 */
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

        /*
         * 5. 查询某门课的候补队列。
         * 大顶堆数组的顺序不等于优先级顺序，所以先复制一份，再不断弹出堆顶，
         * 这样既能按优先级从高到低显示，也不会破坏原来的候补队列。
         */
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

        /* 6. 统一抽签：按 seed 重建候补优先级和堆，再按优先级递补。 */
        case 6: {
            printf("请输入随机种子（直接回车 = 1）: ");
            if (!read_line(line, sizeof(line))) break;
            unsigned seed = (line[0] != '\0') ? (unsigned)atoi(line) : 1u;
            lottery_run(courses, courseCnt, students, studentCnt, waitlists, seed);
            printf("抽签完成（种子 %u）。\n", seed);
            pause_enter();
            break;
        }

        /* 7. 统计报表：分别调用 report 模块的三个函数。 */
        case 7:
            report_summary(courses, courseCnt, students, studentCnt);
            report_top_courses(courses, courseCnt, 10);
            report_waitlist(courses, courseCnt, waitlists);
            pause_enter();
            break;

        /* 8. 进入数据管理二级菜单：添加课程/学生、调整课程容量。 */
        case 8:
            data_management_menu(courses, &courseCnt, students, &studentCnt);
            break;

        /* 0. 正常保存并退出。 */
        case 0:
            if (!save_all_data(courses, courseCnt, students, studentCnt)) {
                printf("保存失败，请检查 data/ 目录是否可写。\n");
                return 1;
            }
            printf("已保存，退出。\n");
            return 0;

        default:
            printf("没有这个选项，请输入 0~8。\n");
            pause_enter();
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
