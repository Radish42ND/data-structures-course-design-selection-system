#ifndef COURSE_H
#define COURSE_H

#include "data.h"

int course_find(const Course *courses, int courseCnt, int courseId);
int student_find(const Student *students, int studentCnt, const char *sid);
void print_course_list(const Course *courses, int courseCnt);
void print_student_schedule(const Course *courses, int courseCnt, const Student *s);

#endif