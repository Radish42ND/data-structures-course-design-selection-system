#ifndef DATA_H
#define DATA_H

#define MAX_NAME      32
#define MAX_SID       16
#define MAX_COURSES   200
#define MAX_STUDENTS  200
#define MAX_SLOTS     4
#define MAX_PREREQ    8
#define MAX_CHOSEN    16
#define MAX_WAIT      64

#define OK                 0
#define STATUS_WAITLISTED  1
#define ERR_NOT_FOUND     -1
#define ERR_INVALID       -2
#define ERR_DUPLICATE     -3
#define ERR_CONFLICT      -4
#define ERR_FULL          -5
#define ERR_PREREQ        -6
#define ERR_IO            -7

typedef struct {
    int day;
    int start;
    int end;
} TimeSlot;

typedef struct {
    int  id;
    char name[MAX_NAME];
    int  credit;
    int  capacity;
    int  enrolled;
    TimeSlot slots[MAX_SLOTS];
    int  slotCnt;
    int  prereq[MAX_PREREQ];
    int  prereqCnt;
} Course;

typedef struct {
    char sid[MAX_SID];
    char name[MAX_NAME];
    int  grade;
    int  chosen[MAX_CHOSEN];
    int  chosenCnt;
} Student;

typedef struct {
    char sid[MAX_SID];
    int  priority;
} WaitEntry;

typedef struct {
    WaitEntry a[MAX_WAIT];
    int size;
} WaitList;

#endif