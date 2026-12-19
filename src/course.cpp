#include <stdio.h>
#include <string.h>
#include "course.h"

/*
 * course 模块：课程/学生查找与显示（模块负责人：丙）。
 *
 * 这里的函数都接收 const 指针，表示它们只读取课程/学生数据，不修改原数组。
 * 课程和学生的数量分别由 courseCnt / studentCnt 传入，因为 C/C++ 的指针
 * 本身不保存数组长度（不像 Java 数组有 length 字段）。
 */

/*
 * 按课程号查找课程在数组中的下标。
 * 参数：
 *   courses  课程数组，只读；
 *   courseCnt 当前课程数量；
 *   courseId  要查找的课程号。
 * 返回：找到时返回 0 开始的下标；找不到返回 -1。
 * 复杂度：线性查找 O(n)。
 */
int course_find(const Course *courses, int courseCnt, int courseId)
{
    for (int i = 0; i < courseCnt; i++)
        if (courses[i].id == courseId) return i;
    return -1;
}

/*
 * 按学号查找学生在数组中的下标。
 * 返回：找到时返回下标；找不到返回 -1。
 * 复杂度：线性查找 O(n)；学号是字符串，所以用 strcmp 比较。
 */
int student_find(const Student *students, int studentCnt, const char *sid)
{
    for (int i = 0; i < studentCnt; i++)
        if (strcmp(students[i].sid, sid) == 0) return i;
    return -1;
}

/*
 * 打印全部课程。
 * 输出三列：课程号、课程名、已选人数/容量。
 * 只读取数据，不修改课程。
 */
void print_course_list(const Course *courses, int courseCnt)
{
    /* %-6s / %-20s 表示左对齐并至少占 6 / 20 个字符宽度。 */
    printf("%-6s %-20s %s\n", "ID", "课程名", "已选/容量");
    for (int i = 0; i < courseCnt; i++)
        printf("%-6d %-20s %d/%d\n", courses[i].id, courses[i].name,
               courses[i].enrolled, courses[i].capacity);
}

/*
 * 打印某个学生的课表。
 * 学生的 chosen 里只存课程号，需要再用 course_find 查到课程名。
 * 如果 chosen 中出现课程池里不存在的课程号，则打印“未知课程”。
 */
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
