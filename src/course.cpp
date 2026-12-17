#include <stdio.h>
#include <string.h>
#include "course.h"

/* 按课号找课程下标；找不到返回 -1 */
int course_find(const Course *courses, int courseCnt, int courseId)
{
    for (int i = 0; i < courseCnt; i++)
        if (courses[i].id == courseId) return i;
    return -1;
}

/* 按学号找学生下标；找不到返回 -1 */
int student_find(const Student *students, int studentCnt, const char *sid)
{
    for (int i = 0; i < studentCnt; i++)
        if (strcmp(students[i].sid, sid) == 0) return i;
    return -1;
}

/* 打印课程列表 */
void print_course_list(const Course *courses, int courseCnt)
{
    printf("%-6s %-20s %s\n", "ID", "课程名", "已选/容量");
    for (int i = 0; i < courseCnt; i++)
        printf("%-6d %-20s %d/%d\n", courses[i].id, courses[i].name,
               courses[i].enrolled, courses[i].capacity);
}

/* 打印某个学生的课表 */
void print_student_schedule(const Course *courses, int courseCnt, const Student *s)
{
    printf("学号：%s  姓名：%s\n", s->sid, s->name);
    for (int i = 0; i < s->chosenCnt; i++) {
        int idx = course_find(courses, courseCnt, s->chosen[i]);
        if (idx >= 0)
            printf("  %d %s\n", courses[idx].id, courses[idx].name);
        else
            printf("  %d <未知课程>\n", s->chosen[i]);
    }
}