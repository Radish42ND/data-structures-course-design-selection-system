#include <cstdio>
#include "io.h"
#include "course.h"

int main()
{
    Course courses[MAX_COURSES];
    Student students[MAX_STUDENTS];
    int cc = 0, sc = 0;

    printf("load_courses: %d\n", load_courses("data/courses.csv", courses, &cc));
    printf("课程数: %d\n", cc);
    for (int i = 0; i < cc; i++)
        printf("  %d %s %d/%d slots=%d\n", courses[i].id, courses[i].name,
               courses[i].enrolled, courses[i].capacity, courses[i].slotCnt);

    printf("load_students: %d\n", load_students("data/students.csv", students, &sc));
    printf("学生数: %d\n", sc);
    for (int i = 0; i < sc; i++)
        printf("  %s %s grade=%d chosen=%d\n", students[i].sid, students[i].name,
               students[i].grade, students[i].chosenCnt);
    return 0;
}