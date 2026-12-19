#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include "io.h"
#include "course.h"

/*
 * io 模块（模块负责人：joker）：CSV 读写和运行期数据维护。
 *
 * 文件中的数据格式：
 *   courses.csv : id,name,credit,capacity,slotCnt,slots,prereqCnt,prereqs
 *   students.csv: sid,name,grade,chosenCnt,chosen
 *
 * 本模块使用调用方传入的固定数组，不动态申请内存。
 * 本文件顶部的 <cstdio>、<cstring>、<cstdlib>、<cctype> 是 C++ 风格的 C 标准库头；
 * 对应的 C 语言头文件分别是 <stdio.h>、<string.h>、<stdlib.h>、<ctype.h>。
 */

/* 去掉行首尾的空白和 \r\n */
static void trim(char *s)
{
    if (!s) return;
    size_t len = strlen(s);
    while (len > 0 && (s[len-1]=='\n' || s[len-1]=='\r' || s[len-1]==' ' || s[len-1]=='\t'))
        s[--len] = '\0';
    size_t st = 0;
    while (s[st]==' ' || s[st]=='\t') st++;
    if (st > 0) memmove(s, s+st, len - st + 1);
}

/*
 * 按逗号把一行切开，保留空字段。
 *
 * 做法：直接修改原字符串 line，把每个逗号改成字符串结束符 '\0'，
 * 让 fields[] 的每一项指向该字段的起始位置。例如：
 *   "101,数据结构,3" -> fields[0]="101", fields[1]="数据结构", fields[2]="3"
 * 末尾空字段也会保留，因此 prereqs / chosen 为空时也能按字段位置读取。
 * 返回值：切出的字段数；最多切 maxFields 段。
 */
static int split_fields(char *line, char *fields[], int maxFields)
{
    int n = 0;
    fields[n++] = line;
    for (char *p = line; *p && n < maxFields; ++p) {
        if (*p == ',') { *p = '\0'; fields[n++] = p + 1; }
    }
    return n;
}

/*
 * 解析时间段字符串，例如 "1:1-2|3:5-6" -> TimeSlot 数组。
 * 每一段格式为“星期:开始-结束”，用 '|' 分隔。
 * 返回值：解析出的时间段条数；格式错误或数值越界返回 -1。
 * 合法性：星期 1..7，节次 1..12，开始 <= 结束。
 */
static int parse_slots(const char *s, TimeSlot out[], int maxSlots)
{
    char buf[256];
    strncpy(buf, s, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    int cnt = 0;
    char *tok = strtok(buf, "|");
    while (tok && cnt < maxSlots) {
        int d, a, b;
        if (sscanf(tok, "%d:%d-%d", &d, &a, &b) != 3) return -1;
        if (d < 1 || d > 7 || a < 1 || b > 12 || a > b) return -1;
        out[cnt].day = d; out[cnt].start = a; out[cnt].end = b;
        cnt++;
        tok = strtok(NULL, "|");
    }
    return cnt;
}

/*
 * 解析课程号字符串，例如 "101|102" -> int 数组。
 * 返回值：解析出的个数；格式错误返回 -1。
 */
static int parse_ids(const char *s, int out[], int maxIds)
{
    char buf[256];
    strncpy(buf, s, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    int cnt = 0;
    char *tok = strtok(buf, "|");
    while (tok && cnt < maxIds) {
        int v;
        if (sscanf(tok, "%d", &v) != 1) return -1;
        out[cnt++] = v;
        tok = strtok(NULL, "|");
    }
    return cnt;
}

/* ---------- 读课程 ---------- */
/*
 * 从 CSV 读取课程到 courses[]。
 *
 * 逐行读取，空行和表头跳过；每行的字段含义：
 *   id, name, credit, capacity, slotCnt, slots, prereqCnt, prereqs
 * 如果某行字段不足或格式错误，就打印警告并跳过该行，不中断整个加载。
 * 成功打开文件并处理完返回 OK；打不开文件返回 ERR_IO。
 * 注意：读入时所有课程的 enrolled 都设为 0，稍后由 main 根据学生 chosen 重算。
 */
int load_courses(const char *path, Course *courses, int *courseCnt)
{
    FILE *fp = fopen(path, "r");
    if (!fp) return ERR_IO;

    char line[1024];
    int cnt = 0, lineNo = 0;

    while (fgets(line, sizeof(line), fp)) {
        lineNo++;
        trim(line);
        if (line[0] == '\0') continue;

        char *f[8];
        int n = split_fields(line, f, 8);
        /* 至少要有 id..slots 六个字段才可能是一行合法课程。 */
        if (n < 6) { fprintf(stderr, "courses.csv 第%d行字段不足，跳过\n", lineNo); continue; }
        /* 第一行如果是表头，第一列不是数字，直接跳过。 */
        if (lineNo == 1 && !isdigit((unsigned char)f[0][0])) continue;  /* 表头 */

        if (cnt >= MAX_COURSES) break;

        /* 先把整块结构体清零，避免未使用字段中留下随机值。 */
        Course c;
        memset(&c, 0, sizeof(c));
        c.id = atoi(f[0]);
        strncpy(c.name, f[1], MAX_NAME - 1);
        c.credit = atoi(f[2]);
        c.capacity = atoi(f[3]);
        c.enrolled = 0;

        /* 先读时间段数量，再解析 slots 字符串；两者必须一致。 */
        int slotCnt = atoi(f[4]);
        if (slotCnt < 0 || slotCnt > MAX_SLOTS) { fprintf(stderr, "courses.csv 第%d行 slotCnt 非法，跳过\n", lineNo); continue; }
        int got = parse_slots(f[5], c.slots, MAX_SLOTS);
        if (got != slotCnt) { fprintf(stderr, "courses.csv 第%d行 slots 格式错，跳过\n", lineNo); continue; }
        c.slotCnt = slotCnt;

        /*
         * prereqCnt 和 prereqs 允许为空。没有先修课时 prereqCnt 为 0，
         * 后面的 prereqs 字段可以为空。
         */
        c.prereqCnt = (n > 6) ? atoi(f[6]) : 0;
        if (c.prereqCnt < 0 || c.prereqCnt > MAX_PREREQ) { fprintf(stderr, "courses.csv 第%d行 prereqCnt 非法，跳过\n", lineNo); continue; }
        if (c.prereqCnt > 0) {
            if (n <= 7) { fprintf(stderr, "courses.csv 第%d行缺 prereqs，跳过\n", lineNo); continue; }
            int gotp = parse_ids(f[7], c.prereq, MAX_PREREQ);
            if (gotp != c.prereqCnt) { fprintf(stderr, "courses.csv 第%d行 prereqs 格式错，跳过\n", lineNo); continue; }
        }

        courses[cnt++] = c;
    }

    fclose(fp);
    /* 无论读入几门课，都通过指针把数量带回给调用方。 */
    *courseCnt = cnt;
    return OK;
}

/* ---------- 读学生 ---------- */
/*
 * 从 CSV 读取学生到 students[]。
 *
 * 每行字段含义：sid, name, grade, chosenCnt, chosen
 * chosen 是已选课程号，多个用 '|' 分隔；没有已选课程时 chosenCnt 为 0。
 * 格式错误的行跳过并打印警告；打不开文件返回 ERR_IO。
 * 注意：读取时不对 chosen 中的课程号做存在性检查，后续选课/统计时再处理。
 */
int load_students(const char *path, Student *students, int *studentCnt)
{
    FILE *fp = fopen(path, "r");
    if (!fp) return ERR_IO;

    char line[1024];
    int cnt = 0, lineNo = 0;

    while (fgets(line, sizeof(line), fp)) {
        lineNo++;
        trim(line);
        if (line[0] == '\0') continue;

        char *f[6];
        int n = split_fields(line, f, 6);
        /* 至少要读到 sid,name,grade,chosenCnt 四个字段。 */
        if (n < 4) { fprintf(stderr, "students.csv 第%d行字段不足，跳过\n", lineNo); continue; }
        /* 表头行的第三列是 "grade"，不是数字。 */
        if (lineNo == 1 && !isdigit((unsigned char)f[2][0])) continue;  /* 表头 */

        if (cnt >= MAX_STUDENTS) break;

        /* 结构体清零后逐个字段赋值。 */
        Student s;
        memset(&s, 0, sizeof(s));
        strncpy(s.sid, f[0], MAX_SID - 1);
        strncpy(s.name, f[1], MAX_NAME - 1);
        s.grade = atoi(f[2]);

        /* 已选课程数量必须和 chosen 的实际条数一致。 */
        int chosenCnt = atoi(f[3]);
        if (chosenCnt < 0 || chosenCnt > MAX_CHOSEN) { fprintf(stderr, "students.csv 第%d行 chosenCnt 非法，跳过\n", lineNo); continue; }
        s.chosenCnt = chosenCnt;
        if (chosenCnt > 0) {
            if (n <= 4) { fprintf(stderr, "students.csv 第%d行缺 chosen，跳过\n", lineNo); continue; }
            int got = parse_ids(f[4], s.chosen, MAX_CHOSEN);
            if (got != chosenCnt) { fprintf(stderr, "students.csv 第%d行 chosen 格式错，跳过\n", lineNo); continue; }
        }

        students[cnt++] = s;
    }

    fclose(fp);
    *studentCnt = cnt;
    return OK;
}

/* ---------- 存课程 ---------- */
/*
 * 把所有课程按 CSV 格式写入 path。
 * 文件会被覆盖；每门课一行，时间段用 '|' 连接，先修课 id 也用 '|' 连接。
 * 成功返回 OK；打开文件失败返回 ERR_IO。
 */
int save_courses(const char *path, const Course *courses, int courseCnt)
{
    FILE *fp = fopen(path, "w");
    if (!fp) return ERR_IO;

    fprintf(fp, "id,name,credit,capacity,slotCnt,slots,prereqCnt,prereqs\n");
    for (int i = 0; i < courseCnt; i++) {
        /*
         * const Course &c 是 C++ 的只读引用，作用相当于给 courses[i] 起个别名；
         * 这里只是为了让下面的 c.field 写法更短。C 语言里可以用指针代替。
         */
        const Course &c = courses[i];
        fprintf(fp, "%d,%s,%d,%d,%d,", c.id, c.name, c.credit, c.capacity, c.slotCnt);
        for (int j = 0; j < c.slotCnt; j++) {
            if (j) fputc('|', fp);
            fprintf(fp, "%d:%d-%d", c.slots[j].day, c.slots[j].start, c.slots[j].end);
        }
        fprintf(fp, ",%d,", c.prereqCnt);
        for (int j = 0; j < c.prereqCnt; j++) {
            if (j) fputc('|', fp);
            fprintf(fp, "%d", c.prereq[j]);
        }
        fputc('\n', fp);
    }

    fclose(fp);
    return OK;
}

/* ---------- 存学生 ---------- */
/*
 * 把所有学生按 CSV 格式写入 path。
 * 字段顺序：sid,name,grade,chosenCnt,chosen。
 * 成功返回 OK；打开文件失败返回 ERR_IO。
 */
int save_students(const char *path, const Student *students, int studentCnt)
{
    FILE *fp = fopen(path, "w");
    if (!fp) return ERR_IO;

    fprintf(fp, "sid,name,grade,chosenCnt,chosen\n");
    for (int i = 0; i < studentCnt; i++) {
        /* 同 save_courses：const Student &s 中的 & 是 C++ 引用，这里只读 students[i]。 */
        const Student &s = students[i];
        fprintf(fp, "%s,%s,%d,%d,", s.sid, s.name, s.grade, s.chosenCnt);
        for (int j = 0; j < s.chosenCnt; j++) {
            if (j) fputc('|', fp);
            fprintf(fp, "%d", s.chosen[j]);
        }
        fputc('\n', fp);
    }

    fclose(fp);
    return OK;
}

/*
 * 检查一个定长字符数组是否适合写入 CSV：
 *   1. 非空；
 *   2. 在 maxLen 字节内能遇到 '\0'（字符串合法结束）；
 *   3. 不包含英文逗号（否则会把 CSV 的一个字段拆成两个）。
 * 返回 1 表示合法，0 表示不合法。
 */
static int valid_text(const char *s, int maxLen)
{
    if (!s || s[0] == '\0') return 0;
    if (memchr(s, '\0', (size_t)maxLen) == NULL) return 0;
    if (strchr(s, ',') != NULL) return 0;
    return 1;
}

/* ---------- 新增课程 ---------- */
/*
 * 把 newCourse 追加到 courses[] 末尾。
 *
 * 检查项：
 *   - 数组未满；
 *   - 课程号为正、不重复；
 *   - 课程名合法，学分 > 0，容量 >= 0；
 *   - 时间段数量、每个时间段范围合法；
 *   - 先修课数量合法，先修课不能是自身、不能重复，且必须已存在于课程池。
 * 新课程的 enrolled 固定为 0（还没有人选）。
 * 只修改内存数组，不写文件。返回 OK 或对应 ERR_*。
 */
int add_course(Course *courses, int *courseCnt, const Course *newCourse)
{
    if (!courses || !courseCnt || !newCourse) return ERR_INVALID;
    if (*courseCnt < 0) return ERR_INVALID;
    if (*courseCnt >= MAX_COURSES) return ERR_FULL;

    if (newCourse->id <= 0) return ERR_INVALID;
    if (!valid_text(newCourse->name, MAX_NAME)) return ERR_INVALID;
    if (newCourse->credit <= 0 || newCourse->capacity < 0) return ERR_INVALID;
    if (newCourse->slotCnt < 0 || newCourse->slotCnt > MAX_SLOTS) return ERR_INVALID;

    for (int i = 0; i < newCourse->slotCnt; i++) {
        /* 同其他地方的 const &：只读引用，等价于读取 newCourse->slots[i]。 */
        const TimeSlot &t = newCourse->slots[i];
        if (t.day < 1 || t.day > 7 || t.start < 1 || t.end > 12 || t.start > t.end)
            return ERR_INVALID;
    }

    if (newCourse->prereqCnt < 0 || newCourse->prereqCnt > MAX_PREREQ) return ERR_INVALID;
    if (course_find(courses, *courseCnt, newCourse->id) >= 0) return ERR_DUPLICATE;

    for (int i = 0; i < newCourse->prereqCnt; i++) {
        int pid = newCourse->prereq[i];
        /* 先修课不能是自己，也不能重复写同一个课程号。 */
        if (pid <= 0 || pid == newCourse->id) return ERR_INVALID;
        for (int j = 0; j < i; j++)
            if (newCourse->prereq[j] == pid) return ERR_INVALID;
        /* 先修课必须已经存在于当前课程数组中。 */
        if (course_find(courses, *courseCnt, pid) < 0) return ERR_NOT_FOUND;
    }

    /* 结构体赋值会把所有字段复制到数组末尾；enrolled 重置为 0。 */
    Course c = *newCourse;
    c.enrolled = 0;
    courses[*courseCnt] = c;
    (*courseCnt)++;
    return OK;
}

/* ---------- 新增学生（初始未选课） ---------- */
/*
 * 把 newStudent 追加到 students[] 末尾。
 *
 * 检查项：数组未满、学号/姓名合法且唯一、年级 > 0。
 * 新学生必须没有已选课程：chosenCnt 必须为 0，追加后会再次清空 chosen 数组。
 * 这样不会改变任何课程的 enrolled，保持“chosen 与 enrolled 一致”的不变量。
 */
int add_student(Student *students, int *studentCnt, const Student *newStudent)
{
    if (!students || !studentCnt || !newStudent) return ERR_INVALID;
    if (*studentCnt < 0) return ERR_INVALID;
    if (*studentCnt >= MAX_STUDENTS) return ERR_FULL;

    if (!valid_text(newStudent->sid, MAX_SID)) return ERR_INVALID;
    if (!valid_text(newStudent->name, MAX_NAME)) return ERR_INVALID;
    if (newStudent->grade <= 0) return ERR_INVALID;
    if (newStudent->chosenCnt != 0) return ERR_INVALID;
    if (student_find(students, *studentCnt, newStudent->sid) >= 0)
        return ERR_DUPLICATE;

    Student s = *newStudent;
    s.chosenCnt = 0;
    for (int i = 0; i < MAX_CHOSEN; i++) s.chosen[i] = 0;
    students[*studentCnt] = s;
    (*studentCnt)++;
    return OK;
}

/* ---------- 调整课程容量（主要用于演示统一抽签） ---------- */
/*
 * 把指定课程号的 capacity 改为 newCapacity。
 * 课程不存在返回 ERR_NOT_FOUND；容量为负返回 ERR_INVALID。
 *
 * 说明：容量可以改小，也可以改大。演示统一抽签时，通常先把满员课程的
 * 容量调大，使“有候补 + 有空位”同时成立，再运行菜单 6。
 */
int set_course_capacity(Course *courses, int courseCnt, int courseId, int newCapacity)
{
    if (!courses || courseCnt < 0 || newCapacity < 0) return ERR_INVALID;

    int idx = course_find(courses, courseCnt, courseId);
    if (idx < 0) return ERR_NOT_FOUND;
    courses[idx].capacity = newCapacity;
    return OK;
}
