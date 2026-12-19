/*
 * tests/test_io.cpp：io 模块的手动测试小程序。
 *
 * 运行前需要在项目根目录下，目录中要有 data/courses.csv 和 data/students.csv。
 * 这个程序只加载并打印课程/学生数量，不做断言；用于检查 CSV 能否正常读入。
 */
#include <cstdio>
#include "io.h"
#include "course.h"

int main()
{
    /* 使用固定数组接收加载结果，数量通过 int* 输出参数带回。 */
    Course courses[MAX_COURSES];
    Student students[MAX_STUDENTS];
    int cc = 0, sc = 0;

    /* 读取课程 CSV，并打印每门课的基本信息和时间段数量。 */
    printf("load_courses: %d\n", load_courses("data/courses.csv", courses, &cc));
    printf("课程数: %d\n", cc);
    for (int i = 0; i < cc; i++)
        printf("  %d %s %d/%d slots=%d\n", courses[i].id, courses[i].name,
               courses[i].enrolled, courses[i].capacity, courses[i].slotCnt);

    /* 读取学生 CSV，并打印每个学生的学号、姓名、年级和已选课程数。 */
    printf("load_students: %d\n", load_students("data/students.csv", students, &sc));
    printf("学生数: %d\n", sc);
    for (int i = 0; i < sc; i++)
        printf("  %s %s grade=%d chosen=%d\n", students[i].sid, students[i].name,
               students[i].grade, students[i].chosenCnt);
    return 0;
}