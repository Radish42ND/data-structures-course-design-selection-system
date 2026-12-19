#ifndef COURSE_H
#define COURSE_H

#include "data.h"

/*
 * course 模块：课程/学生查找与显示。
 * 这里的函数都只读取数据，不会修改课程和学生。
 */

/* 按课程号线性查找课程下标；找不到返回 -1。 */
int course_find(const Course *courses, int courseCnt, int courseId);

/* 按学号线性查找学生下标；找不到返回 -1。 */
int student_find(const Student *students, int studentCnt, const char *sid);

/* 打印全部课程：课程号、课程名、已选人数/容量。 */
void print_course_list(const Course *courses, int courseCnt);

/* 打印某个学生已选课程的课表。 */
void print_student_schedule(const Course *courses, int courseCnt, const Student *s);

#endif
