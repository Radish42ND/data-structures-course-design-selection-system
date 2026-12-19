#ifndef IO_H
#define IO_H

#include "data.h"

/*
 * io 模块：课程/学生数据的 CSV 读写，以及运行期数据维护。
 *
 * 所有数据都存放在调用方提供的固定数组中；本模块不分配堆内存。
 * 返回值约定见 data.h：OK 表示成功，其余负数为错误码。
 */

/*
 * 读取课程 CSV。
 * 成功返回 OK；文件打不开返回 ERR_IO。
 * 单行格式错误时跳过该行并打印警告；读入时每门课的 enrolled 先清零。
 */
int load_courses(const char *path, Course *courses, int *courseCnt);

/*
 * 读取学生 CSV（学号、姓名、年级、已选课程）。
 * 成功返回 OK；文件打不开返回 ERR_IO。
 */
int load_students(const char *path, Student *students, int *studentCnt);

/* 把课程数组按 CSV 格式重新写入 path；成功返回 OK，失败返回 ERR_IO。 */
int save_courses(const char *path, const Course *courses, int courseCnt);

/* 把学生数组按 CSV 格式重新写入 path；成功返回 OK，失败返回 ERR_IO。 */
int save_students(const char *path, const Student *students, int studentCnt);

/*
 * 运行期新增数据：只修改内存数组，退出时再由 save_* 统一写入 CSV。
 * add_course 会检查课程号唯一、时间段合法、先修课存在等。
 */
int add_course(Course *courses, int *courseCnt, const Course *newCourse);

/* 新增学生：新学生的 chosenCnt 固定为 0，学号不能重复。 */
int add_student(Student *students, int *studentCnt, const Student *newStudent);

/*
 * 修改已有课程的容量。
 * 主要用于演示统一抽签：先让满员课程产生候补，再调大容量放出空位。
 */
int set_course_capacity(Course *courses, int courseCnt, int courseId, int newCapacity);

#endif
