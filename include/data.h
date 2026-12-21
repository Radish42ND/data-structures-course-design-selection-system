#ifndef DATA_H
#define DATA_H

/*
 * 课程设计公共数据结构与错误码。
 *
 * 说明：
 *   - 本文件是各模块共享的“接口合同”，字段和常量由 Radish 统一维护；
 *   - 所有数组池都使用固定长度，不在运行时扩容；
 *   - 课程池下标与候补队列下标必须一一对应；修改 enrolled / chosen
 *     的地方要保持两边的数量一致。
 */

/* ---------- 长度上限 ---------- */
#define MAX_NAME      32   /* 姓名、课程名最大字节数（含结尾 '\0'） */
#define MAX_SID       16   /* 学号最大字节数（含结尾 '\0'） */
#define MAX_COURSES   200  /* 课程池容量 */
#define MAX_STUDENTS  200  /* 学生池容量 */
#define MAX_SLOTS     4    /* 每门课最多有几个上课时间段 */
#define MAX_PREREQ    8    /* 每门课最多有几个先修课 */
#define MAX_CHOSEN    16   /* 每个学生最多同时选几门课 */
#define MAX_WAIT      64   /* 每门课候补队列最多容纳多少人 */

/* ---------- 错误码约定 ---------- */
#define OK                 0   /* 操作成功 */
#define STATUS_WAITLISTED  1   /* 选课请求已被接受，但学生进入候补队列 */
#define ERR_NOT_FOUND     -1   /* 找不到学生、课程或候补记录 */
#define ERR_INVALID       -2   /* 参数/数据非法 */
#define ERR_DUPLICATE     -3   /* 重复选课或重复进入候补 */
#define ERR_CONFLICT      -4   /* 上课时间冲突 */
#define ERR_FULL          -5   /* 课程名额或候补队列已满 */
#define ERR_PREREQ        -6   /* 先修课未满足 */
#define ERR_IO            -7   /* 文件读写失败 */

/*
 * 上课时间段。
 * day 取 1..7，分别表示周一..周日；
 * start、end 取 1..12，表示第几节课，并保证 start <= end。
 */
typedef struct {
    int day;
    int start;
    int end;
} TimeSlot;

/*
 * 课程。
 * slots[0..slotCnt-1] 是该课程的全部上课时间段；
 * prereq[0..prereqCnt-1] 是先修课程 id 列表；
 * enrolled 表示当前已选人数，必须与所有学生 chosen 中出现的次数一致。
 */
typedef struct {
    int id;                        /* 课程号 */
    char name[MAX_NAME];           /* 课程名（C 字符串） */
    int credit;                    /* 学分 */
    int capacity;                  /* 课程容量 */
    int enrolled;                  /* 当前已选人数 */
    TimeSlot slots[MAX_SLOTS];     /* 上课时间段列表 */
    int slotCnt;                   /* 时间段数量，0..MAX_SLOTS */
    int prereq[MAX_PREREQ];        /* 先修课程 id 列表 */
    int prereqCnt;                 /* 先修课程数量，0..MAX_PREREQ */
} Course;

/*
 * 学生。
 * chosen[0..chosenCnt-1] 保存已选课程的 id；
 * 这里的 id 必须在课程池中存在，除非外部数据本身已损坏。
 */
typedef struct {
    char sid[MAX_SID];             /* 学号 */
    char name[MAX_NAME];           /* 姓名 */
    int grade;                     /* 年级，例如 2026 */
    int chosen[MAX_CHOSEN];        /* 已选课程 id 列表 */
    int chosenCnt;                 /* 已选课程数量，0..MAX_CHOSEN */
} Student;

/*
 * 候补记录。
 * priority 数值越大，优先级越高；具体生成规则见 lottery.cpp 的说明。
 */
typedef struct {
    char sid[MAX_SID];             /* 候补学生学号 */
    int priority;                  /* 优先级，越大越优先 */
} WaitEntry;

/*
 * 候补优先队列。
 * a[0..size-1] 用数组组织成大顶堆：a[0] 是当前优先级最高的人；
 * size 是有效元素数量，范围 0..MAX_WAIT。
 * 数组按完全二叉树的层序存放，下标从 0 开始：
 *   下标 i 的父结点： (i - 1) / 2
 *   下标 i 的左孩子： 2 * i + 1
 *   下标 i 的右孩子： 2 * i + 2
 * 堆操作只在这里作为一种存储形式，外部不应直接依赖堆内部的父子顺序。
 */
typedef struct {
    WaitEntry a[MAX_WAIT];         /* 堆数组 */
    int size;                      /* 堆中有效记录数 */
} WaitList;

#endif /* DATA_H */
