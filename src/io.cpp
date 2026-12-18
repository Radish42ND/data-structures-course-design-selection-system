#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include "io.h"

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