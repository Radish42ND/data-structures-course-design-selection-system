#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include "io.h"
#include "course.h"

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

/* 按逗号切一行，保留空字段。返回切出几段 */
static int split_fields(char *line, char *fields[], int maxFields)
{
    int n = 0;
    fields[n++] = line;
    for (char *p = line; *p && n < maxFields; ++p) {
        if (*p == ',') { *p = '\0'; fields[n++] = p + 1; }
    }
    return n;
}

/* 解析 "1:1-2|3:5-6" → TimeSlot 数组。返回条数，格式错返回 -1 */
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

/* 解析 "101|102" → int 数组。返回条数，格式错返回 -1 */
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
        if (n < 6) { fprintf(stderr, "courses.csv 第%d行字段不足，跳过\n", lineNo); continue; }
        if (lineNo == 1 && !isdigit((unsigned char)f[0][0])) continue;  /* 表头 */

        if (cnt >= MAX_COURSES) break;

        Course c;
        memset(&c, 0, sizeof(c));
        c.id = atoi(f[0]);
        strncpy(c.name, f[1], MAX_NAME - 1);
        c.credit = atoi(f[2]);
        c.capacity = atoi(f[3]);
        c.enrolled = 0;

        int slotCnt = atoi(f[4]);
        if (slotCnt < 0 || slotCnt > MAX_SLOTS) { fprintf(stderr, "courses.csv 第%d行 slotCnt 非法，跳过\n", lineNo); continue; }
        int got = parse_slots(f[5], c.slots, MAX_SLOTS);
        if (got != slotCnt) { fprintf(stderr, "courses.csv 第%d行 slots 格式错，跳过\n", lineNo); continue; }
        c.slotCnt = slotCnt;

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
    *courseCnt = cnt;
    return OK;
}

/* ---------- 读学生 ---------- */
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
        if (n < 4) { fprintf(stderr, "students.csv 第%d行字段不足，跳过\n", lineNo); continue; }
        if (lineNo == 1 && !isdigit((unsigned char)f[2][0])) continue;  /* 表头 */

        if (cnt >= MAX_STUDENTS) break;

        Student s;
        memset(&s, 0, sizeof(s));
        strncpy(s.sid, f[0], MAX_SID - 1);
        strncpy(s.name, f[1], MAX_NAME - 1);
        s.grade = atoi(f[2]);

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
int save_courses(const char *path, const Course *courses, int courseCnt)
{
    FILE *fp = fopen(path, "w");
    if (!fp) return ERR_IO;

    fprintf(fp, "id,name,credit,capacity,slotCnt,slots,prereqCnt,prereqs\n");
    for (int i = 0; i < courseCnt; i++) {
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
int save_students(const char *path, const Student *students, int studentCnt)
{
    FILE *fp = fopen(path, "w");
    if (!fp) return ERR_IO;

    fprintf(fp, "sid,name,grade,chosenCnt,chosen\n");
    for (int i = 0; i < studentCnt; i++) {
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

/* 字符串必须非空、已正确结尾且不能含 CSV 分隔符 */
static int valid_text(const char *s, int maxLen)
{
    if (!s || s[0] == '\0') return 0;
    if (memchr(s, '\0', (size_t)maxLen) == NULL) return 0;
    if (strchr(s, ',') != NULL) return 0;
    return 1;
}

/* ---------- 新增课程 ---------- */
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
        const TimeSlot &t = newCourse->slots[i];
        if (t.day < 1 || t.day > 7 || t.start < 1 || t.end > 12 || t.start > t.end)
            return ERR_INVALID;
    }

    if (newCourse->prereqCnt < 0 || newCourse->prereqCnt > MAX_PREREQ) return ERR_INVALID;
    if (course_find(courses, *courseCnt, newCourse->id) >= 0) return ERR_DUPLICATE;

    for (int i = 0; i < newCourse->prereqCnt; i++) {
        int pid = newCourse->prereq[i];
        if (pid <= 0 || pid == newCourse->id) return ERR_INVALID;
        for (int j = 0; j < i; j++)
            if (newCourse->prereq[j] == pid) return ERR_INVALID;
        if (course_find(courses, *courseCnt, pid) < 0) return ERR_NOT_FOUND;
    }

    Course c = *newCourse;
    c.enrolled = 0;
    courses[*courseCnt] = c;
    (*courseCnt)++;
    return OK;
}

/* ---------- 新增学生（初始未选课） ---------- */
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
int set_course_capacity(Course *courses, int courseCnt, int courseId, int newCapacity)
{
    if (!courses || courseCnt < 0 || newCapacity < 0) return ERR_INVALID;

    int idx = course_find(courses, courseCnt, courseId);
    if (idx < 0) return ERR_NOT_FOUND;
    courses[idx].capacity = newCapacity;
    return OK;
}
