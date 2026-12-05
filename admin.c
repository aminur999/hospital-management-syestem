/*
 * admin.c - Admin functions + dashboard
 */

#include "hospital.h"

/* ============================================================
 *  7A. ADMIN FUNCTIONS
 * ============================================================ */

void approveRejectUsers(void) {
    int i, found = 0, id, idx, choice;
    printHeader("APPROVE / REJECT REGISTRATION");
    printUserHeader();
    for (i = 0; i < userCount; i++) {
        if (users[i].status == STATUS_PENDING) { printUserRow(&users[i]); found = 1; }
    }
    if (!found) { printf("  No pending registrations.\n"); return; }

    id = readInt("\nEnter User ID to review (0 = cancel): ", 0, 999999);
    if (id == 0) return;
    idx = findUser(id);
    if (idx < 0 || users[idx].status != STATUS_PENDING) {
        printf("  This ID is not in the pending list.\n");
        return;
    }
    printf("  1. Approve\n  2. Reject\n  0. Cancel\n");
    choice = readInt("Choose: ", 0, 2);
    if (choice == 1 || choice == 2) {
        int oldStatus = users[idx].status;
        users[idx].status = (choice == 1) ? STATUS_ACTIVE : STATUS_REJECTED;
        if (!saveUsers()) {                       /* file could not be written */
            users[idx].status = oldStatus;        /* undo, so memory matches the file */
            printf("  Nothing was changed. Please try again.\n");
        } else if (choice == 1) {
            printf("  %s approved. The account is now ACTIVE.\n", users[idx].name);
        } else {
            printf("  %s rejected.\n", users[idx].name);
        }
    }
}

void viewAllPatients(void) {
    int i;
    printHeader("ALL PATIENTS");
    if (patientCount == 0) { printf("  No patients registered yet.\n"); return; }
    printPatientHeader();
    for (i = 0; i < patientCount; i++) printPatientRow(&patients[i]);
    printf("\n  Total patients: %d\n", patientCount);
}

void listStaff(void) {
    int i, found = 0;
    printUserHeader();
    for (i = 0; i < userCount; i++) {
        if (users[i].role != ROLE_ADMIN) { printUserRow(&users[i]); found = 1; }
    }
    if (!found) printf("  No staff accounts yet.\n");
}

void manageStaff(void) {
    int choice, id, idx, i;
    char buf[100], confirm[10];

    while (1) {
        printHeader("MANAGE DOCTORS AND STAFF");
        printf("  1. List all staff\n  2. Update staff information\n");
        printf("  3. Delete staff account\n  0. Back\n");
        choice = readInt("\nChoose: ", 0, 3);
        if (choice == 0) return;

        printHeader("MANAGE DOCTORS AND STAFF");
        listStaff();
        if (choice == 1) { pauseScreen(); continue; }

        id = readInt("\nEnter staff User ID (0 = cancel): ", 0, 999999);
        if (id == 0) continue;
        idx = findUser(id);
        if (idx < 0 || users[idx].role == ROLE_ADMIN) {
            printf("  Staff account not found.\n");
            pauseScreen();
            continue;
        }

        if (choice == 2) {
            printf("  (Press Enter to keep the old value)\n");
            while (1) {
                readLine("New Name  : ", buf, sizeof buf);
                if (buf[0] == '\0') break;
                if (isValidName(buf)) { safeCopy(users[idx].name, buf, sizeof users[idx].name); break; }
                printf("  Name must be 3-50 characters (letters, space, dot only).\n");
            }
            while (1) {
                readLine("New Phone : ", buf, sizeof buf);
                if (buf[0] == '\0') break;
                if (isValidPhone(buf)) { safeCopy(users[idx].phone, buf, sizeof users[idx].phone); break; }
                printf("  Phone number must be exactly 11 digits.\n");
            }
            saveUsers();
            printf("  Staff information updated.\n");
        } else {
            readLine("Type YES to delete this account permanently: ", confirm, sizeof confirm);
            if (strcmp(confirm, "YES") == 0) {
                for (i = idx; i < userCount - 1; i++) users[i] = users[i + 1];
                userCount--;
                saveUsers();
                printf("  Account deleted.\n");
            } else {
                printf("  Cancelled. Nothing deleted.\n");
            }
        }
        pauseScreen();
    }
}

void hospitalReports(void) {
    int i, role, st, booked = 0, done = 0, cancelled = 0;
    double billed = 0, collected = 0, due = 0;

    printHeader("HOSPITAL REPORT");

    printf("  ACCOUNTS (STAFF AND PATIENTS)\n");
    printf("  %-14s %-8s %-8s %-9s %-9s\n", "Role", "Active", "Pending", "Blocked", "Other");
    for (role = ROLE_RECEPTIONIST; role <= ROLE_PATIENT; role++) {
        int active = 0, pending = 0, blocked = 0, other = 0;
        for (i = 0; i < userCount; i++) {
            if (users[i].role != role) continue;
            st = users[i].status;
            if (st == STATUS_ACTIVE) active++;
            else if (st == STATUS_PENDING) pending++;
            else if (st == STATUS_BLOCKED) blocked++;
            else other++;
        }
        printf("  %-14s %-8d %-8d %-9d %-9d\n", roleName(role), active, pending, blocked, other);
    }

    for (i = 0; i < apptCount; i++) {
        if (strcmp(appts[i].status, "Booked") == 0) booked++;
        else if (strcmp(appts[i].status, "Done") == 0) done++;
        else cancelled++;
    }
    for (i = 0; i < billCount; i++) {
        billed += bills[i].total;
        collected += bills[i].paid;
        due += bills[i].due;
    }

    printf("\n  PATIENTS & TREATMENT\n");
    printf("  Total patients      : %d\n", patientCount);
    printf("  Appointments        : %d (Booked %d, Done %d, Cancelled %d)\n", apptCount, booked, done, cancelled);
    printf("  Prescriptions given : %d\n", presCount);

    printf("\n  FINANCE\n");
    printf("  Total bills         : %d\n", billCount);
    printf("  Total billed        : %.2f\n", billed);
    printf("  Total collected     : %.2f\n", collected);
    printf("  Total due           : %.2f\n", due);
}

void blockAccounts(void) {
    int id, idx, choice, st;
    printHeader("BLOCK / DEACTIVATE ACCOUNTS");
    listStaff();
    id = readInt("\nEnter staff User ID (0 = cancel): ", 0, 999999);
    if (id == 0) return;
    idx = findUser(id);
    if (idx < 0 || users[idx].role == ROLE_ADMIN) { printf("  Staff account not found.\n"); return; }
    st = users[idx].status;
    if (st == STATUS_PENDING || st == STATUS_REJECTED) {
        printf("  This account is %s. Use 'Approve / Reject' instead.\n", statusName(st));
        return;
    }
    printf("  Current status: %s\n", statusName(st));
    printf("  1. Block\n  2. Deactivate\n  3. Activate again\n  0. Cancel\n");
    choice = readInt("Choose: ", 0, 3);
    if (choice == 1) users[idx].status = STATUS_BLOCKED;
    else if (choice == 2) users[idx].status = STATUS_DEACTIVATED;
    else if (choice == 3) users[idx].status = STATUS_ACTIVE;
    else return;
    saveUsers();
    printf("  %s is now %s.\n", users[idx].name, statusName(users[idx].status));
}


int adminDashboard(int uidx) {
    const char *items[5] = {
        "Approve / Reject User Registration", "View All Patients",
        "Manage Doctors and Staff", "View Hospital Reports",
        "Block / Deactivate Accounts"
    };
    while (1) {
        switch (dashboardChoice("ADMIN DASHBOARD", uidx, items, 5)) {
            case 1: approveRejectUsers(); pauseScreen(); break;
            case 2: viewAllPatients();    pauseScreen(); break;
            case 3: manageStaff();                       break;
            case 4: hospitalReports();    pauseScreen(); break;
            case 5: blockAccounts();      pauseScreen(); break;
            case 6: return ACT_BACK;
            case 7: return ACT_LOGOUT;
            case 0: return ACT_EXIT;
        }
    }
}
