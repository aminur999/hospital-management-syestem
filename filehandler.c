/*
 * filehandler.c - global data, CSV load/save, lookups
 */

#include "hospital.h"

/* ---------------- GLOBAL DATA (loaded from CSV) ---------------- */
User         users[MAX_USERS];       int userCount    = 0;
Patient      patients[MAX_PATIENTS]; int patientCount = 0;
Appointment  appts[MAX_APPTS];       int apptCount    = 0;
Prescription pres[MAX_PRES];         int presCount    = 0;
Bill         bills[MAX_BILLS];       int billCount    = 0;
Payment      pays[MAX_PAYS];         int payCount     = 0;



/* ============================================================
 *  4. CSV FILE HANDLING
 *  Pattern: load whole file into array at start,
 *           save whole array back after every change.
 * ============================================================ */

/* splits "a,b,,d" into pointers (empty fields are kept) */
int splitLine(char *line, char *fields[], int maxFields) {
    int count = 0;
    char *p = line;
    fields[count++] = p;
    while (*p) {
        if (*p == ',' && count < maxFields) {
            *p = '\0';
            fields[count++] = p + 1;
        }
        p++;
    }
    return count;
}

/* ---- safe saving ----
   We first write to "<file>.tmp" and only when everything was written
   without error we replace the real file. So a crash or a locked file
   can never leave a half-written CSV. */
FILE *openTemp(const char *name) {
    char tmp[100];
    snprintf(tmp, sizeof tmp, "%s.tmp", name);
    return fopen(tmp, "w");
}

int commitSave(FILE *fp, const char *name) {
    char tmp[100];
    int ok = (ferror(fp) == 0);
    snprintf(tmp, sizeof tmp, "%s.tmp", name);
    if (fclose(fp) != 0) ok = 0;
    if (ok) {
        remove(name);                       /* needed on Windows before rename */
        if (rename(tmp, name) != 0) ok = 0;
    }
    if (!ok) {
        remove(tmp);
        printf("\n  ERROR: %s could NOT be saved.\n", name);
        printf("  Close the file if it is open in Excel / another program and try again.\n");
    }
    return ok;
}

void loadUsers(void) {
    FILE *fp = fopen(USERS_FILE, "r");
    char line[LINE_SIZE], *f[10];
    int n;
    userCount = 0;
    if (fp == NULL) return;
    fgets(line, sizeof line, fp);                 /* skip header row */
    while (fgets(line, sizeof line, fp) != NULL && userCount < MAX_USERS) {
        removeNewline(line);
        n = splitLine(line, f, 10);
        if (n < 8) continue;
        User *u = &users[userCount];
        u->id = atoi(f[0]);
        safeCopy(u->name, f[1], sizeof u->name);
        safeCopy(u->email, f[2], sizeof u->email);
        safeCopy(u->phone, f[3], sizeof u->phone);
        safeCopy(u->passHash, f[4], sizeof u->passHash);
        u->role = atoi(f[5]);
        u->status = atoi(f[6]);
        safeCopy(u->answerHash, f[7], sizeof u->answerHash);
        u->question = (n >= 9) ? atoi(f[8]) : 1;     /* old files: colour question */
        u->patientId = (n >= 10) ? atoi(f[9]) : 0;
        userCount++;
    }
    fclose(fp);
}

int saveUsers(void) {
    int i;
    FILE *fp = openTemp(USERS_FILE);
    if (fp == NULL) { printf("\n  ERROR: cannot write %s\n", USERS_FILE); return 0; }
    fprintf(fp, "id,name,email,phone,password_hash,role,status,answer_hash,question,patient_id\n");
    for (i = 0; i < userCount; i++) {
        fprintf(fp, "%d,%s,%s,%s,%s,%d,%d,%s,%d,%d\n", users[i].id, users[i].name,
                users[i].email, users[i].phone, users[i].passHash,
                users[i].role, users[i].status, users[i].answerHash,
                users[i].question, users[i].patientId);
    }
    return commitSave(fp, USERS_FILE);
}

void loadPatients(void) {
    FILE *fp = fopen(PATIENTS_FILE, "r");
    char line[LINE_SIZE], *f[9];
    patientCount = 0;
    if (fp == NULL) return;
    fgets(line, sizeof line, fp);
    while (fgets(line, sizeof line, fp) != NULL && patientCount < MAX_PATIENTS) {
        removeNewline(line);
        if (splitLine(line, f, 9) < 9) continue;
        Patient *p = &patients[patientCount];
        p->id = atoi(f[0]);
        safeCopy(p->name, f[1], sizeof p->name);
        p->age = atoi(f[2]);
        safeCopy(p->gender, f[3], sizeof p->gender);
        safeCopy(p->phone, f[4], sizeof p->phone);
        safeCopy(p->address, f[5], sizeof p->address);
        safeCopy(p->problem, f[6], sizeof p->problem);
        safeCopy(p->diagnosis, f[7], sizeof p->diagnosis);
        safeCopy(p->record, f[8], sizeof p->record);
        patientCount++;
    }
    fclose(fp);
}

int savePatients(void) {
    int i;
    FILE *fp = openTemp(PATIENTS_FILE);
    if (fp == NULL) { printf("\n  ERROR: cannot write %s\n", PATIENTS_FILE); return 0; }
    fprintf(fp, "id,name,age,gender,phone,address,problem,diagnosis,record\n");
    for (i = 0; i < patientCount; i++) {
        fprintf(fp, "%d,%s,%d,%s,%s,%s,%s,%s,%s\n", patients[i].id, patients[i].name,
                patients[i].age, patients[i].gender, patients[i].phone,
                patients[i].address, patients[i].problem, patients[i].diagnosis,
                patients[i].record);
    }
    return commitSave(fp, PATIENTS_FILE);
}

void loadAppointments(void) {
    FILE *fp = fopen(APPTS_FILE, "r");
    char line[LINE_SIZE], *f[6];
    apptCount = 0;
    if (fp == NULL) return;
    fgets(line, sizeof line, fp);
    while (fgets(line, sizeof line, fp) != NULL && apptCount < MAX_APPTS) {
        removeNewline(line);
        if (splitLine(line, f, 6) < 6) continue;
        Appointment *a = &appts[apptCount];
        a->id = atoi(f[0]);
        a->patientId = atoi(f[1]);
        a->doctorId = atoi(f[2]);
        safeCopy(a->date, f[3], sizeof a->date);
        a->serial = atoi(f[4]);
        safeCopy(a->status, f[5], sizeof a->status);
        apptCount++;
    }
    fclose(fp);
}

int saveAppointments(void) {
    int i;
    FILE *fp = openTemp(APPTS_FILE);
    if (fp == NULL) { printf("\n  ERROR: cannot write %s\n", APPTS_FILE); return 0; }
    fprintf(fp, "id,patient_id,doctor_id,date,serial,status\n");
    for (i = 0; i < apptCount; i++) {
        fprintf(fp, "%d,%d,%d,%s,%d,%s\n", appts[i].id, appts[i].patientId,
                appts[i].doctorId, appts[i].date, appts[i].serial, appts[i].status);
    }
    return commitSave(fp, APPTS_FILE);
}

void loadPrescriptions(void) {
    FILE *fp = fopen(PRES_FILE, "r");
    char line[LINE_SIZE], *f[6];
    presCount = 0;
    if (fp == NULL) return;
    fgets(line, sizeof line, fp);
    while (fgets(line, sizeof line, fp) != NULL && presCount < MAX_PRES) {
        removeNewline(line);
        if (splitLine(line, f, 6) < 6) continue;
        Prescription *p = &pres[presCount];
        p->id = atoi(f[0]);
        p->patientId = atoi(f[1]);
        p->doctorId = atoi(f[2]);
        safeCopy(p->date, f[3], sizeof p->date);
        safeCopy(p->medicines, f[4], sizeof p->medicines);
        safeCopy(p->advice, f[5], sizeof p->advice);
        presCount++;
    }
    fclose(fp);
}

int savePrescriptions(void) {
    int i;
    FILE *fp = openTemp(PRES_FILE);
    if (fp == NULL) { printf("\n  ERROR: cannot write %s\n", PRES_FILE); return 0; }
    fprintf(fp, "id,patient_id,doctor_id,date,medicines,advice\n");
    for (i = 0; i < presCount; i++) {
        fprintf(fp, "%d,%d,%d,%s,%s,%s\n", pres[i].id, pres[i].patientId,
                pres[i].doctorId, pres[i].date, pres[i].medicines, pres[i].advice);
    }
    return commitSave(fp, PRES_FILE);
}

void loadBills(void) {
    FILE *fp = fopen(BILLS_FILE, "r");
    char line[LINE_SIZE], *f[8];
    billCount = 0;
    if (fp == NULL) return;
    fgets(line, sizeof line, fp);
    while (fgets(line, sizeof line, fp) != NULL && billCount < MAX_BILLS) {
        removeNewline(line);
        if (splitLine(line, f, 8) < 8) continue;
        Bill *b = &bills[billCount];
        b->id = atoi(f[0]);
        b->patientId = atoi(f[1]);
        safeCopy(b->description, f[2], sizeof b->description);
        b->total = atof(f[3]);
        b->paid = atof(f[4]);
        b->due = atof(f[5]);
        safeCopy(b->status, f[6], sizeof b->status);
        safeCopy(b->date, f[7], sizeof b->date);
        billCount++;
    }
    fclose(fp);
}

int saveBills(void) {
    int i;
    FILE *fp = openTemp(BILLS_FILE);
    if (fp == NULL) { printf("\n  ERROR: cannot write %s\n", BILLS_FILE); return 0; }
    fprintf(fp, "id,patient_id,description,total,paid,due,status,date\n");
    for (i = 0; i < billCount; i++) {
        fprintf(fp, "%d,%d,%s,%.2f,%.2f,%.2f,%s,%s\n", bills[i].id, bills[i].patientId,
                bills[i].description, bills[i].total, bills[i].paid, bills[i].due,
                bills[i].status, bills[i].date);
    }
    return commitSave(fp, BILLS_FILE);
}

void loadPayments(void) {
    FILE *fp = fopen(PAYS_FILE, "r");
    char line[LINE_SIZE], *f[7];
    payCount = 0;
    if (fp == NULL) return;
    fgets(line, sizeof line, fp);
    while (fgets(line, sizeof line, fp) != NULL && payCount < MAX_PAYS) {
        removeNewline(line);
        if (splitLine(line, f, 7) < 7) continue;
        Payment *p = &pays[payCount];
        p->id = atoi(f[0]);
        p->billId = atoi(f[1]);
        p->patientId = atoi(f[2]);
        p->amount = atof(f[3]);
        safeCopy(p->method, f[4], sizeof p->method);
        safeCopy(p->date, f[5], sizeof p->date);
        p->receivedBy = atoi(f[6]);
        payCount++;
    }
    fclose(fp);
}

int savePayments(void) {
    int i;
    FILE *fp = openTemp(PAYS_FILE);
    if (fp == NULL) { printf("\n  ERROR: cannot write %s\n", PAYS_FILE); return 0; }
    fprintf(fp, "id,bill_id,patient_id,amount,method,date,received_by\n");
    for (i = 0; i < payCount; i++) {
        fprintf(fp, "%d,%d,%d,%.2f,%s,%s,%d\n", pays[i].id, pays[i].billId,
                pays[i].patientId, pays[i].amount, pays[i].method,
                pays[i].date, pays[i].receivedBy);
    }
    return commitSave(fp, PAYS_FILE);
}

void loadAll(void) {
    loadUsers(); loadPatients(); loadAppointments();
    loadPrescriptions(); loadBills(); loadPayments();
}

void saveAll(void) {
    saveUsers(); savePatients(); saveAppointments();
    savePrescriptions(); saveBills(); savePayments();
}


/* ---- lookups: return index in array, or -1 if not found ---- */
int findUser(int id) {
    int i;
    for (i = 0; i < userCount; i++) if (users[i].id == id) return i;
    return -1;
}

int findPatient(int id) {
    int i;
    for (i = 0; i < patientCount; i++) if (patients[i].id == id) return i;
    return -1;
}

int findAppointment(int id) {
    int i;
    for (i = 0; i < apptCount; i++) if (appts[i].id == id) return i;
    return -1;
}

int findBill(int id) {
    int i;
    for (i = 0; i < billCount; i++) if (bills[i].id == id) return i;
    return -1;
}

int emailExists(const char *email) {
    int i;
    for (i = 0; i < userCount; i++) if (strcmp(users[i].email, email) == 0) return 1;
    return 0;
}

const char *getUserName(int id) {
    int i = findUser(id);
    return (i >= 0) ? users[i].name : "Unknown";
}

const char *getPatientName(int id) {
    int i = findPatient(id);
    return (i >= 0) ? patients[i].name : "Unknown";
}

/* next free ID = biggest ID + 1 */
int nextUserId(void)    { int i, m = 0; for (i = 0; i < userCount; i++)    if (users[i].id > m)    m = users[i].id;    return m + 1; }
int nextPatientId(void) { int i, m = 0; for (i = 0; i < patientCount; i++) if (patients[i].id > m) m = patients[i].id; return m + 1; }
int nextApptId(void)    { int i, m = 0; for (i = 0; i < apptCount; i++)    if (appts[i].id > m)    m = appts[i].id;    return m + 1; }
int nextPresId(void)    { int i, m = 0; for (i = 0; i < presCount; i++)    if (pres[i].id > m)     m = pres[i].id;     return m + 1; }
int nextBillId(void)    { int i, m = 0; for (i = 0; i < billCount; i++)    if (bills[i].id > m)    m = bills[i].id;    return m + 1; }
int nextPayId(void)     { int i, m = 0; for (i = 0; i < payCount; i++)     if (pays[i].id > m)     m = pays[i].id;     return m + 1; }
