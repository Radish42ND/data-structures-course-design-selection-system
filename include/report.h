#ifndef REPORT_H
#define REPORT_H

#include "data.h"

void report_summary(const Course *courses, int courseCnt,
                    const Student *students, int studentCnt);
void report_top_courses(const Course *courses, int courseCnt, int k);
void report_waitlist(const Course *courses, int courseCnt,
                     const WaitList waitlists[]);

#endif