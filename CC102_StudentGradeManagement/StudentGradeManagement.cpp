#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define MAKE_DIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define MAKE_DIR(path) mkdir(path, 0755)
#endif

#define MIN_SUBJECTS     5
#define MAX_SUBJECTS     8
#define MAX_STUDENTS     50
#define MAX_ID_LEN       16
#define MAX_NAME_LEN     60
#define MAX_EMAIL_LEN    80
#define MAX_COURSE_LEN   20
#define MAX_BLOCK_LEN    15
#define MAX_SUBJ_LEN     50
#define MAX_PATH_LEN     160
#define MAX_RECORDS      (MAX_STUDENTS * MAX_SUBJECTS)

#define BOX_WIDTH        74

#define CAT_MAJOR        1
#define CAT_MINOR        2

#define TERM_PRELIM      1
#define TERM_MIDTERM     2
#define TERM_FINALS      3

#define NO_GRADE         -1.0f

#define DIR_ROOT         "SGM_Data"
#define DIR_CONFIG       "SGM_Data/config"
#define DIR_STUDENTS     "SGM_Data/students"
#define DIR_RECORDS      "SGM_Data/students/records"
#define DIR_REPORTS      "SGM_Data/reports"
#define DIR_BACKUPS      "SGM_Data/backups"

#define FILE_SUBJECTS    "SGM_Data/config/subjects.txt"
#define FILE_STUDENTS    "SGM_Data/students/students.txt"
#define FILE_REPORT      "SGM_Data/reports/class_summary_report.txt"
#define FILE_BK_SUBJECTS "SGM_Data/backups/subjects_backup.txt"
#define FILE_BK_STUDENTS "SGM_Data/backups/students_backup.txt"

#define COL_DEFAULT      7
#define COL_GRAY         8
#define COL_GREEN        10
#define COL_CYAN         11
#define COL_RED          12
#define COL_YELLOW       14
#define COL_WHITE        15

const float PASSING_GRADE   = 75.0f;
const float MAJOR_PRELIM_W  = 0.33f;
const float MAJOR_MIDTERM_W = 0.33f;
const float MAJOR_FINALS_W  = 0.34f;
const float MINOR_MIDTERM_W = 0.50f;
const float MINOR_FINALS_W  = 0.50f;

int  subjectCount = 0;
char subjectNames[MAX_SUBJECTS][MAX_SUBJ_LEN];
int  subjectCategory[MAX_SUBJECTS];

int  studentCount = 0;
char studentNumbers[MAX_STUDENTS][MAX_ID_LEN];
char studentNames[MAX_STUDENTS][MAX_NAME_LEN];
char studentEmails[MAX_STUDENTS][MAX_EMAIL_LEN];
char studentCourses[MAX_STUDENTS][MAX_COURSE_LEN];
char studentBlocks[MAX_STUDENTS][MAX_BLOCK_LEN];

float prelimGrades[MAX_RECORDS];
float midtermGrades[MAX_RECORDS];
float finalsGrades[MAX_RECORDS];

void  setColor(int color);
void  resetColor(void);
void  clearScreen(void);
void  printRule(int width, char corner, char fill);
void  printHeader(const char breadcrumb[]);
void  printSectionTitle(const char title[]);
void  printMenuItem(const char key[], const char title[], const char desc[], int keyColor);
void  printBoxKV(const char label[], const char value[], int valColor);
void  printSuccess(const char msg[]);
void  printWarning(const char msg[]);
void  printError(const char msg[]);
void  pauseScreen(void);

void  clearInputBuffer(void);
void  readLine(const char prompt[], char buffer[], int maxLen);
int   isValidStudentNumber(const char str[]);
int   isValidEmail(const char str[]);
void  readValidatedStudentNumber(const char prompt[], char buffer[], int excludeIdx);
void  readValidatedEmail(const char prompt[], char buffer[]);
int   getValidatedInt(const char prompt[], int minVal, int maxVal);
float getValidatedGrade(const char prompt[]);

int   gradeIdx(int studentIdx, int subjIdx);
void  initGradeArrays(void);
void  clearSubjectGrades(int subjIdx);

float computeTermAverage(const float grades[], int count);
float computeMajorFinal(float prelim, float midterm, float finals);
float computeMinorFinal(float midterm, float finals);
const char* getLetterGrade(float grade);
const char* getCategoryLabel(int category);

int   findStudentByName(const char targetName[]);
int   findStudentByNumber(const char targetNum[], int excludeIdx);
void  displayCategorizedSubjects(void);
void  displayStudentGradeCard(int sIdx);

void  displayMainMenu(void);
void  setupSubjects(void);
void  encodeTermGrades(void);
void  computeFinalGrading(void);
void  searchAndUpdateStudent(void);
void  displayClassSummary(void);

void  ensureDirectoryTree(void);
void  backupFile(const char srcPath[], const char dstPath[]);
void  exportClassReport(void);
void  loadDatabase(void);
void  saveDatabase(void);

int main(void) {
    int choice;

    initGradeArrays();
    loadDatabase();

    do {
        displayMainMenu();
        choice = getValidatedInt("  >> Select an option [0-5]: ", 0, 5);

        switch (choice) {
            case 1:
                setupSubjects();
                break;
            case 2:
                encodeTermGrades();
                break;
            case 3:
                computeFinalGrading();
                break;
            case 4:
                searchAndUpdateStudent();
                break;
            case 5:
                displayClassSummary();
                break;
            case 0:
                saveDatabase();
                clearScreen();
                printHeader("EXIT SYSTEM");
                printf("\n");
                printSuccess("All records and reports saved inside SGM_Data/ directory tree.");
                setColor(COL_CYAN);
                printf("\n  Thank you for using the Student Grade Management System (SGM).\n\n");
                resetColor();
                break;
            default:
                printError("Invalid option. Please select 0 to 5.");
                pauseScreen();
                break;
        }
    } while (choice != 0);

    return 0;
}

void setColor(int color) {
#ifdef _WIN32
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, (WORD)color);
#else
    (void)color;
#endif
}

void resetColor(void) {
    setColor(COL_DEFAULT);
}

void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void printRule(int width, char corner, char fill) {
    int i;
    printf("  %c", corner);
    for (i = 0; i < width - 2; i++) {
        putchar(fill);
    }
    printf("%c\n", corner);
}

void printHeader(const char breadcrumb[]) {
    setColor(COL_CYAN);
    printRule(BOX_WIDTH, '+', '=');

    printf("  |");
    setColor(COL_WHITE);
    printf("%18s%-35s%19s", "", "NTC STUDENT GRADE MANAGEMENT SYSTEM", "");
    setColor(COL_CYAN);
    printf("|\n");

    printf("  |");
    setColor(COL_GRAY);
    printf("%17s%-38s%17s", "", "National Teachers College | SGM Portal", "");
    setColor(COL_CYAN);
    printf("|\n");

    printRule(BOX_WIDTH, '+', '=');

    printf("  | ");
    setColor(COL_YELLOW);
    printf("PATH: %-64.64s", breadcrumb);
    setColor(COL_CYAN);
    printf(" |\n");

    printRule(BOX_WIDTH, '+', '-');
    resetColor();
}

void printSectionTitle(const char title[]) {
    printf("\n");
    setColor(COL_CYAN);
    printf("  [ %s ]\n", title);
    setColor(COL_GRAY);
    printf("  --------------------------------------------------------------------------\n");
    resetColor();
}

void printMenuItem(const char key[], const char title[], const char desc[], int keyColor) {
    setColor(COL_CYAN);  printf("  |   ");
    setColor(keyColor);  printf("%-3s", key);
    setColor(COL_WHITE); printf("  %-33.33s ", title);
    setColor(COL_GRAY);  printf("%-28.28s", desc);
    setColor(COL_CYAN);  printf("  |\n");
    resetColor();
}

void printBoxKV(const char label[], const char value[], int valColor) {
    setColor(COL_CYAN);  printf("  |  ");
    setColor(COL_GRAY);  printf("%-17.17s", label);
    setColor(valColor);  printf("%-51.51s", value);
    setColor(COL_CYAN);  printf("  |\n");
    resetColor();
}

void printSuccess(const char msg[]) {
    setColor(COL_GREEN);
    printf("  [OK] %s\n", msg);
    resetColor();
}

void printWarning(const char msg[]) {
    setColor(COL_YELLOW);
    printf("  [!] %s\n", msg);
    resetColor();
}

void printError(const char msg[]) {
    setColor(COL_RED);
    printf("  [X] %s\n", msg);
    resetColor();
}

void pauseScreen(void) {
    setColor(COL_GRAY);
    printf("\n  Press [ENTER] to return to the Main Menu...");
    resetColor();
    getchar();
}

void clearInputBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

void readLine(const char prompt[], char buffer[], int maxLen) {
    int valid = 0;
    int i;
    while (!valid) {
        setColor(COL_YELLOW);
        printf("%s", prompt);
        setColor(COL_WHITE);
        if (fgets(buffer, maxLen, stdin) != NULL) {
            buffer[strcspn(buffer, "\r\n")] = '\0';
            for (i = 0; buffer[i] != '\0'; i++) {
                if (buffer[i] == '|') {
                    buffer[i] = '-';
                }
            }
            if (strlen(buffer) > 0) {
                valid = 1;
            } else {
                printError("Input cannot be empty. Please try again.");
            }
        }
        resetColor();
    }
}

int isValidStudentNumber(const char str[]) {
    int i;
    if (strlen(str) != 7) {
        return 0;
    }
    for (i = 0; i < 7; i++) {
        if (!isdigit((unsigned char)str[i])) {
            return 0;
        }
    }
    return 1;
}

int isValidEmail(const char str[]) {
    int i, atPos = -1, dotAfterAt = 0;
    int len = (int)strlen(str);

    if (len < 5) {
        return 0;
    }
    for (i = 0; i < len; i++) {
        if (isspace((unsigned char)str[i])) {
            return 0;
        }
        if (str[i] == '@') {
            if (atPos != -1) {
                return 0;
            }
            atPos = i;
        } else if (str[i] == '.' && atPos != -1 && i > atPos + 1) {
            dotAfterAt = 1;
        }
    }
    return (atPos > 0 && dotAfterAt && str[len - 1] != '.');
}

void readValidatedStudentNumber(const char prompt[], char buffer[], int excludeIdx) {
    int valid = 0;
    while (!valid) {
        readLine(prompt, buffer, MAX_ID_LEN);
        if (!isValidStudentNumber(buffer)) {
            printError("Invalid student number. Enter exactly 7 numeric digits.");
        } else if (findStudentByNumber(buffer, excludeIdx) != -1) {
            printError("Student number already exists. Enter a unique 7-digit number.");
        } else {
            valid = 1;
        }
    }
}

void readValidatedEmail(const char prompt[], char buffer[]) {
    int valid = 0;
    while (!valid) {
        readLine(prompt, buffer, MAX_EMAIL_LEN);
        if (!isValidEmail(buffer)) {
            printError("Invalid email address format. Please try again.");
        } else {
            valid = 1;
        }
    }
}

int getValidatedInt(const char prompt[], int minVal, int maxVal) {
    int value;
    int status;

    do {
        setColor(COL_YELLOW);
        printf("%s", prompt);
        setColor(COL_WHITE);
        status = scanf("%d", &value);
        clearInputBuffer();
        resetColor();

        if (status != 1 || value < minVal || value > maxVal) {
            setColor(COL_RED);
            printf("  [X] Invalid input. Enter a whole number between %d and %d.\n", minVal, maxVal);
            resetColor();
        }
    } while (status != 1 || value < minVal || value > maxVal);

    return value;
}

float getValidatedGrade(const char prompt[]) {
    float grade;
    int status;

    do {
        setColor(COL_YELLOW);
        printf("%s", prompt);
        setColor(COL_WHITE);
        status = scanf("%f", &grade);
        clearInputBuffer();
        resetColor();

        if (status != 1 || grade < 0.0f || grade > 100.0f) {
            printError("Invalid grade. Enter a numeric value from 0.00 to 100.00.");
        }
    } while (status != 1 || grade < 0.0f || grade > 100.0f);

    return grade;
}

int gradeIdx(int studentIdx, int subjIdx) {
    return (studentIdx * MAX_SUBJECTS) + subjIdx;
}

void initGradeArrays(void) {
    int i;
    for (i = 0; i < MAX_RECORDS; i++) {
        prelimGrades[i]  = NO_GRADE;
        midtermGrades[i] = NO_GRADE;
        finalsGrades[i]  = NO_GRADE;
    }
}

void clearSubjectGrades(int subjIdx) {
    int s, idx;
    for (s = 0; s < studentCount; s++) {
        idx = gradeIdx(s, subjIdx);
        prelimGrades[idx]  = NO_GRADE;
        midtermGrades[idx] = NO_GRADE;
        finalsGrades[idx]  = NO_GRADE;
    }
}

float computeTermAverage(const float grades[], int count) {
    int i;
    float sum = 0.0f;

    if (count <= 0) {
        return 0.0f;
    }
    for (i = 0; i < count; i++) {
        sum += grades[i];
    }
    return sum / (float)count;
}

float computeMajorFinal(float prelim, float midterm, float finals) {
    return (prelim * MAJOR_PRELIM_W) + (midterm * MAJOR_MIDTERM_W) + (finals * MAJOR_FINALS_W);
}

float computeMinorFinal(float midterm, float finals) {
    return (midterm * MINOR_MIDTERM_W) + (finals * MINOR_FINALS_W);
}

const char* getLetterGrade(float grade) {
    if (grade >= 97.0f) {
        return "A";
    } else if (grade >= 94.0f) {
        return "A-";
    } else if (grade >= 91.0f) {
        return "B+";
    } else if (grade >= 88.0f) {
        return "B";
    } else if (grade >= 85.0f) {
        return "B-";
    } else if (grade >= 80.0f) {
        return "C+";
    } else if (grade >= PASSING_GRADE) {
        return "C";
    } else {
        return "F";
    }
}

const char* getCategoryLabel(int category) {
    if (category == CAT_MAJOR) {
        return "MAJOR";
    }
    return "MINOR";
}

int findStudentByName(const char targetName[]) {
    int i, j;
    int match;

    for (i = 0; i < studentCount; i++) {
        if (strlen(studentNames[i]) == strlen(targetName)) {
            match = 1;
            for (j = 0; targetName[j] != '\0'; j++) {
                if (tolower((unsigned char)studentNames[i][j]) !=
                    tolower((unsigned char)targetName[j])) {
                    match = 0;
                    break;
                }
            }
            if (match) {
                return i;
            }
        }
    }
    return -1;
}

int findStudentByNumber(const char targetNum[], int excludeIdx) {
    int i;
    for (i = 0; i < studentCount; i++) {
        if (i == excludeIdx) {
            continue;
        }
        if (strcmp(studentNumbers[i], targetNum) == 0) {
            return i;
        }
    }
    return -1;
}

void displayCategorizedSubjects(void) {
    int i;
    int found;

    printSectionTitle("MAJOR SUBJECTS  (Prelim 33% | Midterm 33% | Finals 34%)");
    found = 0;
    for (i = 0; i < subjectCount; i++) {
        if (subjectCategory[i] == CAT_MAJOR) {
            setColor(COL_CYAN);
            printf("    [%d] ", i + 1);
            setColor(COL_WHITE);
            printf("%-45.45s ", subjectNames[i]);
            setColor(COL_YELLOW);
            printf("[MAJOR]\n");
            resetColor();
            found = 1;
        }
    }
    if (!found) {
        setColor(COL_GRAY);
        printf("    No major subjects configured.\n");
        resetColor();
    }

    printSectionTitle("MINOR SUBJECTS  (Midterm 50% | Finals 50%)");
    found = 0;
    for (i = 0; i < subjectCount; i++) {
        if (subjectCategory[i] == CAT_MINOR) {
            setColor(COL_CYAN);
            printf("    [%d] ", i + 1);
            setColor(COL_WHITE);
            printf("%-45.45s ", subjectNames[i]);
            setColor(COL_GREEN);
            printf("[MINOR]\n");
            resetColor();
            found = 1;
        }
    }
    if (!found) {
        setColor(COL_GRAY);
        printf("    No minor subjects configured.\n");
        resetColor();
    }
}

void displayStudentGradeCard(int sIdx) {
    int pass, i, idx;
    float p, m, f, finalGrade;

    printf("\n");
    setColor(COL_CYAN);
    printRule(BOX_WIDTH, '+', '=');

    printf("  | ");
    setColor(COL_WHITE);  printf("STUDENT: %-33.33s", studentNames[sIdx]);
    setColor(COL_GRAY);   printf(" | ");
    setColor(COL_YELLOW); printf("STUDENT NO: %-13.13s", studentNumbers[sIdx]);
    setColor(COL_CYAN);   printf(" |\n");

    printf("  | ");
    setColor(COL_WHITE); printf("COURSE: %-8.8s", studentCourses[sIdx]);
    setColor(COL_GRAY);  printf(" | ");
    setColor(COL_WHITE); printf("BLK: %-6.6s", studentBlocks[sIdx]);
    setColor(COL_GRAY);  printf(" | ");
    setColor(COL_WHITE); printf("EMAIL: %-30.30s", studentEmails[sIdx]);
    setColor(COL_CYAN);  printf(" |\n");
    printRule(BOX_WIDTH, '+', '-');

    printf("  |");
    setColor(COL_YELLOW);
    printf(" %-20s %-4s | %6s | %7s | %6s | %6s | %-5s ",
           "SUBJECT", "TYPE", "PRELIM", "MIDTERM", "FINALS", "FINAL", "EVAL");
    setColor(COL_CYAN);
    printf("|\n");
    printRule(BOX_WIDTH, '+', '-');
    resetColor();

    for (pass = CAT_MAJOR; pass <= CAT_MINOR; pass++) {
        for (i = 0; i < subjectCount; i++) {
            if (subjectCategory[i] != pass) {
                continue;
            }
            idx = gradeIdx(sIdx, i);
            p = prelimGrades[idx];
            m = midtermGrades[idx];
            f = finalsGrades[idx];

            setColor(COL_CYAN);  printf("  | ");
            setColor(COL_WHITE); printf("%-20.20s ", subjectNames[i]);

            if (subjectCategory[i] == CAT_MAJOR) {
                setColor(COL_YELLOW); printf("%-4s", "MAJ");
            } else {
                setColor(COL_GREEN);  printf("%-4s", "MIN");
            }

            setColor(COL_GRAY); printf(" | ");

            if (subjectCategory[i] == CAT_MINOR) {
                setColor(COL_GRAY);  printf("%6s", "N/A");
            } else if (p >= 0.0f) {
                setColor(COL_WHITE); printf("%6.2f", p);
            } else {
                setColor(COL_GRAY);  printf("%6s", "---");
            }

            setColor(COL_GRAY); printf(" | ");

            if (m >= 0.0f) { setColor(COL_WHITE); printf("%7.2f", m); }
            else           { setColor(COL_GRAY);  printf("%7s", "---"); }

            setColor(COL_GRAY); printf(" | ");

            if (f >= 0.0f) { setColor(COL_WHITE); printf("%6.2f", f); }
            else           { setColor(COL_GRAY);  printf("%6s", "---"); }

            setColor(COL_GRAY); printf(" | ");

            if (subjectCategory[i] == CAT_MAJOR) {
                if (p >= 0.0f && m >= 0.0f && f >= 0.0f) {
                    finalGrade = computeMajorFinal(p, m, f);
                    setColor(COL_WHITE); printf("%6.2f", finalGrade);
                    setColor(COL_GRAY);  printf(" | ");
                    setColor(finalGrade >= PASSING_GRADE ? COL_GREEN : COL_RED);
                    printf("%-5s", getLetterGrade(finalGrade));
                } else {
                    setColor(COL_GRAY);   printf("%6s | ", "---");
                    setColor(COL_YELLOW); printf("%-5s", "INC");
                }
            } else {
                if (m >= 0.0f && f >= 0.0f) {
                    finalGrade = computeMinorFinal(m, f);
                    setColor(COL_WHITE); printf("%6.2f", finalGrade);
                    setColor(COL_GRAY);  printf(" | ");
                    setColor(finalGrade >= PASSING_GRADE ? COL_GREEN : COL_RED);
                    printf("%-5s", getLetterGrade(finalGrade));
                } else {
                    setColor(COL_GRAY);   printf("%6s | ", "---");
                    setColor(COL_YELLOW); printf("%-5s", "INC");
                }
            }

            setColor(COL_CYAN); printf(" |\n");
            resetColor();
        }
    }

    setColor(COL_CYAN);
    printRule(BOX_WIDTH, '+', '=');
    resetColor();
}

void displayMainMenu(void) {
    char subjBuf[16];
    char studBuf[16];

    clearScreen();
    printHeader("MAIN MENU");

    sprintf(subjBuf, "%d/%d", subjectCount, MAX_SUBJECTS);
    sprintf(studBuf, "%d/%d", studentCount, MAX_STUDENTS);

    setColor(COL_CYAN);  printf("  |  ");
    setColor(COL_GRAY);  printf("Subjects: ");
    setColor(subjectCount >= MIN_SUBJECTS ? COL_GREEN : COL_YELLOW);
    printf("%-4s", subjBuf);
    setColor(COL_GRAY);  printf("   |   Students: ");
    setColor(COL_WHITE); printf("%-6s", studBuf);
    setColor(COL_GRAY);  printf("   |   Storage: ");
    setColor(COL_GREEN); printf("%-15s", "SGM_Data/ Tree");
    setColor(COL_CYAN);  printf("  |\n");
    printRule(BOX_WIDTH, '+', '=');

    printf("  |%72s|\n", "");
    printMenuItem("[1]", "Setup / Manage Handled Subjects", "(5-8 Major & Minor)",          COL_CYAN);
    printMenuItem("[2]", "Encode Term Grades",              "(Prelim / Midterm / Finals)",  COL_CYAN);
    printMenuItem("[3]", "Compute Final Grading",           "(Major 33/33/34 | Min 50/50)", COL_CYAN);
    printMenuItem("[4]", "Search & Update Student Record",  "(Full Name Search & Edit)",    COL_CYAN);
    printMenuItem("[5]", "Class Grade Matrix & Summary",    "(Full Class Report)",          COL_CYAN);
    setColor(COL_CYAN);
    printf("  |%72s|\n", "");

    setColor(COL_GRAY);
    printRule(BOX_WIDTH, '+', '-');
    printMenuItem("[0]", "Save & Exit System",              "(Sync Files & Export Report)", COL_RED);

    setColor(COL_CYAN);
    printRule(BOX_WIDTH, '+', '=');
    resetColor();
    printf("\n");
}

void setupSubjects(void) {
    int i, count, action, slot, newCat, clearChoice, confirm, s;
    char prompt[100];

    clearScreen();
    printHeader("MAIN MENU > SETUP / MANAGE SUBJECTS");

    if (subjectCount > 0) {
        displayCategorizedSubjects();
        printSectionTitle("SUBJECT MANAGEMENT OPTIONS");
        setColor(COL_CYAN); printf("    [1] "); setColor(COL_WHITE); printf("Update Specific Subject Slot\n");
        setColor(COL_CYAN); printf("    [2] "); setColor(COL_WHITE); printf("Add New Subject Slot\n");
        setColor(COL_CYAN); printf("    [3] "); setColor(COL_WHITE); printf("Replace All Subjects\n");
        setColor(COL_RED);  printf("    [0] "); setColor(COL_WHITE); printf("Back to Main Menu\n\n");
        resetColor();

        action = getValidatedInt("  >> Select Action [0-3]: ", 0, 3);
        if (action == 0) {
            return;
        }

        if (action == 1) {
            slot = getValidatedInt("  >> Enter Subject Slot Number to Update: ", 1, subjectCount) - 1;
            setColor(COL_GRAY);
            printf("\n  Current Slot [%d]: %s [%s]\n\n",
                   slot + 1, subjectNames[slot], getCategoryLabel(subjectCategory[slot]));
            resetColor();

            sprintf(prompt, "  Subject #%d Name : ", slot + 1);
            readLine(prompt, subjectNames[slot], MAX_SUBJ_LEN);
            newCat = getValidatedInt("  Category [1=Major, 2=Minor]: ", CAT_MAJOR, CAT_MINOR);

            if (studentCount > 0) {
                clearChoice = getValidatedInt("  Clear saved grades for this subject slot? [1=Yes, 0=No]: ", 0, 1);
                if (clearChoice == 1) {
                    clearSubjectGrades(slot);
                } else if (subjectCategory[slot] == CAT_MAJOR && newCat == CAT_MINOR) {
                    for (s = 0; s < studentCount; s++) {
                        prelimGrades[gradeIdx(s, slot)] = NO_GRADE;
                    }
                }
            }
            subjectCategory[slot] = newCat;

            saveDatabase();
            clearScreen();
            printHeader("MAIN MENU > SETUP / MANAGE SUBJECTS > UPDATED");
            printf("\n");
            printSuccess("Subject slot updated and saved.");
            displayCategorizedSubjects();
            pauseScreen();
            return;
        }

        if (action == 2) {
            if (subjectCount >= MAX_SUBJECTS) {
                printf("\n");
                printWarning("Maximum limit of 8 subjects has already been reached.");
                pauseScreen();
                return;
            }
            slot = subjectCount;
            setColor(COL_CYAN);
            printf("\n  --- New Subject Slot [%d/%d] ---\n", slot + 1, MAX_SUBJECTS);
            resetColor();
            sprintf(prompt, "  Subject #%d Name : ", slot + 1);
            readLine(prompt, subjectNames[slot], MAX_SUBJ_LEN);
            subjectCategory[slot] = getValidatedInt("  Category [1=Major, 2=Minor]: ", CAT_MAJOR, CAT_MINOR);
            clearSubjectGrades(slot);
            subjectCount++;

            saveDatabase();
            clearScreen();
            printHeader("MAIN MENU > SETUP / MANAGE SUBJECTS > ADDED");
            printf("\n");
            printSuccess("New subject added and saved.");
            displayCategorizedSubjects();
            pauseScreen();
            return;
        }

        if (action == 3) {
            confirm = getValidatedInt("  Replace all subjects and clear existing grades? [1=Yes, 0=Cancel]: ", 0, 1);
            if (confirm == 0) {
                return;
            }
            initGradeArrays();
        }
    }

    printf("\n");
    count = getValidatedInt("  Number of Handled Subjects [5-8]: ", MIN_SUBJECTS, MAX_SUBJECTS);
    subjectCount = count;

    for (i = 0; i < subjectCount; i++) {
        setColor(COL_CYAN);
        printf("\n  --- Subject [%d/%d] ---\n", i + 1, subjectCount);
        resetColor();
        sprintf(prompt, "  Subject #%d Name : ", i + 1);
        readLine(prompt, subjectNames[i], MAX_SUBJ_LEN);
        subjectCategory[i] = getValidatedInt("  Category [1=Major, 2=Minor]: ", CAT_MAJOR, CAT_MINOR);
    }

    saveDatabase();
    clearScreen();
    printHeader("MAIN MENU > SETUP / MANAGE SUBJECTS > SAVED");
    printf("\n");
    printSuccess("Subjects saved to SGM_Data/config/subjects.txt.");
    displayCategorizedSubjects();
    pauseScreen();
}

void encodeTermGrades(void) {
    int termChoice, sIdx, pass, i, idx;
    int encodedCount = 0;
    float termTempGrades[MAX_SUBJECTS];
    float grade, termAvg;
    char name[MAX_NAME_LEN];
    char stuNum[MAX_ID_LEN];
    char email[MAX_EMAIL_LEN];
    char course[MAX_COURSE_LEN];
    char block[MAX_BLOCK_LEN];
    char termLabel[15];
    char breadcrumb[80];
    char prompt[110];
    char valBuf[80];

    clearScreen();
    printHeader("MAIN MENU > ENCODE TERM GRADES");

    if (subjectCount < MIN_SUBJECTS) {
        printf("\n");
        printWarning("Please configure 5 to 8 handled subjects first using Menu [1].");
        pauseScreen();
        return;
    }

    printSectionTitle("SELECT GRADING PERIOD");
    setColor(COL_CYAN); printf("    [1] "); setColor(COL_WHITE); printf("Prelim   ");
    setColor(COL_GRAY); printf("(Major subjects only)\n");
    setColor(COL_CYAN); printf("    [2] "); setColor(COL_WHITE); printf("Midterm  ");
    setColor(COL_GRAY); printf("(Major & Minor subjects)\n");
    setColor(COL_CYAN); printf("    [3] "); setColor(COL_WHITE); printf("Finals   ");
    setColor(COL_GRAY); printf("(Major & Minor subjects)\n");
    setColor(COL_RED);  printf("    [0] "); setColor(COL_WHITE); printf("Back to Main Menu\n\n");
    resetColor();

    termChoice = getValidatedInt("  >> Select Term [0-3]: ", 0, 3);
    if (termChoice == 0) {
        return;
    }

    switch (termChoice) {
        case TERM_PRELIM:  strcpy(termLabel, "PRELIM");  break;
        case TERM_MIDTERM: strcpy(termLabel, "MIDTERM"); break;
        case TERM_FINALS:  strcpy(termLabel, "FINALS");  break;
    }

    sprintf(breadcrumb, "MAIN MENU > ENCODE TERM GRADES > %s", termLabel);
    clearScreen();
    printHeader(breadcrumb);

    printSectionTitle("STUDENT INFORMATION");
    readLine("  Student Full Name : ", name, MAX_NAME_LEN);

    sIdx = findStudentByName(name);
    if (sIdx != -1) {
        printSuccess("Existing student record found and loaded.");
        setColor(COL_GRAY);
        printf("  Student No: %s | Course: %s | Block: %s\n",
               studentNumbers[sIdx], studentCourses[sIdx], studentBlocks[sIdx]);
        resetColor();
    } else {
        if (studentCount >= MAX_STUDENTS) {
            printf("\n");
            printError("Student capacity reached. Cannot register additional students.");
            pauseScreen();
            return;
        }
        printWarning("Student not found. Enter details to create a new record.");
        readValidatedStudentNumber("  Student Number    : ", stuNum, -1);
        readValidatedEmail("  Student Email     : ", email);
        readLine("  Course            : ", course, MAX_COURSE_LEN);
        readLine("  Block / Section   : ", block, MAX_BLOCK_LEN);

        sIdx = studentCount;
        strcpy(studentNames[sIdx], name);
        strcpy(studentNumbers[sIdx], stuNum);
        strcpy(studentEmails[sIdx], email);
        strcpy(studentCourses[sIdx], course);
        strcpy(studentBlocks[sIdx], block);
        studentCount++;
        printSuccess("New student profile registered.");
    }

    for (pass = CAT_MAJOR; pass <= CAT_MINOR; pass++) {
        if (pass == CAT_MAJOR) {
            printSectionTitle("MAJOR SUBJECTS");
        } else {
            printSectionTitle("MINOR SUBJECTS");
            if (termChoice == TERM_PRELIM) {
                setColor(COL_GRAY);
                printf("  Skipped: Minor subjects are graded on Midterm (50%%) and Finals (50%%) only.\n");
                resetColor();
                continue;
            }
        }

        for (i = 0; i < subjectCount; i++) {
            if (subjectCategory[i] != pass) {
                continue;
            }
            sprintf(prompt, "  [%d/%d] %-32.32s (%s 0-100): ",
                    i + 1, subjectCount, subjectNames[i], termLabel);
            grade = getValidatedGrade(prompt);

            idx = gradeIdx(sIdx, i);
            if (termChoice == TERM_PRELIM) {
                prelimGrades[idx] = grade;
            } else if (termChoice == TERM_MIDTERM) {
                midtermGrades[idx] = grade;
            } else {
                finalsGrades[idx] = grade;
            }

            termTempGrades[encodedCount] = grade;
            encodedCount++;
        }
    }

    if (encodedCount > 0) {
        termAvg = computeTermAverage(termTempGrades, encodedCount);
        printf("\n");
        setColor(COL_CYAN);
        printRule(BOX_WIDTH, '+', '=');
        printf("  | ");
        setColor(COL_WHITE);
        printf("%-70s", "TERM ENCODING SUMMARY");
        setColor(COL_CYAN);
        printf(" |\n");
        printRule(BOX_WIDTH, '+', '-');
        resetColor();

        printBoxKV("Student        : ", studentNames[sIdx], COL_WHITE);
        printBoxKV("Student Number : ", studentNumbers[sIdx], COL_YELLOW);
        sprintf(valBuf, "%s - Block %s", studentCourses[sIdx], studentBlocks[sIdx]);
        printBoxKV("Course & Block : ", valBuf, COL_WHITE);
        printBoxKV("Grading Period : ", termLabel, COL_YELLOW);
        sprintf(valBuf, "%d", encodedCount);
        printBoxKV("Subjects Saved : ", valBuf, COL_WHITE);
        sprintf(valBuf, "%.2f", termAvg);
        printBoxKV("Term Average   : ", valBuf, COL_WHITE);
        printBoxKV("Evaluation     : ", getLetterGrade(termAvg),
                   (termAvg >= PASSING_GRADE) ? COL_GREEN : COL_RED);

        setColor(COL_CYAN);
        printRule(BOX_WIDTH, '+', '=');
        resetColor();
    } else {
        printWarning("No subjects matched this grading period.");
    }

    saveDatabase();
    pauseScreen();
}

void computeFinalGrading(void) {
    int catChoice, lookupMode, studentChoice, subjChoice;
    int i, idx, validCount;
    int matchingSubjIndices[MAX_SUBJECTS];
    float p, m, f, finalGrade;
    char query[MAX_NAME_LEN];
    char titleBuf[75];
    char valBuf[80];

    clearScreen();
    printHeader("MAIN MENU > COMPUTE FINAL GRADING");

    if (subjectCount < MIN_SUBJECTS || studentCount == 0) {
        printf("\n");
        printWarning("Configured subjects and at least one student record are required.");
        pauseScreen();
        return;
    }

    printSectionTitle("SELECT SUBJECT CATEGORY");
    setColor(COL_CYAN); printf("    [1] "); setColor(COL_WHITE); printf("Major Subject  ");
    setColor(COL_GRAY); printf("(33%% Prelim + 33%% Midterm + 34%% Finals)\n");
    setColor(COL_CYAN); printf("    [2] "); setColor(COL_WHITE); printf("Minor Subject  ");
    setColor(COL_GRAY); printf("(50%% Midterm + 50%% Finals)\n");
    setColor(COL_RED);  printf("    [0] "); setColor(COL_WHITE); printf("Back to Main Menu\n\n");
    resetColor();

    catChoice = getValidatedInt("  >> Select Category [0-2]: ", 0, 2);
    if (catChoice == 0) {
        return;
    }

    validCount = 0;
    for (i = 0; i < subjectCount; i++) {
        if (subjectCategory[i] == catChoice) {
            matchingSubjIndices[validCount] = i;
            validCount++;
        }
    }

    if (validCount == 0) {
        printf("\n");
        printWarning("No subjects are configured under this category.");
        pauseScreen();
        return;
    }

    printSectionTitle("SELECT STUDENT");
    setColor(COL_CYAN); printf("    [1] "); setColor(COL_WHITE); printf("Search by Full Name\n");
    setColor(COL_CYAN); printf("    [2] "); setColor(COL_WHITE); printf("Select from Student List\n");
    setColor(COL_RED);  printf("    [0] "); setColor(COL_WHITE); printf("Back to Main Menu\n\n");
    resetColor();

    lookupMode = getValidatedInt("  >> Select Option [0-2]: ", 0, 2);
    if (lookupMode == 0) {
        return;
    }

    if (lookupMode == 1) {
        readLine("  Student Full Name : ", query, MAX_NAME_LEN);
        studentChoice = findStudentByName(query);
        if (studentChoice == -1) {
            printf("\n");
            printError("Student record not found.");
            pauseScreen();
            return;
        }
    } else {
        printSectionTitle("REGISTERED STUDENTS");
        for (i = 0; i < studentCount; i++) {
            setColor(COL_CYAN);
            printf("    [%2d] ", i + 1);
            setColor(COL_WHITE);
            printf("%-30.30s ", studentNames[i]);
            setColor(COL_GRAY);
            printf("%s %s\n", studentCourses[i], studentBlocks[i]);
            resetColor();
        }
        printf("\n");
        studentChoice = getValidatedInt("  >> Enter Student Index: ", 1, studentCount) - 1;
    }

    printSectionTitle("SELECT SUBJECT");
    for (i = 0; i < validCount; i++) {
        setColor(COL_CYAN);
        printf("    [%d] ", i + 1);
        setColor(COL_WHITE);
        printf("%s\n", subjectNames[matchingSubjIndices[i]]);
        resetColor();
    }
    printf("\n");
    subjChoice = getValidatedInt("  >> Enter Subject Number: ", 1, validCount) - 1;

    idx = gradeIdx(studentChoice, matchingSubjIndices[subjChoice]);
    p = prelimGrades[idx];
    m = midtermGrades[idx];
    f = finalsGrades[idx];

    clearScreen();
    printHeader("MAIN MENU > COMPUTE FINAL GRADING > REPORT");
    printf("\n");

    sprintf(titleBuf, "FINAL GRADE REPORT  [%s SUBJECT]", getCategoryLabel(catChoice));
    setColor(COL_CYAN);
    printRule(BOX_WIDTH, '+', '=');
    printf("  | ");
    setColor(COL_WHITE);
    printf("%-70.70s", titleBuf);
    setColor(COL_CYAN);
    printf(" |\n");
    printRule(BOX_WIDTH, '+', '-');
    resetColor();

    printBoxKV("Student        : ", studentNames[studentChoice], COL_WHITE);
    printBoxKV("Student Number : ", studentNumbers[studentChoice], COL_YELLOW);
    sprintf(valBuf, "%s - Block %s", studentCourses[studentChoice], studentBlocks[studentChoice]);
    printBoxKV("Course & Block : ", valBuf, COL_WHITE);
    printBoxKV("Subject        : ", subjectNames[matchingSubjIndices[subjChoice]], COL_WHITE);

    setColor(COL_CYAN);
    printRule(BOX_WIDTH, '+', '-');
    resetColor();

    if (catChoice == CAT_MAJOR) {
        if (p >= 0.0f) { sprintf(valBuf, "%.2f", p); printBoxKV("Prelim  (33%)  : ", valBuf, COL_WHITE); }
        else           { printBoxKV("Prelim  (33%)  : ", "Not Encoded", COL_YELLOW); }

        if (m >= 0.0f) { sprintf(valBuf, "%.2f", m); printBoxKV("Midterm (33%)  : ", valBuf, COL_WHITE); }
        else           { printBoxKV("Midterm (33%)  : ", "Not Encoded", COL_YELLOW); }

        if (f >= 0.0f) { sprintf(valBuf, "%.2f", f); printBoxKV("Finals  (34%)  : ", valBuf, COL_WHITE); }
        else           { printBoxKV("Finals  (34%)  : ", "Not Encoded", COL_YELLOW); }

        setColor(COL_CYAN);
        printRule(BOX_WIDTH, '+', '-');
        resetColor();

        if (p >= 0.0f && m >= 0.0f && f >= 0.0f) {
            finalGrade = computeMajorFinal(p, m, f);
            sprintf(valBuf, "%.2f", finalGrade);
            printBoxKV("FINAL GRADE    : ", valBuf, COL_WHITE);
            printBoxKV("EVALUATION     : ", getLetterGrade(finalGrade),
                       (finalGrade >= PASSING_GRADE) ? COL_GREEN : COL_RED);
        } else {
            printBoxKV("STATUS         : ", "INC", COL_YELLOW);
        }
    } else {
        if (m >= 0.0f) { sprintf(valBuf, "%.2f", m); printBoxKV("Midterm (50%)  : ", valBuf, COL_WHITE); }
        else           { printBoxKV("Midterm (50%)  : ", "Not Encoded", COL_YELLOW); }

        if (f >= 0.0f) { sprintf(valBuf, "%.2f", f); printBoxKV("Finals  (50%)  : ", valBuf, COL_WHITE); }
        else           { printBoxKV("Finals  (50%)  : ", "Not Encoded", COL_YELLOW); }

        setColor(COL_CYAN);
        printRule(BOX_WIDTH, '+', '-');
        resetColor();

        if (m >= 0.0f && f >= 0.0f) {
            finalGrade = computeMinorFinal(m, f);
            sprintf(valBuf, "%.2f", finalGrade);
            printBoxKV("FINAL GRADE    : ", valBuf, COL_WHITE);
            printBoxKV("EVALUATION     : ", getLetterGrade(finalGrade),
                       (finalGrade >= PASSING_GRADE) ? COL_GREEN : COL_RED);
        } else {
            printBoxKV("STATUS         : ", "INC", COL_YELLOW);
        }
    }

    setColor(COL_CYAN);
    printRule(BOX_WIDTH, '+', '=');
    resetColor();
    pauseScreen();
}

void searchAndUpdateStudent(void) {
    char query[MAX_NAME_LEN];
    char newName[MAX_NAME_LEN];
    char newNum[MAX_ID_LEN];
    char newEmail[MAX_EMAIL_LEN];
    char newCourse[MAX_COURSE_LEN];
    char newBlock[MAX_BLOCK_LEN];
    int sIdx, action, subjNum, termNum, idx;
    float newGrade;

    clearScreen();
    printHeader("MAIN MENU > SEARCH & UPDATE STUDENT RECORD");

    if (studentCount == 0) {
        printf("\n");
        printWarning("No student records saved yet.");
        pauseScreen();
        return;
    }

    printf("\n");
    readLine("  Student Full Name : ", query, MAX_NAME_LEN);

    sIdx = findStudentByName(query);
    if (sIdx == -1) {
        printf("\n");
        printError("No student matched that full name.");
        pauseScreen();
        return;
    }

    displayStudentGradeCard(sIdx);

    printSectionTitle("UPDATE OPTIONS");
    setColor(COL_CYAN); printf("    [1] "); setColor(COL_WHITE); printf("Update Subject Grade\n");
    setColor(COL_CYAN); printf("    [2] "); setColor(COL_WHITE); printf("Update Student Details\n");
    setColor(COL_RED);  printf("    [0] "); setColor(COL_WHITE); printf("Back to Main Menu\n\n");
    resetColor();

    action = getValidatedInt("  >> Select Action [0-2]: ", 0, 2);
    if (action == 1) {
        displayCategorizedSubjects();
        printf("\n");
        subjNum = getValidatedInt("  >> Enter Subject Number to Update: ", 1, subjectCount) - 1;

        printf("\n");
        if (subjectCategory[subjNum] == CAT_MINOR) {
            setColor(COL_CYAN); printf("    [2] "); setColor(COL_WHITE); printf("Midterm\n");
            setColor(COL_CYAN); printf("    [3] "); setColor(COL_WHITE); printf("Finals\n\n");
            resetColor();
            termNum = getValidatedInt("  >> Select Term [2-3]: ", TERM_MIDTERM, TERM_FINALS);
        } else {
            setColor(COL_CYAN); printf("    [1] "); setColor(COL_WHITE); printf("Prelim\n");
            setColor(COL_CYAN); printf("    [2] "); setColor(COL_WHITE); printf("Midterm\n");
            setColor(COL_CYAN); printf("    [3] "); setColor(COL_WHITE); printf("Finals\n\n");
            resetColor();
            termNum = getValidatedInt("  >> Select Term [1-3]: ", TERM_PRELIM, TERM_FINALS);
        }

        newGrade = getValidatedGrade("  >> Enter New Grade (0-100): ");
        idx = gradeIdx(sIdx, subjNum);

        if (termNum == TERM_PRELIM) {
            prelimGrades[idx] = newGrade;
        } else if (termNum == TERM_MIDTERM) {
            midtermGrades[idx] = newGrade;
        } else {
            finalsGrades[idx] = newGrade;
        }

        saveDatabase();
        clearScreen();
        printHeader("MAIN MENU > SEARCH & UPDATE > UPDATED");
        printf("\n");
        printSuccess("Grade updated and saved.");
        displayStudentGradeCard(sIdx);
    } else if (action == 2) {
        printSectionTitle("UPDATE STUDENT DETAILS");
        readLine("  Student Full Name : ", newName, MAX_NAME_LEN);
        readValidatedStudentNumber("  Student Number    : ", newNum, sIdx);
        readValidatedEmail("  Student Email     : ", newEmail);
        readLine("  Course            : ", newCourse, MAX_COURSE_LEN);
        readLine("  Block / Section   : ", newBlock, MAX_BLOCK_LEN);

        strcpy(studentNames[sIdx], newName);
        strcpy(studentNumbers[sIdx], newNum);
        strcpy(studentEmails[sIdx], newEmail);
        strcpy(studentCourses[sIdx], newCourse);
        strcpy(studentBlocks[sIdx], newBlock);

        saveDatabase();
        clearScreen();
        printHeader("MAIN MENU > SEARCH & UPDATE > UPDATED");
        printf("\n");
        printSuccess("Student details updated and saved.");
        displayStudentGradeCard(sIdx);
    }

    pauseScreen();
}

void displayClassSummary(void) {
    int s, j, idx, tableWidth;
    int completeCount, passedCount = 0, failedCount = 0, incCount = 0;
    int studentsWithFinal = 0;
    float p, m, f, subjFinal, studentSum, studentAvg, classAvg;
    float classTotal = 0.0f, highestAvg = -1.0f, lowestAvg = 101.0f;
    char highestName[MAX_NAME_LEN] = "N/A";
    char lowestName[MAX_NAME_LEN]  = "N/A";
    char valBuf[90];

    clearScreen();
    printHeader("MAIN MENU > CLASS GRADE MATRIX & SUMMARY");

    if (subjectCount < MIN_SUBJECTS || studentCount == 0) {
        printf("\n");
        printWarning("No class data available yet.");
        pauseScreen();
        return;
    }

    tableWidth = 34 + (subjectCount * 7);

    printf("\n");
    setColor(COL_CYAN);
    printRule(tableWidth, '+', '=');

    printf("  |");
    setColor(COL_YELLOW);
    printf(" %-13s %-4s|", "STUDENT NAME", "BLK");
    for (j = 0; j < subjectCount; j++) {
        printf("  S%-2d  ", j + 1);
    }
    printf("|  AVG  EV  ");
    setColor(COL_CYAN);
    printf("|\n");
    printRule(tableWidth, '+', '-');
    resetColor();

    for (s = 0; s < studentCount; s++) {
        setColor(COL_CYAN);  printf("  |");
        setColor(COL_WHITE); printf(" %-13.13s ", studentNames[s]);
        setColor(COL_GRAY);  printf("%-4.4s|", studentBlocks[s]);
        resetColor();

        studentSum = 0.0f;
        completeCount = 0;

        for (j = 0; j < subjectCount; j++) {
            idx = gradeIdx(s, j);
            p = prelimGrades[idx];
            m = midtermGrades[idx];
            f = finalsGrades[idx];

            if (subjectCategory[j] == CAT_MAJOR && p >= 0.0f && m >= 0.0f && f >= 0.0f) {
                subjFinal = computeMajorFinal(p, m, f);
                setColor(subjFinal >= PASSING_GRADE ? COL_WHITE : COL_RED);
                printf("%6.2f ", subjFinal);
                studentSum += subjFinal;
                completeCount++;
            } else if (subjectCategory[j] == CAT_MINOR && m >= 0.0f && f >= 0.0f) {
                subjFinal = computeMinorFinal(m, f);
                setColor(subjFinal >= PASSING_GRADE ? COL_WHITE : COL_RED);
                printf("%6.2f ", subjFinal);
                studentSum += subjFinal;
                completeCount++;
            } else {
                setColor(COL_YELLOW);
                printf("  INC  ");
            }
            resetColor();
        }

        setColor(COL_GRAY); printf("|");

        if (completeCount == subjectCount) {
            studentAvg = studentSum / (float)subjectCount;
            setColor(COL_WHITE); printf("%6.2f ", studentAvg);
            setColor(studentAvg >= PASSING_GRADE ? COL_GREEN : COL_RED);
            printf("%-3s ", getLetterGrade(studentAvg));

            classTotal += studentAvg;
            studentsWithFinal++;

            if (studentAvg >= PASSING_GRADE) {
                passedCount++;
            } else {
                failedCount++;
            }

            if (studentAvg > highestAvg) {
                highestAvg = studentAvg;
                strcpy(highestName, studentNames[s]);
            }
            if (studentAvg < lowestAvg) {
                lowestAvg = studentAvg;
                strcpy(lowestName, studentNames[s]);
            }
        } else {
            setColor(COL_GRAY);   printf("  ---  ");
            setColor(COL_YELLOW); printf("INC ");
            incCount++;
        }

        setColor(COL_CYAN); printf("|\n");
        resetColor();
    }

    setColor(COL_CYAN);
    printRule(tableWidth, '+', '=');
    resetColor();

    printSectionTitle("SUBJECT LEGEND");
    for (j = 0; j < subjectCount; j++) {
        setColor(COL_CYAN);
        printf("    S%d ", j + 1);
        setColor(COL_GRAY);
        printf("= ");
        setColor(COL_WHITE);
        printf("%-40.40s ", subjectNames[j]);
        setColor(subjectCategory[j] == CAT_MAJOR ? COL_YELLOW : COL_GREEN);
        printf("[%s]\n", getCategoryLabel(subjectCategory[j]));
        resetColor();
    }

    printf("\n");
    setColor(COL_CYAN);
    printRule(BOX_WIDTH, '+', '=');
    printf("  | ");
    setColor(COL_WHITE);
    printf("%-70s", "CLASS PERFORMANCE SUMMARY");
    setColor(COL_CYAN);
    printf(" |\n");
    printRule(BOX_WIDTH, '+', '-');

    printf("  |  ");
    setColor(COL_GRAY);   printf("Total: ");
    setColor(COL_WHITE);  printf("%-7d", studentCount);
    setColor(COL_GRAY);   printf(" |  Passed: ");
    setColor(COL_GREEN);  printf("%-6d", passedCount);
    setColor(COL_GRAY);   printf(" |  Failed: ");
    setColor(COL_RED);    printf("%-6d", failedCount);
    setColor(COL_GRAY);   printf(" |  INC: ");
    setColor(COL_YELLOW); printf("%-9d", incCount);
    setColor(COL_CYAN);   printf("  |\n");
    resetColor();

    if (studentsWithFinal > 0) {
        classAvg = classTotal / (float)studentsWithFinal;
        setColor(COL_CYAN);
        printRule(BOX_WIDTH, '+', '-');
        resetColor();

        sprintf(valBuf, "%.2f  %s", classAvg, getLetterGrade(classAvg));
        printBoxKV("Class Average  : ", valBuf, (classAvg >= PASSING_GRADE) ? COL_GREEN : COL_RED);

        sprintf(valBuf, "%.2f  -  %s", highestAvg, highestName);
        printBoxKV("Highest Avg    : ", valBuf, COL_GREEN);

        sprintf(valBuf, "%.2f  -  %s", lowestAvg, lowestName);
        printBoxKV("Lowest Avg     : ", valBuf, COL_YELLOW);
    }

    setColor(COL_CYAN);
    printRule(BOX_WIDTH, '+', '=');
    resetColor();

    exportClassReport();
    printf("\n");
    printSuccess("Printable report updated at SGM_Data/reports/class_summary_report.txt");
    pauseScreen();
}

void ensureDirectoryTree(void) {
    MAKE_DIR(DIR_ROOT);
    MAKE_DIR(DIR_CONFIG);
    MAKE_DIR(DIR_STUDENTS);
    MAKE_DIR(DIR_RECORDS);
    MAKE_DIR(DIR_REPORTS);
    MAKE_DIR(DIR_BACKUPS);
}

void backupFile(const char srcPath[], const char dstPath[]) {
    FILE *src = fopen(srcPath, "r");
    FILE *dst;
    char buf[256];

    if (src == NULL) {
        return;
    }
    dst = fopen(dstPath, "w");
    if (dst == NULL) {
        fclose(src);
        return;
    }

    while (fgets(buf, sizeof(buf), src) != NULL) {
        fputs(buf, dst);
    }

    fclose(src);
    fclose(dst);
}

void exportClassReport(void) {
    FILE *fp;
    int s, j, idx, completeCount;
    int passedCount = 0, failedCount = 0, incCount = 0, studentsWithFinal = 0;
    float p, m, f, subjFinal, studentSum, studentAvg;
    float classTotal = 0.0f;

    ensureDirectoryTree();
    fp = fopen(FILE_REPORT, "w");
    if (fp == NULL) {
        return;
    }

    fprintf(fp, "========================================================================\n");
    fprintf(fp, "       STUDENT GRADE MANAGEMENT SYSTEM (SGM) - CLASS REPORT\n");
    fprintf(fp, "========================================================================\n\n");

    fprintf(fp, "HANDLED SUBJECTS (%d):\n", subjectCount);
    for (j = 0; j < subjectCount; j++) {
        fprintf(fp, "  S%d = %-40s [%s]\n",
                j + 1, subjectNames[j], getCategoryLabel(subjectCategory[j]));
    }

    fprintf(fp, "\nSTUDENT FINAL GRADES:\n");
    fprintf(fp, "------------------------------------------------------------------------\n");
    fprintf(fp, "%-9s %-20s %-8s %-6s | ", "STU NO", "STUDENT NAME", "COURSE", "BLOCK");
    for (j = 0; j < subjectCount; j++) {
        fprintf(fp, "  S%-2d  ", j + 1);
    }
    fprintf(fp, "|  AVG   EVAL\n");
    fprintf(fp, "------------------------------------------------------------------------\n");

    for (s = 0; s < studentCount; s++) {
        fprintf(fp, "%-9.9s %-20.20s %-8.8s %-6.6s | ",
                studentNumbers[s], studentNames[s], studentCourses[s], studentBlocks[s]);
        studentSum = 0.0f;
        completeCount = 0;

        for (j = 0; j < subjectCount; j++) {
            idx = gradeIdx(s, j);
            p = prelimGrades[idx];
            m = midtermGrades[idx];
            f = finalsGrades[idx];

            if (subjectCategory[j] == CAT_MAJOR && p >= 0.0f && m >= 0.0f && f >= 0.0f) {
                subjFinal = computeMajorFinal(p, m, f);
                fprintf(fp, "%6.2f ", subjFinal);
                studentSum += subjFinal;
                completeCount++;
            } else if (subjectCategory[j] == CAT_MINOR && m >= 0.0f && f >= 0.0f) {
                subjFinal = computeMinorFinal(m, f);
                fprintf(fp, "%6.2f ", subjFinal);
                studentSum += subjFinal;
                completeCount++;
            } else {
                fprintf(fp, "  INC  ");
            }
        }

        if (completeCount == subjectCount && subjectCount > 0) {
            studentAvg = studentSum / (float)subjectCount;
            fprintf(fp, "| %6.2f %s\n", studentAvg, getLetterGrade(studentAvg));
            classTotal += studentAvg;
            studentsWithFinal++;
            if (studentAvg >= PASSING_GRADE) passedCount++;
            else failedCount++;
        } else {
            fprintf(fp, "|   ---  INC\n");
            incCount++;
        }
    }

    fprintf(fp, "------------------------------------------------------------------------\n");
    fprintf(fp, "SUMMARY: Total=%d | Passed=%d | Failed=%d | INC=%d",
            studentCount, passedCount, failedCount, incCount);
    if (studentsWithFinal > 0) {
        fprintf(fp, " | Class Avg=%.2f %s",
                classTotal / (float)studentsWithFinal,
                getLetterGrade(classTotal / (float)studentsWithFinal));
    }
    fprintf(fp, "\n========================================================================\n");

    fclose(fp);
}

void loadDatabase(void) {
    FILE *fp;
    FILE *sfp;
    char line[384];
    char recPath[MAX_PATH_LEN];
    int i, recNo, sNum, idx;
    float p, m, f;

    ensureDirectoryTree();
    subjectCount = 0;
    studentCount = 0;
    initGradeArrays();

    fp = fopen(FILE_SUBJECTS, "r");
    if (fp != NULL) {
        i = 0;
        while (fgets(line, sizeof(line), fp) != NULL) {
            line[strcspn(line, "\r\n")] = '\0';
            if (line[0] == '\0') {
                continue;
            }
            if (strncmp(line, "COUNT|", 6) == 0) {
                sscanf(line + 6, "%d", &subjectCount);
                if (subjectCount > MAX_SUBJECTS) subjectCount = MAX_SUBJECTS;
                if (subjectCount < 0) subjectCount = 0;
            } else if (i < subjectCount) {
                if (sscanf(line, "%d|%*[^|]|%49[^\n]", &subjectCategory[i], subjectNames[i]) == 2) {
                    i++;
                }
            }
        }
        subjectCount = i;
        fclose(fp);
    }

    fp = fopen(FILE_STUDENTS, "r");
    if (fp != NULL) {
        i = 0;
        while (fgets(line, sizeof(line), fp) != NULL) {
            line[strcspn(line, "\r\n")] = '\0';
            if (line[0] == '\0') {
                continue;
            }
            if (strncmp(line, "COUNT|", 6) == 0) {
                sscanf(line + 6, "%d", &studentCount);
                if (studentCount > MAX_STUDENTS) studentCount = MAX_STUDENTS;
                if (studentCount < 0) studentCount = 0;
            } else if (i < studentCount) {
                if (sscanf(line, "%d|%15[^|]|%59[^|]|%79[^|]|%19[^|]|%14[^|]|%159[^\n]",
                           &recNo, studentNumbers[i], studentNames[i], studentEmails[i],
                           studentCourses[i], studentBlocks[i], recPath) == 7) {
                    sfp = fopen(recPath, "r");
                    if (sfp != NULL) {
                        while (fgets(line, sizeof(line), sfp) != NULL) {
                            line[strcspn(line, "\r\n")] = '\0';
                            if (line[0] == '\0' ||
                                strncmp(line, "STUDENT_NO|", 11) == 0 ||
                                strncmp(line, "NAME|", 5) == 0 ||
                                strncmp(line, "EMAIL|", 6) == 0 ||
                                strncmp(line, "COURSE|", 7) == 0 ||
                                strncmp(line, "BLOCK|", 6) == 0) {
                                continue;
                            }
                            if (sscanf(line, "%d|%f|%f|%f|", &sNum, &p, &m, &f) == 4) {
                                if (sNum >= 1 && sNum <= subjectCount) {
                                    idx = gradeIdx(i, sNum - 1);
                                    prelimGrades[idx]  = p;
                                    midtermGrades[idx] = m;
                                    finalsGrades[idx]  = f;
                                }
                            }
                        }
                        fclose(sfp);
                    }
                    i++;
                }
            }
        }
        studentCount = i;
        fclose(fp);
    }
}

void saveDatabase(void) {
    FILE *fp;
    FILE *sfp;
    char recPath[MAX_PATH_LEN];
    int i, j, idx;

    ensureDirectoryTree();

    backupFile(FILE_SUBJECTS, FILE_BK_SUBJECTS);
    backupFile(FILE_STUDENTS, FILE_BK_STUDENTS);

    fp = fopen(FILE_SUBJECTS, "w");
    if (fp == NULL) {
        printError("Could not write to SGM_Data/config/subjects.txt.");
        return;
    }
    fprintf(fp, "COUNT|%d\n", subjectCount);
    for (i = 0; i < subjectCount; i++) {
        fprintf(fp, "%d|%s|%s\n",
                subjectCategory[i], getCategoryLabel(subjectCategory[i]), subjectNames[i]);
    }
    fclose(fp);

    fp = fopen(FILE_STUDENTS, "w");
    if (fp == NULL) {
        printError("Could not write to SGM_Data/students/students.txt.");
        return;
    }
    fprintf(fp, "COUNT|%d\n", studentCount);

    for (i = 0; i < studentCount; i++) {
        sprintf(recPath, "%s/student_%03d.txt", DIR_RECORDS, i + 1);
        fprintf(fp, "%d|%s|%s|%s|%s|%s|%s\n",
                i + 1, studentNumbers[i], studentNames[i], studentEmails[i],
                studentCourses[i], studentBlocks[i], recPath);

        sfp = fopen(recPath, "w");
        if (sfp != NULL) {
            fprintf(sfp, "STUDENT_NO|%s\n", studentNumbers[i]);
            fprintf(sfp, "NAME|%s\n", studentNames[i]);
            fprintf(sfp, "EMAIL|%s\n", studentEmails[i]);
            fprintf(sfp, "COURSE|%s\n", studentCourses[i]);
            fprintf(sfp, "BLOCK|%s\n", studentBlocks[i]);
            for (j = 0; j < subjectCount; j++) {
                idx = gradeIdx(i, j);
                fprintf(sfp, "%d|%.2f|%.2f|%.2f|%s|%s\n",
                        j + 1,
                        prelimGrades[idx],
                        midtermGrades[idx],
                        finalsGrades[idx],
                        getCategoryLabel(subjectCategory[j]),
                        subjectNames[j]);
            }
            fclose(sfp);
        }
    }
    fclose(fp);

    exportClassReport();
}
