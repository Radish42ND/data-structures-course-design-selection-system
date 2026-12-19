#ifndef CONFLICT_H
#define CONFLICT_H

#include "data.h"

/*
 * 判断两个上课时间段是否重叠。
 * 返回：1=同一天且时间段有交集；0=不重叠或时间段非法。
 * 端点相接算重叠，例如第 1-2 节与第 2-3 节都包含第 2 节。
 */
int interval_overlap(TimeSlot a, TimeSlot b);

/*
 * 判断两门课是否存在时间冲突。
 * 任意一对时间段重叠即返回 1，否则返回 0。
 * 空指针或非法时间段不产生冲突。
 */
int course_conflict(const Course *a, const Course *b);

/*
 * 判断学生 s 选择 courseId 后是否会与自己已选课程冲突。
 * 课程池、学生和 courseId 必须有效。
 *
 * 返回：
 *   1           有冲突
 *   0           无冲突
 *   ERR_INVALID courses/s 指针非法，或 chosenCnt、slotCnt 越界
 *   ERR_NOT_FOUND 课程池中找不到 courseId
 *
 * 实现上把学生已选课程的所有时间段插入一棵区间树，再逐一查询
 * 目标课程的时间段，因此不会把“学生已选课程数 × 目标课程时间段数”
 * 都当成线性扫描。
 */
int student_conflict(const Course *courses, int courseCnt,
                     const Student *s, int courseId);

/*
 * 先修课校验（选做功能）。
 * 检查学生 s 是否已经选过 courseId 要求的全部先修课。
 *
 * 返回：
 *   1           通过（没有先修课或先修课都已选）
 *   0           不通过（至少缺一门先修课）
 *   ERR_INVALID 参数或计数非法
 *   ERR_NOT_FOUND 找不到目标课程
 */
int prereq_check(const Course *courses, int courseCnt,
                 const Student *s, int courseId);

#endif /* CONFLICT_H */
