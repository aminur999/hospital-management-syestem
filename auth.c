/*
 * auth.c - register, login, forgot password
 */

#include "hospital.h"

/* ============================================================
 *  6. REGISTER / LOGIN / FORGOT PASSWORD
 * ============================================================ */

/* the admin account is created automatically the first time */
void seedAdmin(void) {
    int i;
    User *u;
    for (i = 0; i < userCount; i++) {
        if (users[i].role == ROLE_ADMIN) return;
    }
    u = &users[userCount];
    u->id = nextUserId();
    safeCopy(u->name, "Abir", sizeof u->name);
    safeCopy(u->email, ADMIN_EMAIL, sizeof u->email);
    safeCopy(u->phone, "01700000000", sizeof u->phone);
    hashText(ADMIN_PASS, ADMIN_EMAIL, u->passHash);
    u->role = ROLE_ADMIN;
    u->status = STATUS_ACTIVE;
    hashText("none", ADMIN_EMAIL, u->answerHash);
    u->question = 1;
    u->patientId = 0;
    userCount++;
    saveUsers();
}

/* asks password + confirm password until both are valid */
void askNewPassword(char *pass, int size) {
    char confirm[64];
    const char *problem;
    printf("  Rule: min 8 chars, one CAPITAL letter, one special character (@ # & ...)\n");
    while (1) {
        readPassword("Password         : ", pass, size);
        problem = passwordProblem(pass);
        if (problem != NULL) { printf("  %s\n", problem); continue; }
        readPassword("Confirm Password : ", confirm, sizeof confirm);
        if (strcmp(pass, confirm) != 0) {
            printf("  Passwords do not match. Try again.\n");
            continue;
        }
        return;
    }
}

const char *questionText(int q) {
    switch (q) {
        case 1: return "What is your favourite colour?";
        case 2: return "What is your favourite food?";
        case 3: return "What is the name of your first school?";
    }
    return "Security question";
}

void registerUser(void) {
    User u;
    Patient p;
    char pass[64], answer[40], buf[100];
    int choice, q;

    printHeader("REGISTRATION");
    if (userCount >= MAX_USERS) { printf("  User limit reached.\n"); return; }
    memset(&u, 0, sizeof u);

    while (1) {
        readRequired("Full Name : ", u.name, sizeof u.name);
        if (isValidName(u.name)) break;
        printf("  Name must be 3-50 characters (letters, space, dot only).\n");
    }
    while (1) {
        readRequired("Email (must be @gmail.com) : ", u.email, sizeof u.email);
        toLowerStr(u.email);
        if (!isValidEmail(u.email)) { printf("  Invalid email. Example: yourname@gmail.com\n"); continue; }
        if (emailExists(u.email))   { printf("  This email is already registered.\n"); continue; }
        break;
    }
    while (1) {
        readRequired("Phone Number (11 digits) : ", u.phone, sizeof u.phone);
        if (isValidPhone(u.phone)) break;
        printf("  Phone number must be exactly 11 digits.\n");
    }

    askNewPassword(pass, sizeof pass);

    printf("\n  Choose a security question (asked if you forget your password):\n");
    for (q = 1; q <= 3; q++) printf("    %d. %s\n", q, questionText(q));
    u.question = readInt("  Question number (1-3): ", 1, 3);
    printf("  %s\n", questionText(u.question));
    readRequired("Your Answer : ", answer, sizeof answer);
    toLowerStr(answer);

    printf("\n  Select Role:\n    1. Receptionist\n    2. Doctor\n    3. Accountant\n    4. Patient\n");
    printf("  (Admin account is fixed and cannot be registered)\n");
    choice = readInt("  Enter role number (1-4): ", 1, 4);
    u.role = choice + 1;                     /* 1->2, 2->3, 3->4, 4->5 */

    if (u.role == ROLE_PATIENT) {
        /* a patient account also needs a patient record */
        if (patientCount >= MAX_PATIENTS) { printf("  Patient limit reached.\n"); return; }
        printf("\n  A few more details for your patient record:\n");
        memset(&p, 0, sizeof p);
        safeCopy(p.name, u.name, sizeof p.name);
        safeCopy(p.phone, u.phone, sizeof p.phone);
        p.age = readInt("Age (1-120) : ", 1, 120);
        askGender(p.gender);
        readRequired("Address : ", p.address, sizeof p.address);
        readRequired("Health problem / reason for visit : ", buf, sizeof buf);
        safeCopy(p.problem, buf, sizeof p.problem);
        p.id = nextPatientId();
        patients[patientCount++] = p;
        savePatients();
        u.patientId = p.id;
        u.status = STATUS_ACTIVE;            /* patients need no approval */
    } else {
        u.status = STATUS_PENDING;           /* staff need Admin approval */
    }

    u.id = nextUserId();
    hashText(pass, u.email, u.passHash);
    hashText(answer, u.email, u.answerHash);

    users[userCount++] = u;
    if (!saveUsers()) {                           /* file could not be written */
        userCount--;
        printf("  Registration failed. Please try again.\n");
        return;
    }

    printf("\n  Registration successful!\n");
    printf("  Your User ID : %d\n", u.id);
    if (u.role == ROLE_PATIENT) {
        printf("  Your Patient ID : %d\n", u.patientId);
        printf("  Your account is ACTIVE. You can login now.\n");
    } else {
        printf("  Status : Pending. You can login after the Admin approves your account.\n");
    }
}

/* finds a user by email OR user id (the role is read from the saved account) */
int findUserByLogin(const char *text) {
    char lower[61];
    int i, isNumber = 1, len = (int)strlen(text);
    safeCopy(lower, text, sizeof lower);
    toLowerStr(lower);
    for (i = 0; i < len; i++) if (!isdigit((unsigned char)text[i])) isNumber = 0;
    if (len == 0 || len > 9) isNumber = 0;

    for (i = 0; i < userCount; i++) {
        if (strchr(text, '@')) {
            if (strcmp(users[i].email, lower) == 0) return i;
        } else if (isNumber && users[i].id == atoi(text)) {
            return i;
        }
    }
    return -1;
}

/* returns user index if login is OK, otherwise -1 */
int loginUser(void) {
    char idText[61], pass[64], hash[17];
    int attempt, idx;

    for (attempt = 1; attempt <= 3; attempt++) {
        printHeader("LOGIN");
        readRequired("Email / User ID : ", idText, sizeof idText);
        readPassword("Password        : ", pass, sizeof pass);

        idx = findUserByLogin(idText);
        if (idx >= 0) {
            hashText(pass, users[idx].email, hash);
            if (strcmp(hash, users[idx].passHash) == 0) {
                switch (users[idx].status) {
                    case STATUS_ACTIVE:
                        printf("\n  Login successful. Opening %s dashboard...\n", roleName(users[idx].role));
                        pauseScreen();
                        return idx;
                    case STATUS_PENDING:
                        printf("\n  Your account is waiting for Admin approval.\n");
                        return -1;
                    case STATUS_REJECTED:
                        printf("\n  Your registration was rejected by the Admin.\n");
                        return -1;
                    case STATUS_BLOCKED:
                        printf("\n  Your account is BLOCKED. Contact the Admin.\n");
                        return -1;
                    default:
                        printf("\n  Your account is deactivated. Contact the Admin.\n");
                        return -1;
                }
            }
        }
        printf("\n  Wrong Email/ID or Password. (Attempt %d of 3)\n", attempt);
        printf("  Forgot your password? Use option 3 on the Main Menu.\n");
        if (attempt < 3) pauseScreen();
    }
    return -1;
}

void forgotPassword(void) {
    char idText[61], answer[40], hash[17], pass[64];
    int idx;

    printHeader("FORGOT PASSWORD");
    readRequired("Email / User ID : ", idText, sizeof idText);
    idx = findUserByLogin(idText);
    if (idx < 0) { printf("\n  No account found with this Email/ID.\n"); return; }
    if (users[idx].role == ROLE_ADMIN) {
        printf("\n  The Admin password is fixed and cannot be reset here.\n");
        return;
    }

    printf("\n  Security Question: %s\n", questionText(users[idx].question));
    readRequired("Your Answer : ", answer, sizeof answer);
    toLowerStr(answer);
    hashText(answer, users[idx].email, hash);
    if (strcmp(hash, users[idx].answerHash) != 0) {
        printf("\n  Wrong answer. Password not changed.\n");
        return;
    }

    printf("\n  Correct! Set your new password.\n");
    askNewPassword(pass, sizeof pass);
    hashText(pass, users[idx].email, users[idx].passHash);
    saveUsers();
    printf("\n  Password changed successfully. You can login now.\n");
}
