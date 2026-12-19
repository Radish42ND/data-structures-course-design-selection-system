#ifndef LOTTERY_H
#define LOTTERY_H

#include "data.h"

/*
 * 候补队列接口。
 *
 * 候补队列是一个最大堆：
 *   priority 数值越大，优先级越高；waitlist_top / waitlist_pop 永远操作堆顶。
 * 选课、退课和抽签流程都通过下面这组操作维护队列，外部不需要关心堆的父子关系。
 */

/* 初始化候补队列（清空所有有效记录）。 */
void waitlist_init(WaitList *w);

/*
 * 向候补队列加入一条记录。
 * 返回：
 *   OK         加入成功
 *   ERR_FULL   队列已满（size 已达 MAX_WAIT）
 *   ERR_INVALID w/sid 非法，或学号超过 MAX_SID-1 个字符
 */
int waitlist_push(WaitList *w, const char *sid, int priority);

/*
 * 取出优先级最高的记录（出堆）。
 * sidOut 由调用者提供缓冲区，至少能容纳 MAX_SID 个字节。
 * 返回：
 *   OK           成功，学号写入 sidOut
 *   ERR_NOT_FOUND 队列为空
 *   ERR_INVALID   w/sidOut 为 nullptr 或堆数据非法
 */
int waitlist_pop(WaitList *w, char *sidOut);

/*
 * 查看优先级最高的记录，但不删除。
 * 返回码和输出参数约定与 waitlist_pop 相同。
 */
int waitlist_top(const WaitList *w, char *sidOut);

/*
 * 按学号删除候补队列中的一条记录。
 * 返回：
 *   OK           成功
 *   ERR_NOT_FOUND 队列中没有该学号
 *   ERR_INVALID   w/sid 非法
 *
 * 同一学号允许在底层堆中出现多次（去重由 enroll_course 负责）；
 * 本函数只删除最先找到的一条。
 */
int waitlist_remove(WaitList *w, const char *sid);

/*
 * 选课主流程。
 *
 * 处理顺序：
 *   1. 校验学号和课程是否存在；
 *   2. 检查是否已选过该课程（或已经在该课程候补队列中）；
 *   3. 检查与已选课程的时间冲突；
 *   4. 检查先修课；
 *   5. 课程未满：把 courseId 加入 chosen、enrolled 加 1，返回 OK；
 *      课程已满：按默认优先级加入该课程的候补队列，返回 STATUS_WAITLISTED。
 *
 * 默认优先级当前使用：
 *   priority = 学生年级 * 100 + (rand() % 100)
 * 该规则是 Word 分工文档中的“待确认”项，如后续调整，只需改 lottery.cpp。
 *
 * 返回：
 *   OK               正式选上
 *   STATUS_WAITLISTED 已接受选课请求，但进入候补
 *   ERR_NOT_FOUND    学号或课程不存在
 *   ERR_DUPLICATE    已选该课或已在候补队列中
 *   ERR_CONFLICT     时间冲突
 *   ERR_PREREQ       先修课未满足
 *   ERR_FULL         学生课表已满或候补队列已满
 *   ERR_INVALID      指针/计数等参数非法
 */
int enroll_course(Course *courses, int courseCnt,
                  Student *students, int studentCnt,
                  WaitList waitlists[], const char *sid, int courseId);

/*
 * 退课主流程。
 *
 * 从学生的 chosen 中删除 courseId，并把该课程的 enrolled 减 1；
 * 如果该课程有候补记录，则弹出优先级最高者自动递补：
 * 候补学生的 chosen 增加该课程、enrolled 加回 1。
 * 递补前会重新检查时间冲突和先修课；不合格的候补记录会被跳过并丢弃。
 *
 * 返回：
 *   OK             退课成功（必要时已经自动递补）
 *   ERR_NOT_FOUND  学生、课程不存在，或该学生没有选这门课
 *   ERR_INVALID    指针/计数等参数非法，或课程人数数据不一致
 */
int drop_course(Course *courses, int courseCnt,
                Student *students, int studentCnt,
                WaitList waitlists[], const char *sid, int courseId);

/*
 * 统一抽签（按课程逐门执行）。
 *
 * 对每门 enrolled < capacity 且候补队列非空的课程：
 *   1. 使用 srand(seed) 初始化随机数，并依次为候补学生重新计算
 *      priority = 年级 * 100 + (rand() % 100)；
 *   2. 按新优先级重建大顶堆；
 *   3. 反复弹出堆顶学生并递补，直到课程满员或候补队列为空。
 *
 * 同一初始数据和同一 seed 会得到同样的抽签结果；seed 不同会重新洗排名。
 * 因名额不足未递补者仍留在候补堆中；因冲突/先修课不合格被跳过的记录会被丢弃。
 * 该函数没有返回值，参数非法时直接不执行。
 */
void lottery_run(Course *courses, int courseCnt,
                 Student *students, int studentCnt,
                 WaitList waitlists[], unsigned seed);

#endif /* LOTTERY_H */
