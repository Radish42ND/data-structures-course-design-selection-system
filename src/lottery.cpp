#include <cstdlib>
#include <cstring>
#include "conflict.h"
#include "lottery.h"

/*
 * 本文件实现选课、退课、统一抽签和候补优先队列。
 *
 * 设计要点：
 *   1. 候补队列用固定数组实现“大顶堆”：
 *        - priority 数值越大，优先级越高；
 *        - a[0] 是堆顶，waitlist_top / waitlist_pop 永远访问堆顶；
 *        - 堆操作全部手写，不使用 std::priority_queue 等 STL 容器。
 *      注意：Word 分工文档第 3 节写作“小顶堆”，但 data.h 中 priority 的
 *      注释是“数值越大优先级越高”，第 5.4 节也要求“按优先级从高到低
 *      递补”。为了让这两处语义一致，这里按大顶堆实现。
 *
 *   2. 默认优先级使用 Word 第 10 节记录的公式：
 *        priority = 学生年级 * 100 + (rand() % 100)
 *      因此数值越大越优先。抽签时使用 srand(seed) 重新计算随机部分，
 *      实现“同一 seed 得到同样结果”。
 *
 *   3. 选课、退课、抽签都必须同时维护 Student.chosen 和 Course.enrolled，
 *      保证两个结构中的选课记录始终一致。
 */

/* ------------------------------------------------------------
 * 查找与判断辅助函数
 * ------------------------------------------------------------ */

/* 在课程池中按课程 id 查找下标；找不到返回 -1。 */
static int find_course_index(const Course *courses, int courseCnt, int courseId)
{
    for (int i = 0; i < courseCnt; ++i) {
        if (courses[i].id == courseId) return i;
    }
    return -1;
}

/* 在学生池中按学号查找下标；找不到返回 -1。 */
static int find_student_index(const Student *students, int studentCnt,
                              const char *sid)
{
    if (!students || !sid) return -1;
    for (int i = 0; i < studentCnt; ++i) {
        if (strcmp(students[i].sid, sid) == 0) return i;
    }
    return -1;
}

/* 判断学生是否已经选过某门课。 */
static int student_has_course(const Student *s, int courseId)
{
    for (int i = 0; i < s->chosenCnt; ++i) {
        if (s->chosen[i] == courseId) return 1;
    }
    return 0;
}

/* 判断某个学号是否已经在候补队列中（用于选课时的重复检查）。 */
static int waitlist_contains(const WaitList *w, const char *sid)
{
    if (!w || !sid) return 0;
    for (int i = 0; i < w->size; ++i) {
        if (strcmp(w->a[i].sid, sid) == 0) return 1;
    }
    return 0;
}

/* ------------------------------------------------------------
 * 候补堆内部操作
 * ------------------------------------------------------------ */

/*
 * 比较两个候补记录的优先级。
 * 只比较 priority，不比较学号；相同优先级时的先后不构成接口约定。
 */
static int entry_higher(const WaitEntry &a, const WaitEntry &b)
{
    return a.priority > b.priority;
}

/* 交换堆中下标 i、j 的两条记录。 */
static void heap_swap(WaitList *w, int i, int j)
{
    WaitEntry tmp = w->a[i];
    w->a[i] = w->a[j];
    w->a[j] = tmp;
}

/*
 * 从下标 i 向上调整，使堆重新满足“父结点优先级 >= 子结点优先级”。
 * 下标 i 的父结点下标 = (i - 1) / 2。
 */
static void heap_sift_up(WaitList *w, int i)
{
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!entry_higher(w->a[i], w->a[parent])) break;
        heap_swap(w, i, parent);
        i = parent;
    }
}

/*
 * 从下标 i 向下调整。
 * 下标 i 的左孩子下标 = 2 * i + 1，右孩子下标 = 2 * i + 2。
 */
static void heap_sift_down(WaitList *w, int i)
{
    while (true) {
        int left = i * 2 + 1;
        int right = left + 1;
        int best = i;

        if (left < w->size && entry_higher(w->a[left], w->a[best])) {
            best = left;
        }
        if (right < w->size && entry_higher(w->a[right], w->a[best])) {
            best = right;
        }
        if (best == i) break;

        heap_swap(w, i, best);
        i = best;
    }
}

/*
 * 把当前数组重新整理成大顶堆。
 * 抽签时会批量修改优先级，修改完后必须调用它恢复堆性质。
 * 最后一个非叶子结点的下标是 size / 2 - 1；从它开始倒序下沉。
 */
static void waitlist_heapify(WaitList *w)
{
    for (int i = w->size / 2 - 1; i >= 0; --i) {
        heap_sift_down(w, i);
    }
}

/* ------------------------------------------------------------
 * 公共接口：候补队列
 * ------------------------------------------------------------ */

void waitlist_init(WaitList *w)
{
    if (!w) return;
    for (int i = 0; i < MAX_WAIT; ++i) {
        w->a[i].sid[0] = '\0';
        w->a[i].priority = 0;
    }
    w->size = 0;
}

int waitlist_push(WaitList *w, const char *sid, int priority)
{
    if (!w || !sid) return ERR_INVALID;
    if (w->size < 0 || w->size > MAX_WAIT) return ERR_INVALID;
    if (w->size >= MAX_WAIT) return ERR_FULL;

    /* 学号必须能完整放进 WaitEntry.sid，留一个字节放 '\0'。 */
    size_t len = strlen(sid);
    if (len == 0 || len >= (size_t)MAX_SID) return ERR_INVALID;

    WaitEntry entry;
    strncpy(entry.sid, sid, MAX_SID - 1);
    entry.sid[MAX_SID - 1] = '\0';
    entry.priority = priority;

    int pos = w->size;
    w->a[pos] = entry;
    w->size++;

    /* 新元素放在末尾 pos = size，再向上调整；父结点下标 = (pos - 1) / 2。 */
    heap_sift_up(w, pos);
    return OK;
}

int waitlist_pop(WaitList *w, char *sidOut)
{
    if (!w || !sidOut) return ERR_INVALID;
    if (w->size < 0 || w->size > MAX_WAIT) return ERR_INVALID;
    if (w->size == 0) return ERR_NOT_FOUND;

    /* 先把堆顶的学号带出去。输出缓冲区约定至少为 MAX_SID 字节。 */
    strncpy(sidOut, w->a[0].sid, MAX_SID - 1);
    sidOut[MAX_SID - 1] = '\0';

    int last = w->size - 1;
    if (last > 0) {
        /* 最后一个元素的下标是 size - 1；把它搬到堆顶 a[0]，再向下调整。 */
        w->a[0] = w->a[last];
    }
    w->size = last;

    /* 清掉已经不在有效范围内的旧位置，便于调试查看。 */
    w->a[w->size].sid[0] = '\0';
    w->a[w->size].priority = 0;

    if (w->size > 0) heap_sift_down(w, 0);
    return OK;
}

int waitlist_top(const WaitList *w, char *sidOut)
{
    if (!w || !sidOut) return ERR_INVALID;
    if (w->size < 0 || w->size > MAX_WAIT) return ERR_INVALID;
    if (w->size == 0) return ERR_NOT_FOUND;

    strncpy(sidOut, w->a[0].sid, MAX_SID - 1);
    sidOut[MAX_SID - 1] = '\0';
    return OK;
}

int waitlist_remove(WaitList *w, const char *sid)
{
    if (!w || !sid) return ERR_INVALID;
    if (w->size < 0 || w->size > MAX_WAIT) return ERR_INVALID;

    int pos = -1;
    for (int i = 0; i < w->size; ++i) {
        if (strcmp(w->a[i].sid, sid) == 0) {
            pos = i;
            break;
        }
    }
    if (pos < 0) return ERR_NOT_FOUND;

    /*
     * 删除任意位置的堆元素：
     *   用最后一个元素补到 pos，元素总数减 1，然后看它应该向上还是向下调整。
     * 若删除的本来就是最后一个元素，则不需要调整。
     */
    int last = w->size - 1;
    if (pos != last) {
        w->a[pos] = w->a[last];
    }
    w->size = last;
    w->a[w->size].sid[0] = '\0';
    w->a[w->size].priority = 0;

    if (pos < w->size && w->size > 0) {
        if (pos > 0 &&
            entry_higher(w->a[pos], w->a[(pos - 1) / 2])) {
            heap_sift_up(w, pos);
        } else {
            heap_sift_down(w, pos);
        }
    }
    return OK;
}

/* ------------------------------------------------------------
 * 退课和抽签共用的递补逻辑
 * ------------------------------------------------------------ */

/*
 * 从候补堆中弹出优先级最高、且状态合法的学生，将其正式放入课程。
 *
 * 返回 1 表示成功递补了一人，返回 0 表示没有可递补的人
 * （候补为空、候补记录对应不到学生、学生课表已满、重复选课等）。
 *
 * 递补时重新检查时间冲突和先修课：学生等待期间可能又选了其他课程，
 * 或退掉了先修课，只依赖入队时的检查会产生冲突课表。
 * 不合格的候补记录会被丢弃，继续尝试下一条，避免卡在同一名学生上。
 */
static int promote_one(Course *courses, int courseCnt,
                       Course *course, Student *students, int studentCnt,
                       WaitList *waitlist)
{
    if (!courses || !course || !students || !waitlist || courseCnt < 0) return 0;
    if (course->enrolled >= course->capacity) return 0;

    while (waitlist->size > 0) {
        char sid[MAX_SID];
        if (waitlist_pop(waitlist, sid) != OK) return 0;

        int si = find_student_index(students, studentCnt, sid);
        if (si < 0) continue;

        Student *s = &students[si];
        if (s->chosenCnt < 0 || s->chosenCnt >= MAX_CHOSEN) continue;
        if (student_has_course(s, course->id)) continue;

        /*
         * 入队时合格不代表现在仍然合格：等待期间学生可能已经选了
         * 与当前课程冲突的课，也可能退掉了先修课。这里重新检查。
         */
        if (student_conflict(courses, courseCnt, s, course->id) != 0) continue;
        if (prereq_check(courses, courseCnt, s, course->id) != 1) continue;

        s->chosen[s->chosenCnt] = course->id;
        s->chosenCnt++;
        course->enrolled++;
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------
 * 公共接口：选课
 * ------------------------------------------------------------ */

int enroll_course(Course *courses, int courseCnt,
                  Student *students, int studentCnt,
                  WaitList waitlists[], const char *sid, int courseId)
{
    if (!courses || !students || !waitlists || !sid ||
        courseCnt < 0 || studentCnt < 0) {
        return ERR_INVALID;
    }

    int si = find_student_index(students, studentCnt, sid);
    if (si < 0) return ERR_NOT_FOUND;

    int ci = find_course_index(courses, courseCnt, courseId);
    if (ci < 0) return ERR_NOT_FOUND;

    Student *s = &students[si];
    Course *c = &courses[ci];
    WaitList *wl = &waitlists[ci];

    if (s->chosenCnt < 0 || s->chosenCnt > MAX_CHOSEN) return ERR_INVALID;
    if (c->enrolled < 0 || c->capacity < 0) return ERR_INVALID;
    if (wl->size < 0 || wl->size > MAX_WAIT) return ERR_INVALID;

    /* 1. 重复检查：正式已选、或已经在该课程的候补队列里，都算重复。 */
    if (student_has_course(s, courseId)) return ERR_DUPLICATE;
    if (waitlist_contains(wl, sid)) return ERR_DUPLICATE;

    /* 2. 时间冲突检查。student_conflict 成功时返回 0/1，失败返回负数。 */
    int conflict = student_conflict(courses, courseCnt, s, courseId);
    if (conflict < 0) return conflict;
    if (conflict == 1) return ERR_CONFLICT;

    /* 3. 先修课检查（选做项，本实现已完成）。 */
    int prereq = prereq_check(courses, courseCnt, s, courseId);
    if (prereq < 0) return prereq;
    if (prereq == 0) return ERR_PREREQ;

    /* 4. 课程未满则直接选上。 */
    if (c->enrolled < c->capacity) {
        if (s->chosenCnt >= MAX_CHOSEN) return ERR_FULL;
        s->chosen[s->chosenCnt] = courseId;
        s->chosenCnt++;
        c->enrolled++;
        return OK;
    }

    /*
     * 5. 课程已满：按默认优先级进入候补。
     *    年级越高的人基础分越高；后 0..99 的随机部分由 rand() 提供。
     */
    int priority = s->grade * 100 + (rand() % 100);
    int rc = waitlist_push(wl, sid, priority);
    if (rc != OK) return rc;
    return STATUS_WAITLISTED;
}

/* ------------------------------------------------------------
 * 公共接口：退课
 * ------------------------------------------------------------ */

int drop_course(Course *courses, int courseCnt,
                Student *students, int studentCnt,
                WaitList waitlists[], const char *sid, int courseId)
{
    if (!courses || !students || !waitlists || !sid ||
        courseCnt < 0 || studentCnt < 0) {
        return ERR_INVALID;
    }

    int si = find_student_index(students, studentCnt, sid);
    if (si < 0) return ERR_NOT_FOUND;

    int ci = find_course_index(courses, courseCnt, courseId);
    if (ci < 0) return ERR_NOT_FOUND;

    Student *s = &students[si];
    Course *c = &courses[ci];
    WaitList *wl = &waitlists[ci];

    if (s->chosenCnt < 0 || s->chosenCnt > MAX_CHOSEN) return ERR_INVALID;
    if (wl->size < 0 || wl->size > MAX_WAIT) return ERR_INVALID;

    /* 找到该学生 chosen 中这门课的位置；没选过就直接失败。 */
    int pos = -1;
    for (int i = 0; i < s->chosenCnt; ++i) {
        if (s->chosen[i] == courseId) {
            pos = i;
            break;
        }
    }
    if (pos < 0) return ERR_NOT_FOUND;

    /*
     * enrolled 必须至少为 1，否则说明 Course.enrolled 与 Student.chosen
     * 已经不一致，此时不继续修改，避免产生负数人数。
     */
    if (c->enrolled <= 0) return ERR_INVALID;

    /* 从 chosen 中删除：后面的元素依次前移，顺序保持稳定。 */
    for (int i = pos; i + 1 < s->chosenCnt; ++i) {
        s->chosen[i] = s->chosen[i + 1];
    }
    s->chosenCnt--;
    s->chosen[s->chosenCnt] = 0;   /* 清理尾部旧值，便于调试 */
    c->enrolled--;

    /*
     * 有候补就自动递补一人。promote_one 内部会自动选择堆顶，
     * 并同时更新候补学生的 chosen 和课程的 enrolled。
     */
    if (wl->size > 0) {
        promote_one(courses, courseCnt, c, students, studentCnt, wl);
    }

    return OK;
}

/* ------------------------------------------------------------
 * 公共接口：统一抽签
 * ------------------------------------------------------------ */

void lottery_run(Course *courses, int courseCnt,
                 Student *students, int studentCnt,
                 WaitList waitlists[], unsigned seed)
{
    if (!courses || !students || !waitlists ||
        courseCnt < 0 || studentCnt < 0) {
        return;
    }

    /*
     * 用 seed 初始化 C 随机数生成器。之后所有“调整优先级”的 rand()
     * 都从这个种子开始，所以同一初始状态 + 同一 seed 可以复现结果。
     */
    srand(seed);

    for (int i = 0; i < courseCnt; ++i) {
        Course *c = &courses[i];
        WaitList *wl = &waitlists[i];

        /* 只处理还有空位且候补队列非空的课程（与接口语义一致）。 */
        if (c->enrolled < 0 || c->capacity < 0) continue;
        if (c->enrolled >= c->capacity) continue;
        if (wl->size <= 0 || wl->size > MAX_WAIT) continue;

        /*
         * 第一步：用 seed 产生的随机数重新计算所有候补者的优先级。
         * 公式与选课时相同，只是随机部分改由 seed 驱动。
         */
        for (int j = 0; j < wl->size; ++j) {
            int si = find_student_index(students, studentCnt, wl->a[j].sid);
            if (si >= 0) {
                wl->a[j].priority = students[si].grade * 100 + (rand() % 100);
            }
        }

        /* 批量改过 priority 后，数组不再保证堆性质，必须重建大顶堆。 */
        waitlist_heapify(wl);

        /*
         * 第二步：反复弹出优先级最高者，直到课程满员或候补为空。
         * 没有递补的人仍留在堆中，接口要求“保持优先级顺序”，
         * 而 waitlist_pop 每次都会维持堆性质。
         */
        while (c->enrolled < c->capacity && wl->size > 0) {
            if (!promote_one(courses, courseCnt, c, students, studentCnt, wl)) break;
        }
    }
}
