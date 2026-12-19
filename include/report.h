#ifndef REPORT_H
#define REPORT_H

#include "data.h"

/*
 * report 模块：统计报表。
 * 三个函数都只读数据并向屏幕打印结果，不修改任何课程或学生。
 */

/* 总览：课程数、学生数、总选课人次、平均选课数、总容量/已用容量/满员课程数。 */
void report_summary(const Course *courses, int courseCnt,
                    const Student *students, int studentCnt);

/* 热门课程 Top K：按 enrolled 从高到低排列后打印前 k 门。 */
void report_top_courses(const Course *courses, int courseCnt, int k);

/* 候补概况：只打印当前候补人数大于 0 的课程。 */
void report_waitlist(const Course *courses, int courseCnt,
                     const WaitList waitlists[]);

#endif
