/*
 * receptionist.c - Receptionist functions + dashboard
 */

#include "hospital.h"

/* ============================================================
 *  7B. RECEPTIONIST FUNCTIONS
 * ============================================================ */

int askGender(char *out) {
    char buf[10];
    while (1) {
        readRequired("Gender (M = Male, F = Female, O = Other) : ", buf, sizeof buf);
        toLowerStr(buf);
        if (strlen(buf) == 1 && (buf[0] == 'm' || buf[0] == 'f' || buf[0] == 'o')) {
            out[0] = (char)toupper((unsigned char)buf[0]);
            out[1] = '\0';
            return 1;
        }
        printf("  Please type M, F or O.\n");
    }
}

void registerPatient(void) {
    Patient p;
    char buf[100];
    printHeader("REGISTER NEW PATIENT");
    if (patientCount >= MAX_PATIENTS) { printf("  Patient limit reached.\n"); return; }
    memset(&p, 0, sizeof p);

    while (1) {
        readRequired("Patient Name : ", p.name, sizeof p.name);
        if (isValidName(p.name)) break;
        printf("  Name must be 3-50 characters (letters, space, dot only).\n");
    }
    p.age = readInt("Age (1-120) : ", 1, 120);
    askGender(p.gender);
    while (1) {
        readRequired("Phone (11 digits) : ", p.phone, sizeof p.phone);
        if (isValidPhone(p.phone)) break;
        printf("  Phone number must be exactly 11 digits.\n");
    }
    readRequired("Address : ", p.address, sizeof p.address);
    readRequired("Health problem / reason for visit : ", buf, sizeof buf);
    safeCopy(p.problem, buf, sizeof p.problem);

    p.id = nextPatientId();
    patients[patientCount++] = p;
    savePatients();
    printf("\n  Patient registered. Patient ID = %d\n", p.id);
}

void updatePatient(void) {
    int id, idx;
    char buf[310];
    Patient *p;

    printHeader("UPDATE PATIENT INFORMATION");
    id = readInt("Patient ID : ", 1, 999999);
    idx = findPatient(id);
    if (idx < 0) { printf("  Patient not found.\n"); return; }
    p = &patients[idx];

    printf("\n");
    printPatientDetails(p);
    printf("\n  (Press Enter to keep the old value)\n");

    while (1) {
        readLine("New Name : ", buf, sizeof buf);
        if (buf[0] == '\0') break;
        if (isValidName(buf)) { safeCopy(p->name, buf, sizeof p->name); break; }
        printf("  Name must be 3-50 characters (letters, space, dot only).\n");
    }
    while (1) {
        readLine("New Age : ", buf, sizeof buf);
        if (buf[0] == '\0') break;
        if (strlen(buf) <= 3 && atoi(buf) >= 1 && atoi(buf) <= 120 && strspn(buf, "0123456789") == strlen(buf)) {
            p->age = atoi(buf);
            break;
        }
        printf("  Age must be a number from 1 to 120.\n");
    }
    while (1) {
        readLine("New Gender (M/F/O) : ", buf, sizeof buf);
        if (buf[0] == '\0') break;
        toLowerStr(buf);
        if (strlen(buf) == 1 && (buf[0] == 'm' || buf[0] == 'f' || buf[0] == 'o')) {
            p->gender[0] = (char)toupper((unsigned char)buf[0]);
            p->gender[1] = '\0';
            break;
        }
        printf("  Please type M, F or O.\n");
    }
    while (1) {
        readLine("New Phone : ", buf, sizeof buf);
        if (buf[0] == '\0') break;
        if (isValidPhone(buf)) { safeCopy(p->phone, buf, sizeof p->phone); break; }
        printf("  Phone number must be exactly 11 digits.\n");
    }
    readLine("New Address : ", buf, sizeof buf);
    if (buf[0]) safeCopy(p->address, buf, sizeof p->address);
    readLine("New Problem : ", buf, sizeof buf);
    if (buf[0]) safeCopy(p->problem, buf, sizeof p->problem);

    savePatients();
    printf("\n  Patient information updated.\n");
}

void searchPatient(void) {
    int choice, id, i, found = 0;
    char key[60];

    printHeader("SEARCH PATIENT");
    printf("  1. Search by Patient ID\n  2. Search by Name\n  3. Search by Phone\n  0. Back\n");
    choice = readInt("Choose: ", 0, 3);
    if (choice == 0) return;

    if (choice == 1) {
        id = readInt("Patient ID : ", 1, 999999);
        i = findPatient(id);
        if (i < 0) { printf("  No patient found.\n"); return; }
        printf("\n");
        printPatientDetails(&patients[i]);
        return;
    }

    readRequired(choice == 2 ? "Enter name (or part of name) : " : "Enter phone (or part of phone) : ", key, sizeof key);
    printf("\n");
    printPatientHeader();
    for (i = 0; i < patientCount; i++) {
        int match = (choice == 2) ? containsIgnoreCase(patients[i].name, key)
                                  : (strstr(patients[i].phone, key) != NULL);
        if (match) { printPatientRow(&patients[i]); found++; }
    }
    if (!found) printf("  No patient found.\n");
    else printf("\n  %d patient(s) found.\n", found);
}

/* shows active doctors, asks for one. returns doctor id, or 0 */
int chooseDoctor(void) {
    int i, found = 0, id, idx;
    printUserHeader();
    for (i = 0; i < userCount; i++) {
        if (users[i].role == ROLE_DOCTOR && users[i].status == STATUS_ACTIVE) {
            printUserRow(&users[i]);
            found = 1;
        }
    }
    if (!found) { printf("  No active doctors available.\n"); return 0; }
    while (1) {
        id = readInt("\nDoctor ID (0 = cancel) : ", 0, 999999);
        if (id == 0) return 0;
        idx = findUser(id);
        if (idx >= 0 && users[idx].role == ROLE_DOCTOR && users[idx].status == STATUS_ACTIVE) return id;
        printf("  Please choose an ID from the doctor list above.\n");
    }
}

void bookAppointment(void) {
    int patId, docId, i, serial = 0;
    char date[12];
    Appointment a;

    printHeader("BOOK DOCTOR APPOINTMENT");
    if (apptCount >= MAX_APPTS) { printf("  Appointment limit reached.\n"); return; }
    patId = readInt("Patient ID : ", 1, 999999);
    if (findPatient(patId) < 0) { printf("  Patient not found. Register the patient first.\n"); return; }
    printf("  Patient: %s\n\n", getPatientName(patId));

    docId = chooseDoctor();
    if (docId == 0) return;
    readDate("Appointment Date (DD-MM-YYYY) : ", date, 0);

    for (i = 0; i < apptCount; i++) {
        if (appts[i].doctorId != docId || strcmp(appts[i].date, date) != 0) continue;
        if (strcmp(appts[i].status, "Cancelled") == 0) continue;
        if (appts[i].patientId == patId && strcmp(appts[i].status, "Booked") == 0) {
            printf("  This patient already has an appointment with this doctor on %s.\n", date);
            return;
        }
        if (appts[i].serial > serial) serial = appts[i].serial;
    }

    a.id = nextApptId();
    a.patientId = patId;
    a.doctorId = docId;
    safeCopy(a.date, date, sizeof a.date);
    a.serial = serial + 1;
    safeCopy(a.status, "Booked", sizeof a.status);
    appts[apptCount++] = a;
    saveAppointments();

    printf("\n  Appointment booked!\n");
    printf("  Appointment ID : %d\n", a.id);
    printf("  Patient        : %s\n", getPatientName(patId));
    printf("  Doctor         : %s\n", getUserName(docId));
    printf("  Date           : %s\n", a.date);
    printf("  Serial Number  : %d\n", a.serial);
}

void manageSerial(void) {
    int docId, idxs[MAX_APPTS], n = 0, i, j, tmp, apptId, choice, k, newSerial, used;
    char date[12];

    printHeader("MANAGE SERIAL");
    docId = chooseDoctor();
    if (docId == 0) return;
    readDate("Date (DD-MM-YYYY) : ", date, 1);

    for (i = 0; i < apptCount; i++) {
        if (appts[i].doctorId == docId && strcmp(appts[i].date, date) == 0) idxs[n++] = i;
    }
    if (n == 0) { printf("\n  No appointments for this doctor on %s.\n", date); return; }

    /* simple bubble sort by serial number */
    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if (appts[idxs[j]].serial > appts[idxs[j + 1]].serial) {
                tmp = idxs[j]; idxs[j] = idxs[j + 1]; idxs[j + 1] = tmp;
            }
        }
    }

    printf("\n  Serial list - Doctor: %s - %s\n\n", getUserName(docId), date);
    printAppointmentHeader();
    for (i = 0; i < n; i++) printAppointmentRow(&appts[idxs[i]]);

    printf("\n  1. Mark as Done\n  2. Cancel appointment\n  3. Change serial number\n  0. Back\n");
    choice = readInt("Choose: ", 0, 3);
    if (choice == 0) return;

    apptId = readInt("Appointment ID : ", 1, 999999);
    k = -1;
    for (i = 0; i < n; i++) if (appts[idxs[i]].id == apptId) k = idxs[i];
    if (k < 0) { printf("  This appointment is not in the list above.\n"); return; }

    if (choice == 1) {
        safeCopy(appts[k].status, "Done", sizeof appts[k].status);
        printf("  Marked as Done.\n");
    } else if (choice == 2) {
        safeCopy(appts[k].status, "Cancelled", sizeof appts[k].status);
        printf("  Appointment cancelled.\n");
    } else {
        newSerial = readInt("New serial number (1-99) : ", 1, 99);
        used = 0;
        for (i = 0; i < n; i++) {
            if (idxs[i] != k && appts[idxs[i]].serial == newSerial &&
                strcmp(appts[idxs[i]].status, "Cancelled") != 0) used = 1;
        }
        if (used) { printf("  Serial %d is already used. Choose another number.\n", newSerial); return; }
        appts[k].serial = newSerial;
        printf("  Serial changed to %d.\n", newSerial);
    }
    saveAppointments();
}


int receptionistDashboard(int uidx) {
    const char *items[5] = {
        "Register New Patient", "Update Patient Information", "Search Patient",
        "Book Doctor Appointment", "Manage Serial"
    };
    while (1) {
        switch (dashboardChoice("RECEPTIONIST DASHBOARD", uidx, items, 5)) {
            case 1: registerPatient();  pauseScreen(); break;
            case 2: updatePatient();    pauseScreen(); break;
            case 3: searchPatient();    pauseScreen(); break;
            case 4: bookAppointment();  pauseScreen(); break;
            case 5: manageSerial();     pauseScreen(); break;
            case 6: return ACT_BACK;
            case 7: return ACT_LOGOUT;
            case 0: return ACT_EXIT;
        }
    }
}
