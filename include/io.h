#ifndef IO_H
#define IO_H

#include "data.h"

int load_courses(const char *path, Course *courses, int *courseCnt);
int load_students(const char *path, Student *students, int *studentCnt);
int save_courses(const char *path, const Course *courses, int courseCnt);
int save_students(const char *path, const Student *students, int studentCnt);

#endif