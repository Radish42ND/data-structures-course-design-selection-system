#include "conflict.h"

/*
 * 本文件实现时间冲突检测与先修课校验。
 *
 * 不使用 STL。为了贴合题目中的“区间树”，时间冲突检测内部使用一棵
 * 区间树（interval tree）：
 *   - 每个结点保存一个时间段 [lo, hi]；
 *   - 树以 lo 作为二叉搜索键；
 *   - 每个结点额外记录子树中的最大 hi（maxHi），查询时据此剪枝；
 *   - 树用固定数组存储，不调用 malloc，也不依赖任何容器模板。
 *
 * 由于每周只有 1..7 天、每天 1..12 节，我们先把“星期 + 节次”编码成
 * 一个整数：lo = day * 100 + start，hi = day * 100 + end。
 * 不同星期的编码区间相隔 100，不会互相重叠；同一天仍保持原来的
 * 节次大小关系，因此编码后的区间是否相交与原时间段是否重叠完全等价。
 */

/* 判断一个时间段是否合法：星期 1..7，节次 1..12，且 start <= end。 */
static int slot_is_valid(const TimeSlot &t)
{
    return t.day >= 1 && t.day <= 7 &&
           t.start >= 1 && t.end <= 12 &&
           t.start <= t.end;
}

/* 把 TimeSlot 映射到一维整数区间，供区间树使用。 */
static int slot_lo(const TimeSlot &t) { return t.day * 100 + t.start; }
static int slot_hi(const TimeSlot &t) { return t.day * 100 + t.end; }

/* 区间树结点：left/right 为子结点下标，-1 表示空。 */
typedef struct {
    int lo;      /* 区间左端点 */
    int hi;      /* 区间右端点 */
    int maxHi;   /* 以当前结点为根的子树中所有区间右端点的最大值 */
    int left;    /* 左孩子下标 */
    int right;   /* 右孩子下标 */
} IntervalNode;

/*
 * 区间树本体。
 * 学生最多选 MAX_CHOSEN 门课、每门课最多 MAX_SLOTS 个时间段，
 * 因此一次 student_conflict 查询最多插入 MAX_CHOSEN * MAX_SLOTS 个区间。
 */
typedef struct {
    IntervalNode nodes[MAX_CHOSEN * MAX_SLOTS];
    int used;
} IntervalTree;

/*
 * 把一个区间 [lo, hi] 插入区间树，返回（可能更新后的）子树根下标。
 *
 * 插入规则就是普通二叉搜索树：
 *   lo 小于当前结点左端点时进入左子树，否则进入右子树。
 * 每向下一层都在回溯时更新 maxHi，使“子树最大右端点”始终正确。
 * 树为空时返回 -1；因为数组容量已按上限分配，正常数据不会满。
 */
static int tree_insert(IntervalTree *tree, int root, int lo, int hi)
{
    if (root < 0) {
        if (tree->used >= MAX_CHOSEN * MAX_SLOTS) return -1;
        int idx = tree->used++;
        tree->nodes[idx].lo = lo;
        tree->nodes[idx].hi = hi;
        tree->nodes[idx].maxHi = hi;
        tree->nodes[idx].left = -1;
        tree->nodes[idx].right = -1;
        return idx;
    }

    IntervalNode *node = &tree->nodes[root];
    if (lo < node->lo) {
        int child = tree_insert(tree, node->left, lo, hi);
        if (child >= 0) node->left = child;
    } else {
        int child = tree_insert(tree, node->right, lo, hi);
        if (child >= 0) node->right = child;
    }
    if (hi > node->maxHi) node->maxHi = hi;
    return root;
}

/*
 * 在区间树中查询是否存在与 [qlo, qhi] 相交的区间。
 *
 * 查询思路：
 *   1. 当前结点区间相交则立即返回 1；
 *   2. 左子树只有在 maxHi >= qlo 时才可能存在相交区间；
 *   3. 右子树所有区间的左端点都不小于当前结点的 lo。若当前结点
 *      lo > qhi，则右子树不可能出现左端点 <= qhi 的区间，直接剪掉；
 *      否则再结合右子树的 maxHi 判断。
 */
static int tree_overlap(const IntervalTree *tree, int root, int qlo, int qhi)
{
    if (root < 0) return 0;

    const IntervalNode *node = &tree->nodes[root];
    if (node->lo <= qhi && qlo <= node->hi) return 1;

    if (node->left >= 0 &&
        tree->nodes[node->left].maxHi >= qlo &&
        tree_overlap(tree, node->left, qlo, qhi)) {
        return 1;
    }

    if (node->right >= 0 &&
        node->lo <= qhi &&
        tree->nodes[node->right].maxHi >= qlo &&
        tree_overlap(tree, node->right, qlo, qhi)) {
        return 1;
    }

    return 0;
}

/* 把一门课的所有合法时间段插入区间树，返回新的树根下标。 */
static int tree_add_course(IntervalTree *tree, int root, const Course *course)
{
    if (!course) return root;

    int n = course->slotCnt;
    if (n <= 0) return root;
    if (n > MAX_SLOTS) n = MAX_SLOTS;   /* 防止异常数据越界 */

    for (int i = 0; i < n; ++i) {
        if (!slot_is_valid(course->slots[i])) continue;
        root = tree_insert(tree, root,
                           slot_lo(course->slots[i]),
                           slot_hi(course->slots[i]));
    }
    return root;
}

/* ------------------------------------------------------------
 * 公共接口：时间段重叠判断
 * ------------------------------------------------------------ */

int interval_overlap(TimeSlot a, TimeSlot b)
{
    /* 不同星期，或任一时间段非法，都不算冲突。 */
    if (a.day != b.day) return 0;
    if (!slot_is_valid(a) || !slot_is_valid(b)) return 0;

    /* 两个区间相交的充要条件：a.start <= b.end 且 b.start <= a.end。 */
    return (a.start <= b.end && b.start <= a.end) ? 1 : 0;
}

/* ------------------------------------------------------------
 * 公共接口：两门课的时间冲突判断
 * ------------------------------------------------------------ */

int course_conflict(const Course *a, const Course *b)
{
    if (!a || !b) return 0;

    /* 课程 a 的时间段建树，再用课程 b 的每个时间段去查询。 */
    IntervalTree tree;
    tree.used = 0;
    int root = tree_add_course(&tree, -1, a);
    if (root < 0) return 0;             /* a 没有合法时间段 */

    int n = b->slotCnt;
    if (n <= 0) return 0;
    if (n > MAX_SLOTS) n = MAX_SLOTS;

    for (int i = 0; i < n; ++i) {
        if (!slot_is_valid(b->slots[i])) continue;
        if (tree_overlap(&tree, root,
                         slot_lo(b->slots[i]),
                         slot_hi(b->slots[i]))) {
            return 1;
        }
    }
    return 0;
}

/* 在课程池中按 id 线性查找下标；找不到返回 -1。 */
static int find_course_index(const Course *courses, int courseCnt, int courseId)
{
    for (int i = 0; i < courseCnt; ++i) {
        if (courses[i].id == courseId) return i;
    }
    return -1;
}

/* ------------------------------------------------------------
 * 公共接口：学生选某门课的时间冲突判断
 * ------------------------------------------------------------ */

int student_conflict(const Course *courses, int courseCnt,
                     const Student *s, int courseId)
{
    if (!courses || !s || courseCnt < 0) return ERR_INVALID;
    if (s->chosenCnt < 0 || s->chosenCnt > MAX_CHOSEN) return ERR_INVALID;

    int target = find_course_index(courses, courseCnt, courseId);
    if (target < 0) return ERR_NOT_FOUND;

    /*
     * 把学生已经选过的所有课程的时间段插入区间树。
     * 学生已选课程中若出现找不到的课程 id，视为外部数据异常，跳过它；
     * 这样至少不会因为一条坏记录就误报冲突。
     */
    IntervalTree tree;
    tree.used = 0;
    int root = -1;
    for (int i = 0; i < s->chosenCnt; ++i) {
        int idx = find_course_index(courses, courseCnt, s->chosen[i]);
        if (idx < 0) continue;
        root = tree_add_course(&tree, root, &courses[idx]);
    }
    if (root < 0) return 0;             /* 已选课程没有合法时间段 */

    /* 逐个查询目标课程的时间段。只要有一个与已选课程相交就冲突。 */
    int n = courses[target].slotCnt;
    if (n <= 0) return 0;
    if (n > MAX_SLOTS) n = MAX_SLOTS;

    for (int i = 0; i < n; ++i) {
        if (!slot_is_valid(courses[target].slots[i])) continue;
        if (tree_overlap(&tree, root,
                         slot_lo(courses[target].slots[i]),
                         slot_hi(courses[target].slots[i]))) {
            return 1;
        }
    }
    return 0;
}

/* ------------------------------------------------------------
 * 公共接口：先修课校验（选做）
 * ------------------------------------------------------------ */

int prereq_check(const Course *courses, int courseCnt,
                 const Student *s, int courseId)
{
    if (!courses || !s || courseCnt < 0) return ERR_INVALID;
    if (s->chosenCnt < 0 || s->chosenCnt > MAX_CHOSEN) return ERR_INVALID;

    int target = find_course_index(courses, courseCnt, courseId);
    if (target < 0) return ERR_NOT_FOUND;

    const Course *course = &courses[target];
    if (course->prereqCnt < 0 || course->prereqCnt > MAX_PREREQ) {
        return ERR_INVALID;
    }

    /* 对每一门先修课，在学生的 chosen 列表中找一遍。 */
    for (int i = 0; i < course->prereqCnt; ++i) {
        int found = 0;
        for (int j = 0; j < s->chosenCnt; ++j) {
            if (s->chosen[j] == course->prereq[i]) {
                found = 1;
                break;
            }
        }
        if (!found) return 0;           /* 缺少任一门先修课即不通过 */
    }

    return 1;                           /* 没有先修课或全部满足 */
}
