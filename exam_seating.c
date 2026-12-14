#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_HALLS 5
#define MAX_R 10
#define MAX_C 10
#define MAX_STUDENTS 100
#define MAX_LINE 256
#define MAX_ROLL 2000000000

/* Set to 1 to also prohibit matching diagonal neighbors. */
#define CHECK_DIAGONAL 0

typedef struct {
    int roll;
    char branch[10];
    int placed;
} Student;

typedef struct {
    int roll;
    char branch[10];
    int occupied;
} Seat;

typedef struct {
    char name[20];
    int rows;
    int cols;
    Seat seats[MAX_R][MAX_C];
    int filled;
} Hall;

static int readLine(const char *prompt, char *buffer, size_t bufferSize);
static int readInt(const char *prompt, int minimum, int maximum, int *value);
static int readText(const char *prompt, char *destination, size_t maxLength);
static int inputHalls(Hall halls[], int *hallCount);
static int inputStudents(Student students[], int *studentCount);
static int tryAllocate(Hall halls[], Student students[],
                       int studentCount, int seatHall[],
                       int seatRow[], int seatCol[], int depth);
static int countIndependentUpperBound(Hall halls[], int hallCount,
                                      int studentCount);
static int allocateSeats(Hall halls[], int hallCount, Student students[],
                         int studentCount);
int isSafe(Hall *hall, int row, int col, const char *branch);
static void printHall(const Hall *hall);
static void printAllHalls(const Hall halls[], int hallCount);
static void searchRoll(const Hall halls[], int hallCount, int roll);

int main(void)
{
    Hall halls[MAX_HALLS];
    Student students[MAX_STUDENTS];
    int hallCount = 0;
    int studentCount = 0;
    int haveData = 0;
    int haveArrangement = 0;
    int choice;

    memset(halls, 0, sizeof(halls));
    memset(students, 0, sizeof(students));

    for (;;) {
        printf("\n=== Exam Seating Arrangement System ===\n");
        printf("1. Enter data\n");
        printf("2. Generate seating\n");
        printf("3. Print seating chart\n");
        printf("4. Search roll number\n");
        printf("5. Exit\n");

        if (!readInt("Choose an option: ", 1, 5, &choice)) {
            break;
        }

        switch (choice) {
        case 1:
            haveData = 0;
            haveArrangement = 0;
            if (!inputHalls(halls, &hallCount)) {
                return 0;
            }
            if (!inputStudents(students, &studentCount)) {
                return 0;
            }
            haveData = 1;
            printf("Data entered: %d hall(s), %d student(s).\n",
                   hallCount, studentCount);
            break;
        case 2:
            if (!haveData) {
                printf("Enter hall and student data first.\n");
                break;
            }
            haveArrangement = allocateSeats(halls, hallCount, students,
                                            studentCount);
            break;
        case 3:
            if (!haveData) {
                printf("Enter hall and student data first.\n");
                break;
            }
            printAllHalls(halls, hallCount);
            break;
        case 4:
            if (!haveData || !haveArrangement) {
                printf("Generate a seating arrangement before searching.\n");
                break;
            }
            if (!readInt("Enter roll number to search: ", 1, MAX_ROLL,
                         &choice)) {
                return 0;
            }
            searchRoll(halls, hallCount, choice);
            break;
        case 5:
            printf("Goodbye.\n");
            return 0;
        }
    }

    return 0;
}

/*
 * Reads a complete line and drains overlong input so it cannot affect the
 * next prompt. Returns 0 only when the input stream has ended.
 */
static int readLine(const char *prompt, char *buffer, size_t bufferSize)
{
    for (;;) {
        char *newline;

        printf("%s", prompt);
        if (fgets(buffer, (int)bufferSize, stdin) == NULL) {
            return 0;
        }

        newline = strchr(buffer, '\n');
        if (newline != NULL) {
            *newline = '\0';
            if (newline > buffer && newline[-1] == '\r') {
                newline[-1] = '\0';
            }
            return 1;
        }

        if (!feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
                /* Discard the remainder of this overlong line. */
            }
            printf("Input line is too long. Try again.\n");
            continue;
        }

        return 1;
    }
}

static int isSpaceCharacter(char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' ||
           ch == '\v' || ch == '\f';
}

static int readInt(const char *prompt, int minimum, int maximum, int *value)
{
    char line[MAX_LINE];

    for (;;) {
        char *start;
        char *end;
        long parsed;

        if (!readLine(prompt, line, sizeof(line))) {
            return 0;
        }

        start = line;
        while (isSpaceCharacter(*start)) {
            start++;
        }

        parsed = strtol(start, &end, 10);
        while (isSpaceCharacter(*end)) {
            end++;
        }

        if (start == end || *end != '\0' ||
            parsed < minimum || parsed > maximum) {
            printf("Enter a whole number from %d to %d.\n", minimum, maximum);
            continue;
        }

        *value = (int)parsed;
        return 1;
    }
}

static int readText(const char *prompt, char *destination, size_t maxLength)
{
    char line[MAX_LINE];

    for (;;) {
        size_t length;

        if (!readLine(prompt, line, sizeof(line))) {
            return 0;
        }

        length = strlen(line);
        if (length == 0 || length > maxLength) {
            printf("Enter 1 to %u characters.\n", (unsigned int)maxLength);
            continue;
        }

        strcpy(destination, line);
        return 1;
    }
}

static int inputHalls(Hall halls[], int *hallCount)
{
    int i;

    memset(halls, 0, sizeof(Hall) * MAX_HALLS);
    if (!readInt("Number of halls (1-5): ", 1, MAX_HALLS, hallCount)) {
        return 0;
    }

    for (i = 0; i < *hallCount; i++) {
        printf("\nHall %d\n", i + 1);
        if (!readText("Hall name/ID (up to 19 characters): ",
                      halls[i].name, sizeof(halls[i].name) - 1) ||
            !readInt("Number of rows (1-10): ", 1, MAX_R, &halls[i].rows) ||
            !readInt("Number of columns (1-10): ", 1, MAX_C,
                     &halls[i].cols)) {
            return 0;
        }
    }

    return 1;
}

static int inputStudents(Student students[], int *studentCount)
{
    int i;

    memset(students, 0, sizeof(Student) * MAX_STUDENTS);
    if (!readInt("Number of students (1-100): ", 1, MAX_STUDENTS,
                 studentCount)) {
        return 0;
    }

    for (i = 0; i < *studentCount; i++) {
        int j;
        int duplicate;

        printf("\nStudent %d\n", i + 1);
        for (;;) {
            if (!readInt("Roll number: ", 1, MAX_ROLL,
                         &students[i].roll)) {
                return 0;
            }

            duplicate = 0;
            for (j = 0; j < i; j++) {
                if (students[j].roll == students[i].roll) {
                    duplicate = 1;
                    break;
                }
            }

            if (!duplicate) {
                break;
            }
            printf("That roll number is already in use; enter another.\n");
        }

        if (!readText("Branch (up to 9 characters): ",
                      students[i].branch, sizeof(students[i].branch) - 1)) {
            return 0;
        }
    }

    return 1;
}

int isSafe(Hall *hall, int row, int col, const char *branch)
{
    int neighborRow;
    int neighborCol;

    for (neighborRow = row - 1; neighborRow <= row + 1; neighborRow++) {
        for (neighborCol = col - 1; neighborCol <= col + 1; neighborCol++) {
            Seat *neighbor;

            if (neighborRow == row && neighborCol == col) {
                continue;
            }
            if (neighborRow < 0 || neighborRow >= hall->rows ||
                neighborCol < 0 || neighborCol >= hall->cols) {
                continue;
            }
#if !CHECK_DIAGONAL
            if (neighborRow != row && neighborCol != col) {
                continue;
            }
#endif

            neighbor = &hall->seats[neighborRow][neighborCol];
            if (neighbor->occupied &&
                strcmp(neighbor->branch, branch) == 0) {
                return 0;
            }
        }
    }

    return 1;
}

static int tryAllocate(Hall halls[], Student students[],
                       int studentCount, int seatHall[],
                       int seatRow[], int seatCol[], int depth)
{
    int branchRepresentatives[MAX_STUDENTS];
    int branchCounts[MAX_STUDENTS];
    int branchTotal = 0;
    int i;

    if (depth == studentCount) {
        return 1;
    }

    for (i = 0; i < studentCount; i++) {
        int branchIndex;

        if (students[i].placed) {
            continue;
        }

        for (branchIndex = 0; branchIndex < branchTotal; branchIndex++) {
            if (strcmp(students[i].branch,
                       students[branchRepresentatives[branchIndex]].branch) == 0) {
                branchCounts[branchIndex]++;
                break;
            }
        }
        if (branchIndex == branchTotal) {
            branchRepresentatives[branchTotal] = i;
            branchCounts[branchTotal] = 1;
            branchTotal++;
        }
    }

    /* Try the most numerous remaining branch first; ties retain input order. */
    for (i = 1; i < branchTotal; i++) {
        int representative = branchRepresentatives[i];
        int count = branchCounts[i];
        int j = i;

        while (j > 0 && branchCounts[j - 1] < count) {
            branchRepresentatives[j] = branchRepresentatives[j - 1];
            branchCounts[j] = branchCounts[j - 1];
            j--;
        }
        branchRepresentatives[j] = representative;
        branchCounts[j] = count;
    }

    for (i = 0; i < branchTotal; i++) {
        int studentIndex;
        const char *branch = students[branchRepresentatives[i]].branch;
        Hall *hall = &halls[seatHall[depth]];
        Seat *seat = &hall->seats[seatRow[depth]][seatCol[depth]];

        if (!isSafe(hall, seatRow[depth], seatCol[depth], branch)) {
            continue;
        }

        for (studentIndex = 0; studentIndex < studentCount; studentIndex++) {
            if (!students[studentIndex].placed &&
                strcmp(students[studentIndex].branch, branch) == 0) {
                break;
            }
        }
        if (studentIndex == studentCount) {
            continue;
        }

        students[studentIndex].placed = 1;
        seat->roll = students[studentIndex].roll;
        strcpy(seat->branch, students[studentIndex].branch);
        seat->occupied = 1;
        hall->filled++;

        if (tryAllocate(halls, students, studentCount,
                        seatHall, seatRow, seatCol, depth + 1)) {
            return 1;
        }

        students[studentIndex].placed = 0;
        memset(seat, 0, sizeof(*seat));
        hall->filled--;
    }

    return 0;
}

/*
 * Returns a safe upper bound on how many of the first studentCount seats
 * could hold one branch. Disjoint adjacent pairs provide the bound.
 */
static int countIndependentUpperBound(Hall halls[], int hallCount,
                                      int studentCount)
{
    int remaining = studentCount;
    int totalBound = 0;
    int hallIndex;

    for (hallIndex = 0; hallIndex < hallCount && remaining > 0; hallIndex++) {
        int rowLengths[MAX_R] = {0};
        int hallCapacity = halls[hallIndex].rows * halls[hallIndex].cols;
        int active = remaining < hallCapacity ? remaining : hallCapacity;
        int horizontalPairs = 0;
        int verticalPairs = 0;
        int row;
        int bound;

        for (row = 0; row < halls[hallIndex].rows; row++) {
            int cellsInRow = active - row * halls[hallIndex].cols;
            if (cellsInRow < 0) {
                cellsInRow = 0;
            }
            if (cellsInRow > halls[hallIndex].cols) {
                cellsInRow = halls[hallIndex].cols;
            }
            rowLengths[row] = cellsInRow;
            horizontalPairs += cellsInRow / 2;
        }

        for (row = 0; row + 1 < halls[hallIndex].rows; row += 2) {
            int sharedColumns = rowLengths[row] < rowLengths[row + 1]
                                    ? rowLengths[row]
                                    : rowLengths[row + 1];
            verticalPairs += sharedColumns;
        }

        bound = active - horizontalPairs;
        if (active - verticalPairs < bound) {
            bound = active - verticalPairs;
        }
        totalBound += bound;
        remaining -= active;
    }

    return totalBound;
}

static int allocateSeats(Hall halls[], int hallCount, Student students[],
                         int studentCount)
{
    int seatHall[MAX_STUDENTS];
    int seatRow[MAX_STUDENTS];
    int seatCol[MAX_STUDENTS];
    int totalSeats = 0;
    int position = 0;
    int independentUpperBound;
    int hallIndex;
    int i;

    for (hallIndex = 0; hallIndex < hallCount; hallIndex++) {
        memset(halls[hallIndex].seats, 0, sizeof(halls[hallIndex].seats));
        halls[hallIndex].filled = 0;
        totalSeats += halls[hallIndex].rows * halls[hallIndex].cols;
    }
    for (i = 0; i < studentCount; i++) {
        students[i].placed = 0;
    }

    if (totalSeats < studentCount) {
        printf("Not enough seats: %d seat(s) for %d student(s).\n",
               totalSeats, studentCount);
        return 0;
    }

    independentUpperBound = countIndependentUpperBound(
        halls, hallCount, studentCount);
    for (i = 0; i < studentCount; i++) {
        int firstOfBranch = 1;
        int branchCount = 0;
        int j;

        for (j = 0; j < i; j++) {
            if (strcmp(students[j].branch, students[i].branch) == 0) {
                firstOfBranch = 0;
                break;
            }
        }
        if (!firstOfBranch) {
            continue;
        }

        for (j = i; j < studentCount; j++) {
            if (strcmp(students[j].branch, students[i].branch) == 0) {
                branchCount++;
            }
        }

        if (branchCount > independentUpperBound) {
            printf("Warning: branch %s has %d student(s), but at most %d "
                   "of the first %d seat(s) can be used by that branch "
                   "without adjacency.\n",
                   students[i].branch, branchCount, independentUpperBound,
                   studentCount);
            printf("No valid arrangement is possible; no students were placed.\n");
            return 0;
        }
    }

    for (hallIndex = 0; hallIndex < hallCount && position < studentCount;
         hallIndex++) {
        int row;
        for (row = 0; row < halls[hallIndex].rows &&
                      position < studentCount; row++) {
            int col;
            for (col = 0; col < halls[hallIndex].cols &&
                          position < studentCount; col++) {
                seatHall[position] = hallIndex;
                seatRow[position] = row;
                seatCol[position] = col;
                position++;
            }
        }
    }

    if (!tryAllocate(halls, students, studentCount,
                     seatHall, seatRow, seatCol, 0)) {
        for (hallIndex = 0; hallIndex < hallCount; hallIndex++) {
            memset(halls[hallIndex].seats, 0, sizeof(halls[hallIndex].seats));
            halls[hallIndex].filled = 0;
        }
        for (i = 0; i < studentCount; i++) {
            students[i].placed = 0;
        }
        printf("No valid arrangement exists; no students were placed.\n");
        return 0;
    }

    printf("Seating generated successfully for %d student(s).\n",
           studentCount);
    return 1;
}

static void printHall(const Hall *hall)
{
    int columnWidth = 2;
    int rowWidth = 3;
    int row;
    int col;
    char text[64];

    for (row = 0; row < hall->rows; row++) {
        for (col = 0; col < hall->cols; col++) {
            int length;
            if (hall->seats[row][col].occupied) {
                snprintf(text, sizeof(text), "%d(%s)",
                         hall->seats[row][col].roll,
                         hall->seats[row][col].branch);
            } else {
                strcpy(text, "--");
            }
            length = (int)strlen(text);
            if (length > columnWidth) {
                columnWidth = length;
            }
        }
    }

    snprintf(text, sizeof(text), "%d", hall->rows);
    if ((int)strlen(text) > rowWidth) {
        rowWidth = (int)strlen(text);
    }

    printf("\nHall: %s (%d x %d), filled %d seat(s)\n",
           hall->name, hall->rows, hall->cols, hall->filled);
    printf("%*s |", rowWidth, "Row");
    for (col = 0; col < hall->cols; col++) {
        snprintf(text, sizeof(text), "C%d", col + 1);
        printf(" %*s |", columnWidth, text);
    }
    putchar('\n');

    for (col = 0; col < rowWidth; col++) {
        putchar('-');
    }
    printf("-+");
    for (col = 0; col < hall->cols; col++) {
        int dash;
        for (dash = 0; dash < columnWidth + 2; dash++) {
            putchar('-');
        }
        putchar('+');
    }
    putchar('\n');

    for (row = 0; row < hall->rows; row++) {
        printf("%*d |", rowWidth, row + 1);
        for (col = 0; col < hall->cols; col++) {
            if (hall->seats[row][col].occupied) {
                snprintf(text, sizeof(text), "%d(%s)",
                         hall->seats[row][col].roll,
                         hall->seats[row][col].branch);
            } else {
                strcpy(text, "--");
            }
            printf(" %*s |", columnWidth, text);
        }
        putchar('\n');
    }
}

static void printAllHalls(const Hall halls[], int hallCount)
{
    int i;

    for (i = 0; i < hallCount; i++) {
        printHall(&halls[i]);
    }
}

static void searchRoll(const Hall halls[], int hallCount, int roll)
{
    int hallIndex;

    for (hallIndex = 0; hallIndex < hallCount; hallIndex++) {
        int row;
        for (row = 0; row < halls[hallIndex].rows; row++) {
            int col;
            for (col = 0; col < halls[hallIndex].cols; col++) {
                const Seat *seat = &halls[hallIndex].seats[row][col];
                if (seat->occupied && seat->roll == roll) {
                    printf("Roll number %d is in hall %s, row %d, column %d.\n",
                           roll, halls[hallIndex].name, row + 1, col + 1);
                    return;
                }
            }
        }
    }

    printf("Roll number not found.\n");
}
