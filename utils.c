/*
 * utils.c - input helpers, password hashing, validation, printing
 */

#include "hospital.h"

/* ============================================================
 *  2. SMALL HELPERS + INPUT FUNCTIONS
 * ============================================================ */

void safeCopy(char *dest, const char *src, size_t size) {
    snprintf(dest, size, "%s", src);
}

void removeNewline(char *s) {
    int len = (int)strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

void trim(char *s) {
    int start = 0, end = (int)strlen(s) - 1;
    while (s[start] && isspace((unsigned char)s[start])) start++;
    while (end >= start && isspace((unsigned char)s[end])) end--;
    memmove(s, s + start, end - start + 1);
    s[end - start + 1] = '\0';
}

void toLowerStr(char *s) {
    int i;
    for (i = 0; s[i]; i++) s[i] = (char)tolower((unsigned char)s[i]);
}

/* case-insensitive "does text contain word?" */
int containsIgnoreCase(const char *text, const char *word) {
    char a[400], b[400];
    safeCopy(a, text, sizeof a);
    safeCopy(b, word, sizeof b);
    toLowerStr(a);
    toLowerStr(b);
    return strstr(a, b) != NULL;
}

void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void printHeader(const char *title) {
    clearScreen();
    printf("==================================================\n");
    printf("          HOSPITAL MANAGEMENT SYSTEM\n");
    printf("==================================================\n");
    printf("  %s\n", title);
    printf("--------------------------------------------------\n");
}

void pauseScreen(void) {
    char tmp[LINE_SIZE];
    printf("\nPress Enter to continue...");
    if (fgets(tmp, sizeof tmp, stdin) == NULL) exit(0);
}

/* Reads one line. Commas are replaced by spaces so they can
   never break the CSV file. */
void readLine(const char *prompt, char *buf, int size) {
    int i;
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        printf("\nInput ended. Closing program.\n");
        exit(0);
    }
    if (strchr(buf, '\n') == NULL) {          /* line was too long: throw the rest away */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
    removeNewline(buf);
    for (i = 0; buf[i]; i++) {
        if (buf[i] == ',') buf[i] = ' ';
    }
    trim(buf);
}

/* keeps asking until the user types something */
void readRequired(const char *prompt, char *buf, int size) {
    while (1) {
        readLine(prompt, buf, size);
        if (buf[0] != '\0') return;
        printf("  This field cannot be empty.\n");
    }
}

int readInt(const char *prompt, int min, int max) {
    char buf[40], *end;
    long v;
    while (1) {
        readLine(prompt, buf, sizeof buf);
        if (buf[0] == '\0') { printf("  Please enter a number.\n"); continue; }
        v = strtol(buf, &end, 10);
        if (*end != '\0') { printf("  Invalid number. Try again.\n"); continue; }
        if (v < min || v > max) {
            printf("  Enter a number between %d and %d.\n", min, max);
            continue;
        }
        return (int)v;
    }
}

/* reads a money amount like 1500 or 1500.50 */
double readMoney(const char *prompt, double max) {
    char buf[40];
    int i, dots, ok;
    double v;
    while (1) {
        readLine(prompt, buf, sizeof buf);
        ok = (buf[0] != '\0');
        dots = 0;
        for (i = 0; buf[i]; i++) {
            if (buf[i] == '.') dots++;
            else if (!isdigit((unsigned char)buf[i])) ok = 0;
        }
        if (dots > 1) ok = 0;
        if (!ok) { printf("  Enter a valid amount (example: 1500 or 1500.50).\n"); continue; }
        v = atof(buf);
        if (v <= 0 || v > max) { printf("  Amount must be more than 0 and not more than %.2f\n", max); continue; }
        return v;
    }
}

/* Password typing: shows * instead of letters */
#ifdef _WIN32
void readPassword(const char *prompt, char *buf, int size) {
    int i = 0, ch;
    printf("%s", prompt);
    while (1) {
        ch = getch();
        if (ch == '\r' || ch == '\n') break;
        if (ch == 0 || ch == 224) { getch(); continue; }   /* arrow keys */
        if (ch == 8) {                                      /* backspace */
            if (i > 0) { i--; printf("\b \b"); }
        } else if (ch >= 32 && ch <= 126 && i < size - 1) {
            buf[i++] = (char)ch;
            printf("*");
        }
    }
    buf[i] = '\0';
    printf("\n");
}
#else
void readPassword(const char *prompt, char *buf, int size) {
    struct termios oldt, newt;
    int i = 0, ch;
    printf("%s", prompt);
    fflush(stdout);
    if (tcgetattr(STDIN_FILENO, &oldt) != 0) {   /* not a real terminal: normal input */
        if (fgets(buf, size, stdin) == NULL) exit(0);
        removeNewline(buf);
        return;
    }
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    while ((ch = getchar()) != EOF && ch != '\n' && ch != '\r') {
        if (ch == 127 || ch == 8) {
            if (i > 0) { i--; printf("\b \b"); fflush(stdout); }
        } else if (ch >= 32 && ch <= 126 && i < size - 1) {
            buf[i++] = (char)ch;
            printf("*");
            fflush(stdout);
        }
    }
    buf[i] = '\0';
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    printf("\n");
}
#endif


/* ============================================================
 *  3. PASSWORD HASHING (one-way "encryption")
 *  We never save the real password. We save a 16-character
 *  code made from salt + password. Same input -> same code,
 *  but the code cannot be turned back into the password.
 *  (Learning-level hashing. Real software uses bcrypt/argon2.)
 * ============================================================ */
void hashText(const char *text, const char *salt, char *out) {
    unsigned int h1 = 2166136261u;      /* two FNV-1a style hashes */
    unsigned int h2 = 0x9747b28cu;
    char combined[300];
    int round, i, len;

    snprintf(combined, sizeof combined, "%s#HMS#%s", salt, text);
    len = (int)strlen(combined);
    for (round = 0; round < 1000; round++) {       /* many rounds = harder to guess */
        for (i = 0; i < len; i++) {
            h1 ^= (unsigned char)combined[i];
            h1 *= 16777619u;
            h2 ^= (unsigned char)combined[i] + (unsigned int)round;
            h2 *= 16777619u;
        }
    }
    snprintf(out, 17, "%08x%08x", h1, h2);
}


/* ============================================================
 *  5. VALIDATION + LOOKUP HELPERS
 * ============================================================ */

const char *roleName(int role) {
    switch (role) {
        case ROLE_ADMIN:        return "Admin";
        case ROLE_RECEPTIONIST: return "Receptionist";
        case ROLE_DOCTOR:       return "Doctor";
        case ROLE_ACCOUNTANT:   return "Accountant";
        case ROLE_PATIENT:      return "Patient";
    }
    return "Unknown";
}

const char *statusName(int status) {
    switch (status) {
        case STATUS_PENDING:     return "Pending";
        case STATUS_ACTIVE:      return "Active";
        case STATUS_REJECTED:    return "Rejected";
        case STATUS_BLOCKED:     return "Blocked";
        case STATUS_DEACTIVATED: return "Deactivated";
    }
    return "Unknown";
}

int isValidName(const char *s) {
    int i, len = (int)strlen(s);
    if (len < 3 || len > 50) return 0;
    for (i = 0; i < len; i++) {
        if (!isalpha((unsigned char)s[i]) && s[i] != ' ' && s[i] != '.') return 0;
    }
    return 1;
}

/* email must be like abir123@gmail.com */
int isValidEmail(const char *email) {
    const char *domain = "@gmail.com";
    int len = (int)strlen(email), dlen = (int)strlen(domain), i;
    if (len < dlen + 3) return 0;                       /* at least 3 letters before @ */
    if (strcmp(email + len - dlen, domain) != 0) return 0;
    for (i = 0; i < len - dlen; i++) {
        char c = email[i];
        if (!isalnum((unsigned char)c) && c != '.' && c != '_') return 0;
    }
    return 1;
}

/* phone must be exactly 11 digits */
int isValidPhone(const char *phone) {
    int i;
    if (strlen(phone) != 11) return 0;
    for (i = 0; i < 11; i++) {
        if (!isdigit((unsigned char)phone[i])) return 0;
    }
    return 1;
}

/* returns NULL if the password is good, otherwise the problem text */
const char *passwordProblem(const char *pw) {
    int i, upper = 0, special = 0, len = (int)strlen(pw);
    if (len < 8) return "Password must be at least 8 characters.";
    for (i = 0; i < len; i++) {
        if (isspace((unsigned char)pw[i])) return "Password cannot contain spaces.";
        if (isupper((unsigned char)pw[i])) upper = 1;
        if (ispunct((unsigned char)pw[i])) special = 1;
    }
    if (!upper)   return "Password needs at least one capital letter (A-Z).";
    if (!special) return "Password needs at least one special character (@ # & ! $ ...).";
    return NULL;
}

int isLeapYear(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

/* date format: DD-MM-YYYY */
int isValidDate(const char *d) {
    int i, day, month, year;
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (strlen(d) != 10 || d[2] != '-' || d[5] != '-') return 0;
    for (i = 0; i < 10; i++) {
        if (i == 2 || i == 5) continue;
        if (!isdigit((unsigned char)d[i])) return 0;
    }
    day = atoi(d);
    month = atoi(d + 3);
    year = atoi(d + 6);
    if (year < 2000 || year > 2100 || month < 1 || month > 12) return 0;
    if (month == 2 && isLeapYear(year)) days[1] = 29;
    return day >= 1 && day <= days[month - 1];
}

/* DD-MM-YYYY  ->  YYYYMMDD (so dates can be compared as numbers) */
int dateToNumber(const char *d) {
    return atoi(d + 6) * 10000 + atoi(d + 3) * 100 + atoi(d);
}

void getToday(char *out) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(out, 12, "%d-%m-%Y", tm);
}

void readDate(const char *prompt, char *out, int allowPast) {
    char today[12];
    getToday(today);
    while (1) {
        readRequired(prompt, out, 12);
        if (!isValidDate(out)) {
            printf("  Invalid date. Use DD-MM-YYYY (example: %s).\n", today);
            continue;
        }
        if (!allowPast && dateToNumber(out) < dateToNumber(today)) {
            printf("  Date cannot be in the past (today is %s).\n", today);
            continue;
        }
        return;
    }
}


void printUserHeader(void) {
    printf("%-5s %-20s %-26s %-12s %-13s %-11s\n", "ID", "Name", "Email", "Phone", "Role", "Status");
    printf("--------------------------------------------------------------------------------------\n");
}

void printUserRow(const User *u) {
    printf("%-5d %-20.20s %-26.26s %-12s %-13s %-11s\n", u->id, u->name, u->email,
           u->phone, roleName(u->role), statusName(u->status));
}


/* ---- printing helpers ---- */
void printPatientHeader(void) {
    printf("%-5s %-20s %-4s %-4s %-12s %-22s\n", "ID", "Name", "Age", "Sex", "Phone", "Problem");
    printf("-------------------------------------------------------------------------\n");
}

void printPatientRow(const Patient *p) {
    printf("%-5d %-20.20s %-4d %-4s %-12s %-22.22s\n",
           p->id, p->name, p->age, p->gender, p->phone, p->problem);
}

void printPatientDetails(const Patient *p) {
    printf("  Patient ID : %d\n", p->id);
    printf("  Name       : %s\n", p->name);
    printf("  Age / Sex  : %d / %s\n", p->age, p->gender);
    printf("  Phone      : %s\n", p->phone);
    printf("  Address    : %s\n", p->address);
    printf("  Problem    : %s\n", p->problem);
    printf("  Diagnosis  : %s\n", p->diagnosis[0] ? p->diagnosis : "(not set yet)");
    printf("  Record     : %s\n", p->record[0] ? p->record : "(no notes yet)");
}

void printAppointmentHeader(void) {
    printf("%-5s %-8s %-18s %-12s %-7s %-10s\n", "ApID", "PatID", "Patient", "Date", "Serial", "Status");
    printf("-----------------------------------------------------------------\n");
}

void printAppointmentRow(const Appointment *a) {
    printf("%-5d %-8d %-18.18s %-12s %-7d %-10s\n", a->id, a->patientId,
           getPatientName(a->patientId), a->date, a->serial, a->status);
}

void printBillHeader(void) {
    printf("%-5s %-6s %-18s %-14s %-10s %-10s %-10s %-8s\n",
           "BillID", "PatID", "Patient", "Description", "Total", "Paid", "Due", "Status");
    printf("-----------------------------------------------------------------------------------------\n");
}

void printBillRow(const Bill *b) {
    printf("%-6d %-6d %-18.18s %-14.14s %-10.2f %-10.2f %-10.2f %-8s\n", b->id, b->patientId,
           getPatientName(b->patientId), b->description, b->total, b->paid, b->due, b->status);
}


/* prints the menu and returns the choice (0-7).
   6 = Back to Main Menu, 7 = Logout, 0 = Exit  (same in every dashboard) */
int dashboardChoice(const char *title, int uidx, const char *items[], int n) {
    int i;
    printHeader(title);
    printf("  Welcome, %s   [User ID: %d]\n\n", users[uidx].name, users[uidx].id);
    for (i = 0; i < n; i++) printf("  %d. %s\n", i + 1, items[i]);
    printf("\n  6. Back to Main Menu\n  7. Logout\n  0. Exit\n");
    return readInt("\nChoose an option: ", 0, 7);
}

/* shows the folder where the CSV files are saved */
void printDataFolder(void) {
    char path[512];
#ifdef _WIN32
    if (_getcwd(path, sizeof path) != NULL) printf("  CSV files folder: %s\n", path);
#else
    if (getcwd(path, sizeof path) != NULL) printf("  CSV files folder: %s\n", path);
#endif
}
