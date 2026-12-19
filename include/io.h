#ifndef IO_H
#define IO_H

#include "data.h"

int load_courses(const char *path, Course *courses, int *courseCnt);
int load_students(const char *path, Student *students, int *studentCnt);
int save_courses(const char *path, const Course *courses, int courseCnt);
int save_students(const char *path, const Student *students, int studentCnt);

/* 运行期新增数据：只修改内存数组，退出时再由 save_* 统一写入 CSV */
int add_course(Course *courses, int *courseCnt, const Course *newCourse);
int add_student(Student *students, int *studentCnt, const Student *newStudent);
int set_course_capacity(Course *courses, int courseCnt, int courseId, int newCapacity);

#endif
